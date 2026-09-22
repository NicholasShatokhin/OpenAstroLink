#!/usr/bin/env python3
"""Cross-platform OpenAstroLink Beta runtime/HIL qualification runner.

Uses only the Python standard library so Linux/WSL development hosts do not
need PowerShell.  The Windows PowerShell runner remains available because its
strict ABI preflight is useful on Windows; this runner performs the same OAL
registry/QHY/SER/preview-throughput checks and uses platform-appropriate loader
log checks when it owns the node process.
"""
from __future__ import annotations

import argparse
import csv
import json
import os
from pathlib import Path
import re
import shutil
import statistics
import struct
import subprocess
import sys
import time
from typing import Any, Iterable
from urllib.parse import quote
from urllib.request import Request, urlopen
from urllib.error import URLError, HTTPError


def _repo_root() -> Path:
    return Path(__file__).resolve().parent.parent


def _default_build_dir() -> str:
    return "build/windows-observatory-vs2022" if os.name == "nt" else "build/linux-observatory"


def _timestamp() -> str:
    return time.strftime("%Y%m%d_%H%M%S", time.localtime())


def _write_json(path: Path, value: Any) -> None:
    path.write_text(json.dumps(value, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def _write_csv(path: Path, rows: Iterable[dict[str, Any]]) -> None:
    rows = list(rows)
    fields: list[str] = []
    seen: set[str] = set()
    for row in rows:
        for key in row.keys():
            if key not in seen:
                seen.add(key)
                fields.append(key)
    with path.open("w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(fh, fieldnames=fields, extrasaction="ignore")
        if fields:
            writer.writeheader()
            for row in rows:
                writer.writerow(row)


def _num(value: Any, default: float = 0.0) -> float:
    try:
        return float(value)
    except (TypeError, ValueError):
        return default


def _int(value: Any, default: int = 0) -> int:
    try:
        return int(value)
    except (TypeError, ValueError):
        return default


class OalApi:
    def __init__(self, base_uri: str):
        self.base_uri = base_uri.rstrip("/")

    def _call(self, method: str, path: str, body: dict[str, Any] | None = None, timeout: float = 30) -> Any:
        data = None
        headers = {}
        if body is not None:
            data = json.dumps(body, separators=(",", ":")).encode("utf-8")
            headers["Content-Type"] = "application/json"
        req = Request(self.base_uri + path, data=data, headers=headers, method=method)
        try:
            with urlopen(req, timeout=timeout) as resp:
                payload = json.loads(resp.read().decode("utf-8"))
        except (URLError, HTTPError, TimeoutError, json.JSONDecodeError) as exc:
            raise RuntimeError(f"OAL {method} {path} failed: {exc}") from exc
        if not payload.get("ok"):
            error = payload.get("error") or {}
            raise RuntimeError(f"OAL {method} {path} failed: {error.get('message', error)}")
        return payload.get("data")

    def get(self, path: str, timeout: float = 15) -> Any:
        return self._call("GET", path, timeout=timeout)

    def post(self, path: str, body: dict[str, Any] | None = None, timeout: float = 30) -> Any:
        return self._call("POST", path, body or {}, timeout=timeout)


class Qualification:
    def __init__(self, args: argparse.Namespace):
        self.args = args
        self.root = _repo_root()
        self.build_path = (self.root / args.build_dir).resolve()
        if not self.build_path.is_dir():
            raise RuntimeError(f"Build directory not found: {self.build_path}")
        self.evidence_dir = Path(args.evidence_dir).expanduser() if args.evidence_dir else self.root / "evidence" / "hil" / f"beta_runtime_{_timestamp()}"
        if not self.evidence_dir.is_absolute():
            self.evidence_dir = self.root / self.evidence_dir
        self.evidence_dir.mkdir(parents=True, exist_ok=True)
        self.evidence_dir = self.evidence_dir.resolve()
        self.api = OalApi(f"http://127.0.0.1:{args.http_port}/api/v1")
        self.proc: subprocess.Popen[Any] | None = None
        self.stdout_fh = None
        self.stderr_fh = None
        self.connected_by_script = False

    def wait_ready(self, timeout_seconds: int = 45) -> None:
        deadline = time.monotonic() + timeout_seconds
        last_error = None
        while time.monotonic() < deadline:
            try:
                self.api.get("/node/info")
                return
            except Exception as exc:  # readiness polling intentionally broad
                last_error = exc
                time.sleep(0.3)
        raise RuntimeError(f"OpenAstroLink node did not become ready within {timeout_seconds}s: {last_error}")

    def find_node(self) -> Path:
        names = ["openastrolink-node.exe"] if os.name == "nt" else ["openastrolink-node", "openastrolink-node.exe"]
        for name in names:
            direct = self.build_path / name
            if direct.is_file():
                return direct
        for name in names:
            hit = next((p for p in self.build_path.rglob(name) if p.is_file()), None)
            if hit:
                return hit
        raise RuntimeError(f"OpenAstroLink node executable not found under {self.build_path}")

    def windows_abi_preflight(self) -> None:
        if os.name != "nt" or self.args.skip_platform_preflight:
            return
        script = self.root / "scripts" / "diagnose_windows_runtime.ps1"
        if not script.is_file():
            return
        shell = shutil.which("powershell.exe") or shutil.which("pwsh")
        if not shell:
            print("WARNING: PowerShell not found; skipping strict Windows ABI preflight.", file=sys.stderr)
            return
        log_path = self.evidence_dir / "runtime_abi_check.log"
        cmd = [shell, "-NoLogo", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(script), "-BuildDir", self.args.build_dir, "-Strict"]
        with log_path.open("w", encoding="utf-8") as log:
            proc = subprocess.run(cmd, cwd=self.root, stdout=log, stderr=subprocess.STDOUT, text=True)
        if proc.returncode:
            raise RuntimeError(f"Windows runtime ABI diagnostic failed with exit code {proc.returncode}; see {log_path}")

    def start_node(self) -> None:
        if self.args.use_existing_node:
            self.wait_ready()
            return
        self.windows_abi_preflight()
        exe = self.find_node()
        self.stdout_fh = (self.evidence_dir / "node.stdout.log").open("w", encoding="utf-8")
        self.stderr_fh = (self.evidence_dir / "node.stderr.log").open("w", encoding="utf-8")
        cmd = [str(exe), "--http-port", str(self.args.http_port), "--ws-port", str(self.args.ws_port), "--no-autoconnect", "--no-stellarium"]
        self.proc = subprocess.Popen(cmd, cwd=self.build_path, stdout=self.stdout_fh, stderr=self.stderr_fh)
        self.wait_ready()

    def stop_node(self) -> None:
        if self.proc is not None and self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait(timeout=5)
        for fh in (self.stdout_fh, self.stderr_fh):
            if fh:
                fh.close()
        self.proc = None

    def _startup_logs(self) -> str:
        chunks = []
        for name in ("node.stdout.log", "node.stderr.log"):
            p = self.evidence_dir / name
            if p.is_file():
                chunks.append(p.read_text(encoding="utf-8", errors="replace"))
        return "\n".join(chunks)

    def test_registry(self) -> dict[str, Any]:
        payload = self.api.get("/drivers") or {}
        drivers = payload.get("drivers", [])
        _write_json(self.evidence_dir / "native_registry.json", drivers)
        ids = {str(d.get("driverId", "")) for d in drivers}
        required = list(self.args.require_driver)
        missing = [driver for driver in required if driver not in ids]
        if missing:
            raise RuntimeError("Native registry is missing: " + ", ".join(missing))
        loader_checked = not self.args.use_existing_node
        if loader_checked:
            time.sleep(1.0)
            logs = self._startup_logs()
            if os.name == "nt":
                pattern = re.compile(r"ERROR_BAD_EXE_FORMAT|not a valid Win32 application|Win32 error\s*193|error\s*193", re.I)
            else:
                pattern = re.compile(r"wrong ELF class|invalid ELF|cannot open shared object file|undefined symbol|dlopen.*failed", re.I)
            match = pattern.search(logs)
            if match:
                raise RuntimeError(f"Native loader error detected in startup logs: {match.group(0)}")
        return {
            "Check": "native-registry",
            "RequiredDrivers": ",".join(required),
            "LoaderLogChecked": loader_checked,
            "Platform": sys.platform,
            "Result": "PASS",
        }

    def wait_qhy_device(self, timeout_seconds: int = 45) -> dict[str, Any]:
        self.api.post("/drivers/refresh", {})
        deadline = time.monotonic() + timeout_seconds
        while time.monotonic() < deadline:
            payload = self.api.get("/drivers/devices") or {}
            devices = payload.get("devices", [])
            matches = [d for d in devices if d.get("driverId") == "oal.qhy" and d.get("type") == "camera"]
            if self.args.qhy_device_id:
                matches = [d for d in matches if str(d.get("id")) == self.args.qhy_device_id]
            if matches:
                return matches[0]
            time.sleep(0.5)
        suffix = f" '{self.args.qhy_device_id}'" if self.args.qhy_device_id else ""
        raise RuntimeError(f"No matching oal.qhy camera{suffix} was discovered")

    def ensure_qhy_main(self) -> str:
        payload = self.api.get("/devices") or {}
        devices = payload.get("devices", [])
        mains = [d for d in devices if d.get("type") == "camera" and d.get("role") == "main" and d.get("connected")]
        if mains:
            backend = str(mains[0].get("backend", ""))
            if not backend.startswith("native:oal.qhy/"):
                raise RuntimeError(f"Main camera is already connected to '{backend}'. Disconnect it or use a clean node.")
            return backend
        qhy = self.wait_qhy_device()
        backend = "native:oal.qhy/" + quote(str(qhy.get("id", "")), safe="")
        self.api.post("/devices/connect", {"type": "camera", "role": "main", "backend": backend, "endpoint": ""})
        self.connected_by_script = True
        return backend

    @staticmethod
    def ser_frame_count(path: Path) -> int:
        if not path.is_file():
            raise RuntimeError(f"SER file not found: {path}")
        with path.open("rb") as fh:
            fh.seek(38)
            raw = fh.read(4)
        if len(raw) != 4:
            raise RuntimeError(f"Could not read SER frame count: {path}")
        return struct.unpack("<I", raw)[0]

    @staticmethod
    def sidecar_frame_count(path: Path) -> int:
        if not path.is_file():
            raise RuntimeError(f"SER sidecar not found: {path}")
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("Frames="):
                return int(line[7:].strip())
        raise RuntimeError(f"Frames= entry not found in sidecar: {path}")

    def run_qhy_ser(self, preview_fps: float, seconds: int, label: str) -> dict[str, Any]:
        self.ensure_qhy_main()
        safe_label = re.sub(r"[^A-Za-z0-9_.-]", "_", label)
        ser_path = self.evidence_dir / f"qhy_{safe_label}.ser"
        body = {
            "exposureSec": self.args.exposure_sec,
            "gain": self.args.gain,
            "offset": 0,
            "binX": 1,
            "binY": 1,
            "captureFpsLimit": 0,
            "previewFpsLimit": preview_fps,
            "previewJpegQuality": 82,
            "bitsPerSample": self.args.bits_per_sample,
            "previewMaxWidth": self.args.preview_max_width,
            "debayer": False,
            "recordSer": True,
            "serPath": str(ser_path),
        }
        op = self.api.post("/cameras/main/live-view", body) or {}
        op_id = str(op.get("id", ""))
        if not op_id:
            raise RuntimeError("Live View start did not return an operation id")
        samples: list[dict[str, Any]] = []
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            time.sleep(0.75)
            state = self.api.get(f"/operations/{op_id}") or {}
            if state.get("state") == "failed":
                raise RuntimeError(f"Live View failed: {(state.get('problem') or {}).get('message', state.get('problem'))}")
            detail = state.get("progressDetail") or {}
            if detail:
                samples.append({
                    "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
                    "frames": _int(detail.get("frames")),
                    "captureFps": _num(detail.get("captureFps")),
                    "recordFps": _num(detail.get("recordFps")),
                    "previewFps": _num(detail.get("previewFps")),
                    "previewDropped": _int(detail.get("previewDropped")),
                    "recordDropped": _int(detail.get("recordDropped")),
                    "transport": str(detail.get("transport", "")),
                })
            if state.get("state") in {"failed", "cancelled", "succeeded"}:
                break
        state = self.api.get(f"/operations/{op_id}") or {}
        if state.get("state") in {"queued", "running"}:
            self.api.post(f"/operations/{op_id}/cancel", {})
        stop_deadline = time.monotonic() + 20
        while time.monotonic() < stop_deadline:
            time.sleep(0.25)
            state = self.api.get(f"/operations/{op_id}") or {}
            if state.get("state") not in {"queued", "running"}:
                break
        if state.get("state") in {"queued", "running"}:
            raise RuntimeError(f"Live View operation did not stop after cancellation: {op_id}")
        if state.get("state") == "failed":
            raise RuntimeError(f"Live View failed while stopping: {(state.get('problem') or {}).get('message', state.get('problem'))}")

        _write_csv(self.evidence_dir / f"qhy_{safe_label}_telemetry.csv", samples)
        _write_json(self.evidence_dir / f"qhy_{safe_label}_final_operation.json", state)
        final = state.get("result") or {}
        if not final:
            raise RuntimeError("Cancelled Live View has no final result telemetry. Rebuild the current repository before HIL.")
        if _int(final.get("recordDropped")) != 0:
            raise RuntimeError(f"recordDropped is non-zero: {final.get('recordDropped')}")
        metadata_raw = str(final.get("metadataPath") or "")
        metadata_path = Path(metadata_raw) if metadata_raw else ser_path.with_suffix(".txt")
        if not metadata_path.is_absolute():
            metadata_path = self.build_path / metadata_path
        header_frames = self.ser_frame_count(ser_path)
        sidecar_frames = self.sidecar_frame_count(metadata_path)
        telemetry_frames = _int(final.get("recordFrames"))
        if header_frames != telemetry_frames or sidecar_frames != telemetry_frames:
            raise RuntimeError(f"SER frame-count mismatch: telemetry={telemetry_frames} header={header_frames} sidecar={sidecar_frames}")

        usable = [s for s in samples if s["frames"] > 5]
        if len(usable) > 4:
            usable = usable[len(usable) // 3 :]
        median = lambda key: statistics.median([_num(s[key]) for s in usable]) if usable else 0.0
        return {
            "Label": label,
            "PreviewFpsLimit": "MAX" if preview_fps <= 0 else preview_fps,
            "DurationRequestedSec": seconds,
            "CaptureFpsMedian": round(median("captureFps"), 3),
            "RecordFpsMedian": round(median("recordFps"), 3),
            "PreviewFpsMedian": round(median("previewFps"), 3),
            "CaptureFrames": _int(final.get("frames")),
            "RecordFrames": telemetry_frames,
            "PreviewFrames": _int(final.get("previewFrames")),
            "PreviewDropped": _int(final.get("previewDropped")),
            "RecordDropped": _int(final.get("recordDropped")),
            "SerHeaderFrames": header_frames,
            "SidecarFrames": sidecar_frames,
            "SerPath": str(ser_path),
            "MetadataPath": str(metadata_path),
            "Result": "PASS",
        }

    def preview_matrix(self) -> list[dict[str, Any]]:
        rows = []
        for fps in self.args.preview_fps_list:
            label = "preview_MAX" if fps <= 0 else f"preview_{int(fps)}"
            print(f"Running QHY preview matrix case: {label}")
            rows.append(self.run_qhy_ser(fps, self.args.matrix_duration_seconds, label))
        best = max((_num(row["RecordFpsMedian"]) for row in rows), default=0.0)
        if best <= 0:
            raise RuntimeError("Preview matrix produced no measurable recording throughput")
        failed = False
        for row in rows:
            ratio = _num(row["RecordFpsMedian"]) / best
            row["ThroughputRatioToBest"] = round(ratio, 4)
            if ratio < self.args.min_throughput_ratio:
                row["Result"] = "FAIL"
                failed = True
        _write_csv(self.evidence_dir / "preview_matrix_summary.csv", rows)
        _write_json(self.evidence_dir / "preview_matrix_summary.json", rows)
        if failed:
            raise RuntimeError(f"Preview matrix throughput changed by more than allowed ratio {self.args.min_throughput_ratio}")
        return rows

    def run(self) -> None:
        summary: list[dict[str, Any]] = []
        try:
            self.start_node()
            mode = self.args.mode.lower()
            if mode in {"registry", "all"}:
                print("Checking native registry/runtime loader...")
                summary.append(self.test_registry())
            if mode in {"qhyhighrate", "all"}:
                print("Running QHY camera-max + Preview=60 SER qualification...")
                summary.append(self.run_qhy_ser(60.0, self.args.duration_seconds, "high_rate_preview_60"))
            if mode in {"previewmatrix", "all"}:
                summary.extend(self.preview_matrix())
            _write_csv(self.evidence_dir / "qualification_summary.csv", summary)
            _write_json(self.evidence_dir / "qualification_summary.json", summary)
            print("OPENASTROLINK_BETA_RUNTIME_QUALIFICATION_PASS")
            print(f"Evidence: {self.evidence_dir}")
        finally:
            if self.connected_by_script:
                try:
                    self.api.post("/devices/camera/disconnect", {})
                except Exception as exc:
                    print(f"WARNING: camera disconnect failed: {exc}", file=sys.stderr)
            self.stop_node()


def _parse_fps_list(value: str) -> list[float]:
    values = []
    for part in value.split(","):
        p = part.strip()
        if not p:
            continue
        if p.upper() == "MAX":
            values.append(0.0)
        else:
            values.append(float(p))
    if not values:
        raise argparse.ArgumentTypeError("preview FPS list cannot be empty")
    return values


def make_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Cross-platform OpenAstroLink Beta runtime/HIL qualification")
    parser.add_argument("--build-dir", default=_default_build_dir())
    parser.add_argument("--mode", choices=["Registry", "QhyHighRate", "PreviewMatrix", "All"], default="Registry")
    parser.add_argument("--http-port", type=int, default=18080)
    parser.add_argument("--ws-port", type=int, default=18090)
    parser.add_argument("--use-existing-node", action="store_true")
    parser.add_argument("--duration-seconds", type=int, default=60)
    parser.add_argument("--matrix-duration-seconds", type=int, default=20)
    parser.add_argument("--exposure-sec", type=float, default=0.001)
    parser.add_argument("--gain", type=int, default=0)
    parser.add_argument("--bits-per-sample", type=int, default=8)
    parser.add_argument("--preview-max-width", type=int, default=1280)
    parser.add_argument("--preview-fps-list", type=_parse_fps_list, default=[15.0, 30.0, 60.0, 0.0], metavar="15,30,60,MAX")
    parser.add_argument("--min-throughput-ratio", type=float, default=0.90)
    parser.add_argument("--qhy-device-id", default="")
    parser.add_argument("--evidence-dir", default="")
    parser.add_argument("--require-driver", action="append", default=None, help="Required driver id; may be repeated. Default: oal.canon and oal.zwo.eaf")
    parser.add_argument("--skip-platform-preflight", action="store_true", help="Skip Windows ABI preflight when running this Python runner on Windows")
    return parser


def main() -> int:
    parser = make_parser()
    args = parser.parse_args()
    if args.require_driver is None:
        args.require_driver = ["oal.canon", "oal.zwo.eaf"]
    try:
        Qualification(args).run()
        return 0
    except KeyboardInterrupt:
        print("Qualification interrupted.", file=sys.stderr)
        return 130
    except Exception as exc:
        print(f"OPENASTROLINK_BETA_RUNTIME_QUALIFICATION_FAIL: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
