#!/usr/bin/env python3
"""Exercise the production memory snapshot using deterministic heap ownership."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parent.parent
source = (root / 'Luxio/src/main.cpp').read_text()
start = source.index('    // One heap snapshot includes')
end = source.index('    memory.matter_estimated = matterMemoryEstimate != 0;', start) + len('    memory.matter_estimated = matterMemoryEstimate != 0;')
fixture = (root / 'tools/test-memory-usage.cpp').read_text().replace('// PRODUCTION_SNAPSHOT', source[start:end])
folder = root / '.sdk/memory-usage-test'; folder.mkdir(parents=True, exist_ok=True)
cpp = folder / 'test.cpp'; cpp.write_text(fixture)
subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined', '-I', str(root / 'Luxio/src'), '-I', str(root / 'Luxio/src/vendor/nanopb'), str(cpp), '-o', str(folder / 'test')], check=True)
subprocess.run([str(folder / 'test')], check=True)
