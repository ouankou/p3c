#!/usr/bin/env python3
"""Move a subscripted local array, but keep one whose storage outlives the block.

A declaration also stays outside a loop when one iteration leaves a value for
the next, and moves into the loop body when each iteration writes it first.
"""

from pathlib import Path
import re
import subprocess
import sys
import tempfile


def main():
    tool, compiler, specimen = (str(Path(arg).absolute()) for arg in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="rex-subscripted-array-") as temporary:
        work = Path(temporary)

        def run(source, name):
            executable = work / name
            subprocess.run([compiler, "-std=c++17", source, "-o", str(executable)],
                           check=True, cwd=work)
            return subprocess.run([str(executable)], check=True, cwd=work,
                                  capture_output=True, text=True).stdout

        expected = run(specimen, "original")
        output = work / "moved.C"
        subprocess.run([tool, "-rose:verbose", "0", "-std=c++17", "-c", specimen,
                        "-rose:output", str(output)], check=True, cwd=work)
        text = output.read_text()
        checks = (
            (r"if \(n > 0\) \{\s*int rex_moved\[4\];", "subscripted array was not moved"),
            (r"rex_decayed\(int n\) \{\s*int rex_kept\[4\];", "decayed array was moved"),
            (r"rex_element\(int n\) \{\s*int rex_held\[4\];", "element-address array was moved"),
            (r"rex_carried_element\(int n\) \{\s*int rex_carried\[1\];",
             "loop-carried array was moved into the loop"),
            (r"rex_carried_scalar\(int n\) \{\s*int rex_count;",
             "loop-carried scalar was moved into the loop"),
            (r"rex_carried_handler\(int n\) \{\s*int rex_caught\[1\];",
             "array carried through a handler was moved into the loop"),
            (r"\{\s*int rex_fresh;\s*rex_fresh = i \* 2;",
             "per-iteration scalar was not moved into the loop"),
        )
        for pattern, failure in checks:
            if not re.search(pattern, text):
                raise AssertionError(f"{failure}:\n{text}")
        actual = run(str(output), "moved")
        if actual != expected:
            raise AssertionError(f"moved program printed {actual!r}, not {expected!r}")
    print("subscripted array moves; escaping and loop-carried storage stays")


if __name__ == "__main__":
    main()
