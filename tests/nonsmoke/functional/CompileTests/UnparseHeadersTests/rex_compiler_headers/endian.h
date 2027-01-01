// <cstdlib> includes another header with this name.
static int endian_rewrite_assignment;
inline int rex_endian_value() {
  endian_rewrite_assignment = 1;
  return endian_rewrite_assignment;
}
