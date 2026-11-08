# -*- coding: utf-8 -*-
# run_cli_test.py -- 测试 cli.exe 的五条用例
# 用法: python run_cli_test.py <cli.exe的路径>
import subprocess, sys, os

CLI = sys.argv[1] if len(sys.argv) > 1 else r"build\debug\bin\Debug\jsoncli.exe"
# CreateProcess 不认相对路径，统一转成绝对路径；不存在就提前报清楚，别抛 FileNotFoundError
CLI = os.path.abspath(CLI)
if not os.path.isfile(CLI):
    sys.exit(f"cli not found: {CLI}\nbuild it first: cmake --build build\\debug --config Debug")

GOOD = r"build\cli_test\good.json"
BAD  = r"build\cli_test\bad.json"

# 准备测试文件
os.makedirs(os.path.dirname(GOOD), exist_ok=True)
with open(GOOD, "w", encoding="utf-8") as f:
    f.write('{"name":"test","arr":[1,2.5,true,null],"obj":{"x":"hi\\u4f60"}}')
with open(BAD, "w", encoding="utf-8") as f:
    f.write('{"name": "test",}')   # 多一个逗号，故意写错

# (说明, 参数列表, 期望退出码, 输出中应包含的字符串)
CASES = [
    ("pretty 正常",   [GOOD, "--pretty"], 0, '"name"'),
    ("minify 正常",   [GOOD, "--minify"], 0, '{"name":'),
    ("坏 JSON",       [BAD,  "--pretty"], 3, "解析失败"),
    ("文件不存在",    [r"build\cli_test\ghost.json", "--pretty"], 2, "无法打开"),
    ("flag 敲错",     [GOOD, "--prety"],  1, "jsoncli"),
]

fails = 0
for name, args, want_rc, want_str in CASES:
    r = subprocess.run([CLI] + args, capture_output=True,
                       text=True, encoding="gbk",
                       errors="replace", timeout=5)

    ok = (r.returncode == want_rc) and (want_str in r.stdout + r.stderr)
    mark = "PASS" if ok else "FAIL"
    if not ok:
        fails += 1
        print(f"{mark} {name}: rc={r.returncode}(期望{want_rc}) out={r.stdout.strip()!r} err={r.stderr.strip()!r}")
    else:
        print(f"{mark} {name}")

print(f"\n{len(CASES)-fails}/{len(CASES)} 通过")
sys.exit(1 if fails else 0)
