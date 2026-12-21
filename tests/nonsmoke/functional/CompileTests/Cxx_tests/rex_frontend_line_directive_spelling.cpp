// A `#line` directive and a line marker are written in the output as the
// source writes them.  The marker's flag puts the lines after it in a
// system header, where a C library function may be redeclared without the
// exception specification its header gave it.
int rex_line_before(int value) { return value; }

#line 40 "rex_line_directive_renamed.cpp"
int rex_line_after(int value) { return value + 1; }

extern "C" {
# 7 "/usr/include/rex_line_marker_header.h" 3
extern int rex_line_marker_function(int value) noexcept;
}
extern int rex_line_marker_function(int);
