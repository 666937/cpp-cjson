# -*- coding: utf-8 -*-
"""Golden tests for jsoncli: input document -> exact output bytes.

usage:
    python run_golden.py                       # default Debug build
    python run_golden.py build\\release\\bin\\Release\\jsoncli.exe

Case files live in test/golden/ and are paired by name prefix:

    <name>.in.json      the input document
    <name>.min.json     expected --minify output, compared byte for byte
    <name>.pretty.json  expected --pretty output, compared byte for byte
    <name>.semantic     no expected bytes; only requires that the printed
                        document parses back to the same values

Rules:
    * Line endings are normalised to \\n on both sides (std::cout on Windows
      turns every \\n into \\r\\n), and one trailing newline is stripped,
      because the CLI ends its output with std::endl. Everything else must
      match byte for byte.
    * Expected files are the spec. If you change the formatter on purpose,
      update them in the same commit and say why in the message.

Exit code: 0 all pass, 1 some failed, 2 setup problem.
"""

import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_CLI = os.path.join(HERE, "build", "debug", "bin", "Debug", "jsoncli.exe")
CLI = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_CLI
CASES = os.path.join(HERE, "test", "golden")


def strip_tail(b):
    return b.replace(b"\r\n", b"\n").rstrip(b"\n")


def run_cli(path, mode):
    p = subprocess.run([CLI, path, mode], capture_output=True)
    return p.returncode, p.stdout, p.stderr


def hex_window(b, at, w=12):
    lo, hi = max(0, at - w), min(len(b), at + w)
    return " ".join("%02x" % x for x in b[lo:hi])


def byte_diff(exp, got):
    n = min(len(exp), len(got))
    at = n
    for i in range(n):
        if exp[i] != got[i]:
            at = i
            break
    out = ["    expected %d bytes, got %d bytes" % (len(exp), len(got)),
           "    first difference at byte %d" % at,
           "    expected around it: %s" % hex_window(exp, at),
           "    actual   around it: %s" % hex_window(got, at)]
    return "\n".join(out)


def compare_values(a, b, path="$"):
    """Return a message for the first difference, or None."""
    if isinstance(a, bool) or isinstance(b, bool):
        return None if a == b else "%s: %r -> %r" % (path, a, b)
    if isinstance(a, (int, float)) and isinstance(b, (int, float)):
        return None if float(a) == float(b) else "%s: %r -> %r" % (path, a, b)
    if isinstance(a, str) and isinstance(b, str):
        return None if a == b else "%s: %r -> %r" % (path, a, b)
    if isinstance(a, dict) and isinstance(b, dict):
        for k in a:
            if k not in b:
                return "%s.%s: missing" % (path, k)
            msg = compare_values(a[k], b[k], "%s.%s" % (path, k))
            if msg:
                return msg
        for k in b:
            if k not in a:
                return "%s.%s: unexpected key" % (path, k)
        return None
    if isinstance(a, list) and isinstance(b, list):
        if len(a) != len(b):
            return "%s: length %d -> %d" % (path, len(a), len(b))
        for i, (x, y) in enumerate(zip(a, b)):
            msg = compare_values(x, y, "%s[%d]" % (path, i))
            if msg:
                return msg
        return None
    if isinstance(a, type(None)) and isinstance(b, type(None)):
        return None
    return "%s: %s vs %s" % (path, type(a).__name__, type(b).__name__)


def main():
    if not os.path.isfile(CLI):
        print("cli not found: %s" % CLI)
        print("build it first: cmake --build build\\debug --config Debug")
        return 2
    if not os.path.isdir(CASES):
        print("case dir not found: %s" % CASES)
        return 2

    names = sorted(f[: -len(".in.json")] for f in os.listdir(CASES) if f.endswith(".in.json"))
    if not names:
        print("no cases in %s" % CASES)
        return 2

    passed = failed = 0
    failures = []

    for name in names:
        inp = os.path.join(CASES, name + ".in.json")

        for mode, ext in (("--minify", ".min.json"), ("--pretty", ".pretty.json")):
            expected_path = os.path.join(CASES, name + ext)
            if not os.path.isfile(expected_path):
                continue
            rc, out, err = run_cli(inp, mode)
            if rc != 0:
                print("FAIL  %-22s %-8s exit=%d %s"
                      % (name, mode, rc, err.decode("utf-8", "replace").strip()))
                failed += 1
                failures.append((name, mode))
                continue
            with open(expected_path, "rb") as f:
                expected = strip_tail(f.read())
            actual = strip_tail(out)
            if actual == expected:
                print("pass  %-22s %-8s" % (name, mode))
                passed += 1
            else:
                print("FAIL  %-22s %-8s" % (name, mode))
                print(byte_diff(expected, actual))
                failed += 1
                failures.append((name, mode))

        if os.path.isfile(os.path.join(CASES, name + ".semantic")):
            rc, out, err = run_cli(inp, "--minify")
            if rc != 0:
                print("FAIL  %-22s %-8s exit=%d %s"
                      % (name, "--minify", rc, err.decode("utf-8", "replace").strip()))
                failed += 1
                failures.append((name, "semantic"))
                continue
            try:
                with open(inp, "rb") as f:
                    src = json.loads(f.read().decode("utf-8"))
                dst = json.loads(out.decode("utf-8"))
            except Exception as exc:
                print("FAIL  %-22s %-8s value round-trip: not valid JSON after print (%s)"
                      % (name, "semantic", exc))
                failed += 1
                failures.append((name, "semantic"))
                continue
            msg = compare_values(src, dst)
            if msg is None:
                print("pass  %-22s %-8s" % (name, "semantic"))
                passed += 1
            else:
                print("FAIL  %-22s %-8s value round-trip" % (name, "semantic"))
                print("    %s" % msg)
                failed += 1
                failures.append((name, "semantic"))

    total = passed + failed
    print("")
    print("%d/%d pass, %d fail" % (passed, total, failed))
    if failures:
        print("failing: " + ", ".join("%s%s" % (n, " " + m) for n, m in failures))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
