import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


def check_vm(vm, program, expected, data=""):
    result = subprocess.run(
        [vm, program], input=data, capture_output=True, text=True, timeout=10,
    )

    output = re.sub(r"\x1b\[[0-9;]*m", "", result.stdout)
    values = re.findall(r"^(?:\? )*> ([^\r\n]*)", output, re.MULTILINE)
    if result.returncode != 0 or values != expected:
        raise RuntimeError(
            f"{program.name}: VM exit code {result.returncode}, "
            f"expected {expected!r}, got {values!r}\n{result.stdout}{result.stderr}"
        )


def main():
    vm = Path(sys.argv[1]).resolve()
    tests = Path(__file__).resolve().parent
    compiler = tests.parent / "kompilator"
    try:
        check_vm(vm, tests / "fixtures" / "write-one.mr", ["1"])
        print("VM test passed: sample program printed 1")
        with TemporaryDirectory() as directory:
            output = Path(directory) / "echo.mr"
            source = tests / "fixtures" / "echo.imp"
            result = subprocess.run(
                [compiler, source, output], capture_output=True, text=True, timeout=10,
            )
            if result.returncode != 0:
                raise RuntimeError(f"{source.name}: compilation failed\n{result.stderr}")
            for value in ("42", "0", "-17"):
                check_vm(vm, output, [value], f"{value}\n")
        print("READ/WRITE tests passed: compiled program echoed 42, 0 and -17")
    except (OSError, subprocess.TimeoutExpired, RuntimeError) as error:
        print(f"Test failed: {error}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
