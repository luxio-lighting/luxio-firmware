#!/usr/bin/env python3
"""Exercise production control workspace reuse with large object allocations denied."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parent.parent
source = (root / 'Luxio/src/main.cpp').read_text()
fixture = (root / 'tools/test-control-workspace.cpp').read_text()
start = source.index('  controlRequest.reset(', source.index('void setup()'))
fixture = fixture.replace('// PRODUCTION_RESERVE', source[start:source.index('  prefs.begin(', start)])
start = source.index('  auto *request = controlRequest.get();', source.index('size_t dispatch('))
fixture = fixture.replace('// PRODUCTION_ACQUIRE', source[start:source.index('  ScriptPtr responseScript;', start)])
start = source.index('    case luxio_Operation_GET_STATE: break;')
fixture = fixture.replace('// PRODUCTION_CONTROLS', source[start:source.index('    case luxio_Operation_SET_CONFIG:', start)])
start = source.index('  pb_release(luxio_Request_fields, request);', source.index('size_t dispatch('))
fixture = fixture.replace('// PRODUCTION_RELEASE', source[start:source.index('  responseScript.reset();', start)])
folder = root / '.sdk/control-workspace'; folder.mkdir(parents=True, exist_ok=True)
cpp = folder / 'test.cpp'; cpp.write_text(fixture)
objects = []
for path in ['Luxio/src/luxio.pb.c', 'Luxio/src/vendor/nanopb/pb_common.c', 'Luxio/src/vendor/nanopb/pb_encode.c', 'Luxio/src/vendor/nanopb/pb_decode.c']:
    obj = folder / (Path(path).name + '.o'); objects.append(str(obj))
    subprocess.run(['cc', '-DPB_ENABLE_MALLOC', '-fsanitize=address,undefined', '-I', str(root / 'Luxio/src/vendor/nanopb'), '-c', str(root / path), '-o', str(obj)], check=True)
subprocess.run(['c++', '-std=c++17', '-DPB_ENABLE_MALLOC', '-fsanitize=address,undefined', '-I', str(root / 'Luxio/src'), '-I', str(root / 'Luxio/src/vendor/nanopb'), str(cpp), *objects, '-o', str(folder / 'test')], check=True)
subprocess.run([str(folder / 'test')], check=True)
