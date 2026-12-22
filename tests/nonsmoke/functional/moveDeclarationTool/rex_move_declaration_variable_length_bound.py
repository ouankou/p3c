#!/usr/bin/env python3
"""Keep declarations with variable-length array bounds where they are reached."""

from pathlib import Path
import re
import subprocess
import sys
import tempfile


def main():
    tool, compiler, specimen = (str(Path(arg).absolute()) for arg in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="rex-variable-length-bound-") as temporary:
        work = Path(temporary)

        def run(source, name):
            executable = work / name
            subprocess.run([compiler, "-std=c11", source, "-o", str(executable)],
                           check=True, cwd=work)
            return subprocess.run([str(executable)], check=True, cwd=work,
                                  capture_output=True, text=True).stdout

        expected = run(specimen, "original")
        output = work / "moved.c"
        subprocess.run([tool, "-rose:verbose", "0", "-std=c11", "-c", specimen,
                        "-rose:output", str(output)], check=True, cwd=work)
        text = output.read_text()
        pattern = (r"rex_bounds\(int flag\) \{\s*int rex_array\[rex_next_size\(\)\];"
                   r"\s*int \(\*rex_row\)\[rex_next_size\(\)\];")
        if not re.search(pattern, text):
            raise AssertionError(f"a declaration with a variable bound moved:\n{text}")
        actual = run(str(output), "moved")
        if actual != expected:
            raise AssertionError(f"moved program printed {actual!r}, not {expected!r}")
    print("declarations with variable-length bounds stay where they are reached")


if __name__ == "__main__":
    main()
