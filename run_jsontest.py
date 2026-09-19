# -*- coding: utf-8 -*-
import os, subprocess, sys
from collections import Counter
from pathlib import Path

RUNNER = r"D:\VS\cpp-cjson\build\debug\bin\Debug\jsontest_runner.exe"
SUITE  = r"D:\VS\cpp-cjson\JSONTestSuite\test_parsing"
TIMEOUT = 3
VERBOSE = False

def expect(name):
    if name.startswith("y_"): return True
    if name.startswith("n_"): return False
    return None          # i_ 跳过

def main():
    if not os.path.isfile(RUNNER):
        print("runner 不存在:", RUNNER); sys.exit(1)
    if not os.path.isdir(SUITE):
        print("用例目录不存在:", SUITE); sys.exit(1)

    files = sorted(f for f in os.listdir(SUITE) if f.endswith(".json"))
    stat = Counter()
    for fn in files:
        exp = expect(fn)
        if exp is None:
            stat["skip"] += 1
            continue
        path = os.path.join(SUITE, fn)
        try:
            result = subprocess.run([RUNNER, path], timeout=TIMEOUT,
                                    capture_output=True, text=True)
            rc = result.returncode
            if VERBOSE and rc != 0:
                print(f"STDERR {fn}: {result.stderr.strip()}")
        except subprocess.TimeoutExpired:
            stat["err"] += 1
            print(f"TIMEOUT {fn}")
            continue
        except Exception as e:
            stat["err"] += 1
            print(f"ERR {fn}: {e}")
            continue
        got = (rc == 0)
        if got == exp:
            stat["pass"] += 1
            if VERBOSE: print(f"PASS  {fn}")
        else:
            stat["wrong"] += 1
            print(f"WRONG {fn}  expect={'OK' if exp else 'FAIL'}  got={'OK' if got else 'FAIL'}")
    print(f"{stat['pass']} pass  {stat['wrong']} wrong  {stat['skip']} skip  {stat['err']} err")

main()