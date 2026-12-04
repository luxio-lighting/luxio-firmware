#!/usr/bin/env python3
"""Verify Bluetooth defaults, saved settings, legacy edits and startup gating."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parent.parent
source = (root / 'Luxio/src/main.cpp').read_text()
fixture = (root / 'tools/test-bluetooth-settings.cpp').read_text()
for marker, prefix in [('DEFAULT', '  if (!state.config.has_bluetooth)'), ('RETAIN', '      if (!c.has_bluetooth)'), ('RESTART', '      if (radioChanged) radioRestartAt')]:
    fixture = fixture.replace('// ' + marker, next(line for line in source.splitlines() if line.startswith(prefix)))
start = source.index('      const bool radioChanged =')
end = source.index('#if !LUXIO_LED_SPI_DMA', start)
fixture = fixture.replace('// CHANGED', source[start:end])
start = source.index('      if (radioChanged) {', source.index('case luxio_Operation_SET_CONFIG:'))
end = source.index('      uint8_t saved[', start)
fixture = fixture.replace('// STAGE', source[start:end])
fixture = fixture.replace('// RESUME', next(line for line in source.splitlines() if 'if (radioChanged && !prefs.putBool("resume-output"' in line))
start = source.index('  if (state.config.bluetooth.enabled) {', source.index('void setup()'))
end = source.index('  // Start Matter/cloud', start)
fixture = fixture.replace('// STARTUP', source[start:end])
folder = root / '.sdk/bluetooth-settings-test'; folder.mkdir(parents=True, exist_ok=True)
cpp = folder / 'test.cpp'; cpp.write_text(fixture)
objects = []
for path in ['Luxio/src/luxio.pb.c', 'Luxio/src/vendor/nanopb/pb_common.c', 'Luxio/src/vendor/nanopb/pb_encode.c', 'Luxio/src/vendor/nanopb/pb_decode.c']:
    obj = folder / (Path(path).name + '.o'); objects.append(str(obj))
    subprocess.run(['cc', '-DPB_ENABLE_MALLOC', '-fsanitize=address,undefined', '-I', str(root / 'Luxio/src/vendor/nanopb'), '-c', str(root / path), '-o', str(obj)], check=True)
subprocess.run(['c++', '-std=c++17', '-DPB_ENABLE_MALLOC', '-fsanitize=address,undefined', '-I', str(root / 'Luxio/src'), '-I', str(root / 'Luxio/src/vendor/nanopb'), str(cpp), *objects, '-o', str(folder / 'test')], check=True)
subprocess.run([str(folder / 'test')], check=True)
