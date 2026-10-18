# -*- coding: utf-8 -*-
# fuzz.py -- mutate seed JSONs randomly, runner must never crash
# usage: python fuzz.py <runner_exe> [cases]
import os, random, subprocess, sys

RUNNER = sys.argv[1] if len(sys.argv) > 1 else r"build\asan\bin\Debug\jsontest_runner.exe"
SUITE  = r"JSONTestSuite\test_parsing"
N_CASES = int(sys.argv[2]) if len(sys.argv) > 2 else 20000

def mutate(data: bytes) -> bytes:
    b = bytearray(data)
    for _ in range(random.randint(1, 10)):
        if not b: break
        i = random.randrange(len(b))
        op = random.random()
        if op < 0.4:   b[i] = random.randrange(256)       # flip a byte
        elif op < 0.7: del b[i]                           # delete a byte
        else:          b.insert(i, random.randrange(256)) # insert a byte
    return bytes(b)

seeds = []
for fn in os.listdir(SUITE):
    if fn.endswith(".json"):
        with open(os.path.join(SUITE, fn), "rb") as f:
            seeds.append(f.read())
print("seeds:", len(seeds), " cases:", N_CASES)

crashes = 0
for i in range(N_CASES):
    data = mutate(random.choice(seeds))
    tmp = r"build\fuzz_case.json"
    with open(tmp, "wb") as f:
        f.write(data)
    try:
        rc = subprocess.run([RUNNER, tmp], timeout=3, capture_output=True).returncode
        if rc not in (0, 1):
            crashes += 1
            os.replace(tmp, rf"build\crash_{i}.json")
            print(f"CRASH rc={rc}  saved build\\crash_{i}.json")
    except subprocess.TimeoutExpired:
        crashes += 1
        print(f"HANG at case {i}")

print(f"{N_CASES} cases, {crashes} crashes/hangs")
sys.exit(1 if crashes else 0)