// Calls that return a reference, inlined where the result is not a whole
// statement or an assignment's value: an assignment target, a variable's
// initializer, and an address-of operand.  The inliner stores such a result
// as a pointer to the referenced object.
static int rex_values[2] = {1, 2};

int &rex_at(int rex_index) { return rex_values[rex_index]; }

int &rex_self(int &rex_object) { return rex_object; }

int main() {
  rex_at(0) = 5;
  int rex_copy = rex_at(1);
  int *rex_second;
  rex_second = &rex_self(rex_values[1]);
  *rex_second += rex_copy;
  return rex_values[0] == 5 && rex_values[1] == 4 ? 0 : 1;
}
