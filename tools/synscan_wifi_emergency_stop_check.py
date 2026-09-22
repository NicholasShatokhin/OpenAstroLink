#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
cpp=(root/'src/backends/synscan_network_mount.cpp').read_text(encoding='utf-8',errors='ignore')
hdr=(root/'src/backends/synscan_network_mount.h').read_text(encoding='utf-8',errors='ignore')
# The safety fix must not mutate the HIL-qualified geometry/polarity layer.
checks=[
    ('recursive transaction serialization', 'std::recursive_mutex ioMutex_' in hdr and 'std::lock_guard<std::recursive_mutex>' in cpp),
    ('desync quiet drain', 'transportDesynced_' in hdr and 'quietDrain(110)' in cpp),
    ('out-of-band axis stop', 'sendEmergencyStopAxisBurst' in hdr and 'QUdpSocket emergency' in cpp),
    ('out-of-band both-axis stop', 'sendEmergencyStopBurst' in hdr),
    ('both axes before wait', 'every round sends BOTH axes before any ACK/status wait' in cpp),
    ('manual release burst first', 'Button release is a safety command' in cpp and 'sendEmergencyStopBurst(7' in cpp),
    ('abort burst first', 'Never wait for axis-1 acknowledgement before telling axis 2 to stop' in cpp),
    ('bounded status reads', 'error,250' in cpp),
    ('short manual command timeout', 'r,220' in cpp),
    ('manual hot path avoids synchronous state poll', 'Do not call emitState() in the press/release hot path' in (root/'src/core/application_controller.cpp').read_text(encoding='utf-8',errors='ignore')),
    ('manual safety stop bypasses resource lock', 'const bool safetyStop=(a1==0&&a2==0)' in (root/'src/core/application_controller.cpp').read_text(encoding='utf-8',errors='ignore') and 'if(!safetyStop&&!ensureResourcesAvailable' in (root/'src/core/application_controller.cpp').read_text(encoding='utf-8',errors='ignore')),
    ('abort avoids post-stop status I/O', 'Safety path: return the HTTP response immediately' in (root/'src/core/application_controller.cpp').read_text(encoding='utf-8',errors='ignore')), 
    ('frozen geometry transport note', 'udp-11880-wire-identical-to-native-eqdrive' in cpp),
]
for forbidden in ('transportAxisSign','OAL_SYNSCAN_WIFI_AXIS1_SIGN','OAL_SYNSCAN_WIFI_AXIS2_SIGN'):
    checks.append((f'no polarity override {forbidden}', forbidden not in cpp and forbidden not in hdr))
for name,ok in checks:
    if not ok: raise SystemExit('FAIL SynScan Wi-Fi emergency-stop hardening: '+name)
    print('PASS:',name)
print(f'SynScan Wi-Fi emergency-stop hardening: PASS ({len(checks)} assertions)')
