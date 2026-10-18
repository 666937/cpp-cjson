# -*- coding: utf-8 -*-
# gen_bench.py -- generate benchmark files: sizes x kinds
import os
SIZES = [0.25, 1, 4, 8]      # MB
ITEMS_PER_MB = 8000          # ~1MB per 8000 fragment records

def fragment(i):   # many small objects: pool's main battlefield
    return '{"id":%d,"name":"item_%06d","data":"%s","score":%d.5}' % (i, i, 'x'*50, i % 100)

def stringy(i):    # few long strings: pool barely helps
    return '{"blob":"%s"}' % ('y' * 2000)

os.makedirs(r"build\bench", exist_ok=True)
for mb in SIZES:
    n = int(mb * ITEMS_PER_MB)
    for kind, gen in (("fragment", fragment), ("stringy", stringy)):
        path = rf"build\bench\{kind}_{mb}mb.json"
        with open(path, "w") as f:
            f.write('[' + ','.join(gen(i) for i in range(n)) + ']')
        print("done", path)