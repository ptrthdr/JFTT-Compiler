import re
import subprocess
import sys
from pathlib import Path


def main():
    vm = Path(sys.argv[1]).resolve()
    program = Path(__file__).with_name("fixtures") / "write-one.mr"
    try:
        result = subprocess.run(
            [vm, program], stdin=subprocess.DEVNULL, capture_output=True,
            text=True, timeout=10,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        print(f"VM test could not run: {error}", file=sys.stderr)
        return 1

    output = re.sub(r"\x1b\[[0-9;]*m", "", result.stdout)
    values = [line[2:].strip() for line in output.splitlines() if line.startswith("> ")]
    if result.returncode != 0 or values != ["1"]:
        print(f"VM test failed: exit code {result.returncode}, output {values!r}",
              file=sys.stderr)
        print(result.stdout + result.stderr, file=sys.stderr)
        return 1

    print("VM test passed: sample program printed 1")
    return 0


if __name__ == "__main__":
    sys.exit(main())
