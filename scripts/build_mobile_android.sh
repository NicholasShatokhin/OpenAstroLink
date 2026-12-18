#!/usr/bin/env bash
set -euo pipefail
QT_ANDROID_ROOT="${OAL_QT_ANDROID_ROOT:-}"
QT_HOST_PATH_VALUE="${OAL_QT_HOST_PATH:-}"
BUILD_DIR="${OAL_ANDROID_BUILD_DIR:-build/mobile-android-arm64}"
PACKAGE="${1:-apk}"
if [[ -z "$QT_ANDROID_ROOT" ]]; then
  echo "ERROR: set OAL_QT_ANDROID_ROOT to the Qt 6 Android arm64_v8a kit" >&2
  exit 2
fi
QT_CMAKE="$QT_ANDROID_ROOT/bin/qt-cmake"
[[ -x "$QT_CMAKE" ]] || { echo "ERROR: $QT_CMAKE not found/executable" >&2; exit 2; }
args=(-S mobile/android -B "$BUILD_DIR" -DQT_ANDROID_BUILD_ALL_ABIS=OFF)
[[ -n "$QT_HOST_PATH_VALUE" ]] && args+=("-DQT_HOST_PATH=$QT_HOST_PATH_VALUE")
"$QT_CMAKE" "${args[@]}"
cmake --build "$BUILD_DIR" --parallel
cmake --build "$BUILD_DIR" --target "$PACKAGE"
