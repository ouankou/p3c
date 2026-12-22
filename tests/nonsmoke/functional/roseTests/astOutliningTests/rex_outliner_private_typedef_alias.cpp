// A member function's outlined statement captures a local whose type is a
// private member typedef.  A function outlined into another file cannot name
// rex_holder::rex_cursor, so it declares a local alias for it; the captured
// local must still bind to its replacement there.
class rex_holder {
public:
  int rex_compare();

private:
  typedef int rex_cursor;
};

int rex_holder::rex_compare() {
  rex_cursor rex_left = 3;
  bool rex_different = false;
#pragma rose_outline
  rex_different = (rex_left != rex_left);
  return rex_different ? 1 : 0;
}

int main() {
  rex_holder rex_h;
  return rex_h.rex_compare();
}
