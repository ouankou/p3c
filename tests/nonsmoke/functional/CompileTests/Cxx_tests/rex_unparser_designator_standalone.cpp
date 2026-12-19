// A designated initializer's designators can be printed on their own: each
// designator, and the designator list, which concatenates them as in
// `.ends[N - 3].y`.  A designator brackets its operands, which keep only their
// source parentheses.
enum { N = 4 };

struct point {
  int x, y;
};
struct line {
  point ends[2];
};

int squares[6] = {[4] = 16, [N - 2] = 4};
int widths[8] = {[0 ... N - 1] = 1, [(N)... 7] = 2};
point p = {.x = 1, .y = 2};
line l = {.ends[N - 3].y = 5};

int main() {
  return squares[4] + squares[2] + widths[3] + widths[7] + p.x + p.y +
         l.ends[1].y - 31;
}
