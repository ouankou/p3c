// A line marker in a source file can name Clang's predefines buffer.  The
// comments and declarations after it are still written in this file.
# 1 "<built-in>"
// A comment under a line marker that names the built-in buffer.
int predefines_line_marker_value(int value) { return value + 1; }
# 1 "<command line>"
// A comment under a line marker that names the command-line buffer.
struct PredefinesLineMarker {
  int member;
};

int predefines_line_marker_use() {
  PredefinesLineMarker marked{predefines_line_marker_value(1)};
  return marked.member;
}
