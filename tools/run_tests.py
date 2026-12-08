#!/usr/bin/env python3
"""Runs the tests in tests/. One test = one kernel build + one QEMU run.

usage:  python3 tools/run_tests.py            all tests
        python3 tools/run_tests.py boot ...   only these

See tests/README.md for the .expect format.
"""
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
TIMEOUT_S = 5
QEMU = ["qemu-system-arm", "-M", "mps2-an386", "-display", "none", "-monitor", "none",
        "-serial", "stdio", "-no-reboot", "-icount", "shift=5"]


def run_test(name):
    """Returns (passed, reason)."""
    expect_file = ROOT / "tests" / f"{name}.expect"
    if not expect_file.exists():
        return False, f"no file tests/{name}.expect"

    build = subprocess.run(["make", f"TEST={name}"], cwd=ROOT, capture_output=True, text=True)
    if build.returncode != 0:
        return False, "build failed:\n" + build.stderr.strip()

    elf = ROOT / "build" / f"test-{name}" / "cortex-microkernel.elf"
    out_file = elf.parent / "output.txt"
    timed_out = False
    try:
        run = subprocess.run(QEMU + ["-kernel", str(elf)], capture_output=True,
                             stdin=subprocess.DEVNULL, timeout=TIMEOUT_S)
        output = run.stdout
    except subprocess.TimeoutExpired as e:
        timed_out = True
        output = e.stdout or b""
    output = output.decode(errors="replace")
    out_file.write_text(output)
    where = f"(output: {out_file.relative_to(ROOT)})"

    if timed_out:
        return False, f"no halt within {TIMEOUT_S} s {where}"

    position = 0
    for line in expect_file.read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("!"):
            if line[1:] in output:
                return False, f"forbidden text appeared: {line[1:]!r} {where}"
            continue
        found = output.find(line, position)
        if found < 0:
            return False, f"missing, or out of order: {line!r} {where}"
        position = found + len(line)
    return True, ""


def main():
    names = sys.argv[1:] or sorted(p.stem for p in (ROOT / "tests").glob("*.expect"))
    failed = 0
    for name in names:
        passed, reason = run_test(name)
        print(f"{'PASS' if passed else 'FAIL'}  {name}")
        if not passed:
            failed += 1
            print("      " + reason.replace("\n", "\n      "))
    print(f"\n{len(names) - failed} of {len(names)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
