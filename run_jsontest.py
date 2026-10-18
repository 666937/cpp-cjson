# -*- coding: utf-8 -*-
import os, subprocess, sys
from collections import Counter
from pathlib import Path

# 用法：python run_jsontest.py [runner路径]
# 不带参数用默认 Debug 构建；带参数可指向其他构建（如强制池版本）的 runner
RUNNER = sys.argv[1] if len(sys.argv) > 1 else \
    r"D:\VS\cpp-cjson\build\debug\bin\Debug\jsontest_runner.exe"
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
            if rc not in (0, 1):        # runner 只会正常返回 0/1，其他都是崩溃/异常退出
                stat["err"] += 1
                print(f"CRASH {fn}  rc={rc}")
                continue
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
    return 1 if (stat['wrong'] or stat['err']) else 0

if __name__ == "__main__":
    sys.exit(main())