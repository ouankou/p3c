"""Change _BitInt literals of C and C++ programs, and run the results.

__int128 literals stay as they are."""

from pathlib import Path
import subprocess
import sys
import tempfile

translator, cc, cxx = sys.argv[1:]
source = """
#include <stdio.h>
typedef const unsigned _BitInt(24) named_bit_int;
typedef _BitInt(7) size_8;
typedef unsigned _BitInt(9) size_16;
typedef named_bit_int size_32;
typedef _BitInt(33) size_64;
typedef _BitInt(65) size_128;
#define CHECK(X) char check_##X[sizeof(size_##X) * 8 == X ? 1 : -1]
CHECK(8); CHECK(16); CHECK(32); CHECK(64); CHECK(128);
#if __BITINT_MAXWIDTH__ >= 200
typedef unsigned _BitInt(200) size_256;
CHECK(256);
#endif
#ifdef __cplusplus
#define LITERAL(X) X##__wb
#define UNSIGNED_LITERAL(X) X##__uwb
#else
#define LITERAL(X) X##wb
#define UNSIGNED_LITERAL(X) X##uwb
#endif
#define TYPE(X) _Generic(X, _BitInt(4): 4, unsigned _BitInt(4): 40, \\
                         _BitInt(100): 100, default: 0)
int main(void) {
  __auto_type a = LITERAL(6);
  __auto_type b = UNSIGNED_LITERAL(14);
  __auto_type c = LITERAL(633825300114114700748351602686);
  printf("%d %d ", TYPE(a), (int)a);
  printf("%d %d ", TYPE(b), (int)b);
  printf("%d %d ", TYPE(c), (int)(c % 1000));
  __int128 d = 5i128;
  unsigned __int128 e = 340282366920938463463374607431768211455ui128;
  printf("%d %d\\n", (int)d, (int)(e >> 125));
  return 0;
}
"""
with tempfile.TemporaryDirectory(prefix="rex_bit_int_literal_") as directory:
    root = Path(directory)
    for suffix, compiler, standard in (("c", cc, "c23"), ("cpp", cxx, "c++17")):
        options = ["-std=" + standard, "-fms-extensions"]
        original = root / ("rex_bit_int_literal." + suffix)
        original.write_text(source)
        changed = root / ("rex_changed." + suffix)
        subprocess.run([translator, *options, "-c", str(original),
                        "-rose:output", str(changed)], cwd=root, check=True)
        for path, expected in ((original, "4 6 40 14 100 686 5 7\n"),
                               (changed, "4 7 40 15 100 687 5 7\n")):
            executable = root / (path.name + ".out")
            subprocess.run([compiler, *options, str(path), "-o",
                            str(executable)], cwd=root, check=True)
            output = subprocess.run([str(executable)], check=True, text=True,
                                    stdout=subprocess.PIPE).stdout
            assert output == expected, (path.name, output)
