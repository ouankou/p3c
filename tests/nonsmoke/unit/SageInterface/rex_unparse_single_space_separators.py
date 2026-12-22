#!/usr/bin/env python3
"""An else before a braced body and an implicit member access print one space."""

from pathlib import Path
import subprocess
import sys
import tempfile

SOURCE = r'''struct S {
  double m_a;
  int m_count;
  double g(double *b, int i) {
    double d = 0;
    if (i) {
      d = m_a / b[i];
    } else {
      d = 1 + m_a;
    }
    if (i) {
      --m_count;
    } else if (m_count) {
      ++m_count;
    } else
      d = -m_a;
    return m_a;
  }
};
'''

EXPECTED = (
    "      d = m_a / b[i];\n",
    "    } else {\n",
    "      d = 1 + m_a;\n",
    "      --m_count;\n",
    "    } else if (m_count) {\n",
    "      ++m_count;\n",
    "    return m_a;\n",
)

translator = sys.argv[1]
with tempfile.TemporaryDirectory(prefix="rex-unparse-separators-") as directory:
    work = Path(directory)
    source = work / "rex_separators.C"
    source.write_text(SOURCE)
    output = work / "rose_rex_separators.C"
    subprocess.run([translator, "-std=c++17", "-c", str(source), "-rose:output",
                    str(output)], check=True, cwd=work)
    lines = output.read_text().splitlines(keepends=True)
    for line in EXPECTED:
        if line not in lines:
            raise AssertionError(f"missing {line!r} in:\n{''.join(lines)}")
    if any("  " in line.strip() for line in lines):
        raise AssertionError(f"doubled separator in:\n{''.join(lines)}")
print("else and implicit member access separators are single spaces")
