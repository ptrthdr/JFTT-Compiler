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
        ("PROGRAM IS x BEGIN x := x + 1; END", ":1:25: Uninitialized variable 'x'"),
        ("PROGRAM IS x BEGIN x := 1 + y; END", ":1:29: Undeclared variable 'y'"),
        ("PROGRAM IS BEGIN x := 1; END", ":1:18: Undeclared variable 'x'"),
        ("PROGRAM IS x,y BEGIN READ x; IF x = 0 THEN y := 1; ENDIF\nWRITE y; END",
         ":2:7: Uninitialized variable 'y'"),
        ("PROGRAM IS x,y BEGIN READ x; IF x = 0 THEN y := 1; ELSE\nWRITE y; ENDIF END",
         ":2:7: Uninitialized variable 'y'"),
        ("PROGRAM IS x BEGIN\nIF x > 0 THEN WRITE 1; ENDIF END",
         ":2:4: Uninitialized variable 'x'"),
        ("PROGRAM IS x,y BEGIN READ x; WHILE x > 0 DO y := 1; ENDWHILE\nWRITE y; END",
         ":2:7: Uninitialized variable 'y'"),
        ("PROGRAM IS x BEGIN\nWHILE x > 0 DO x := 0; ENDWHILE END",
         ":2:7: Uninitialized variable 'x'"),
        ("PROGRAM IS BEGIN FOR i FROM 1 TO 2 DO\ni := 3; ENDFOR END",
         ":2:1: Cannot modify FOR iterator 'i'"),
        ("PROGRAM IS BEGIN FOR i FROM 2 DOWNTO 1 DO\nREAD i; ENDFOR END",
         ":2:6: Cannot modify FOR iterator 'i'"),
        ("PROGRAM IS BEGIN FOR i FROM 1 TO 2 DO WRITE i; ENDFOR\nWRITE i; END",
         ":2:7: Undeclared variable 'i'"),
        ("PROGRAM IS x BEGIN FOR i FROM 2 TO 1 DO x := i; ENDFOR\nWRITE x; END",
         ":2:7: Uninitialized variable 'x'"),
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


def compile_program(compiler, source, output):
    result = subprocess.run(
        [compiler, source, output], capture_output=True, text=True, timeout=10,
    )
    if result.returncode != 0:
        raise RuntimeError(f"{source.name}: compilation failed\n{result.stderr}")


def main():
    vm = Path(sys.argv[1]).resolve()
    tests = Path(__file__).resolve().parent
    compiler = tests.parent / "kompilator"
    try:
        check_vm(vm, tests / "fixtures" / "write-one.mr", ["1"])
        print("VM test passed: sample program printed 1")
        with TemporaryDirectory() as directory:
            directory = Path(directory)
            output = directory / "echo.mr"
            compile_program(compiler, tests / "fixtures" / "echo.imp", output)
            for value in ("42", "0", "-17"):
                check_vm(vm, output, [value], f"{value}\n")
            output = directory / "scalars.mr"
            compile_program(compiler, tests / "fixtures" / "scalars.imp", output)
            check_vm(vm, output, ["45", "3", "-47", "-47"], "42\n")
            output = directory / "if.mr"
            compile_program(compiler, tests / "fixtures" / "if.imp", output)
            check_vm(vm, output, ["0"], "-3\n")
            check_vm(vm, output, ["7"], "7\n")
            output = directory / "loops.mr"
            compile_program(compiler, tests / "fixtures" / "loops.imp", output)
            check_vm(vm, output, ["1", "2", "2"], "0\n")
            check_vm(vm, output, ["3", "2", "1", "1", "2", "2"], "3\n")
            output = directory / "for.mr"
            compile_program(compiler, tests / "fixtures" / "for.imp", output)
            check_vm(vm, output, ["1", "2", "3", "2", "2", "1", "1", "0", "0", "8"], "1\n3\n")
            check_vm(vm, output, ["2", "2", "1", "1", "0", "0", "8"], "3\n1\n")
            check_semantic_errors(compiler, directory)
        print("READ/WRITE tests passed: compiled program echoed 42, 0 and -17")
        print("Scalar assignment and arithmetic tests passed")
        print("IF tests passed: both branches ran on the VM")
        print("WHILE and REPEAT tests passed")
        print("FOR tests passed: both directions, captured bounds and nested iterators")
        print("Semantic error tests passed")
    except (OSError, subprocess.TimeoutExpired, RuntimeError) as error:
        print(f"Test failed: {error}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
