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


def check_semantic_errors(compiler, directory):
    source = directory / "invalid.imp"
    output = directory / "invalid.mr"
    cases = [
        ("PROGRAM IS x,x BEGIN READ x; END", ":1:14: Duplicate declaration of 'x'"),
        ("PROGRAM IS BEGIN READ x; END", ":1:23: Undeclared variable 'x'"),
        ("PROGRAM IS x BEGIN WRITE x; END", ":1:26: Uninitialized variable 'x'"),
        ("PROGRAM IS BEGIN WRITE 9223372036854775808; END",
         ":1:24: Integer literal is outside the signed 64-bit range"),
    ]
    for program, diagnostic in cases:
        source.write_text(program)
        output.write_text("existing output")
        result = subprocess.run(
            [compiler, source, output], capture_output=True, text=True, timeout=10,
        )
        if result.returncode != 1 or diagnostic not in result.stderr:
            raise RuntimeError(f"Expected {diagnostic!r} for {program!r}\n{result.stderr}")
        if output.read_text() != "existing output":
            raise RuntimeError(f"Compilation error overwrote the output for {program!r}")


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
            check_semantic_errors(compiler, Path(directory))
        print("READ/WRITE tests passed: compiled program echoed 42, 0 and -17")
        print("Semantic error tests passed")
    except (OSError, subprocess.TimeoutExpired, RuntimeError) as error:
        print(f"Test failed: {error}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
