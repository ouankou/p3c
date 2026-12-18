// A class defined in a for-init statement is declared in the for statement's
// scope.  Its member functions refer to the class and its members, and the
// for statement is never spelled as a qualifier of the class name.  A typedef
// in a for-init belongs to the for-init list like a variable.
int for_init_class_definition() {
  int total = 0;
  for (
      struct Counter {
        int value;
        int next() const { return value + 1; }
        bool differs(Counter other) const { return value != other.value; }
        Counter *self() { return this; }
      } counter = {0},
        limit = {3};
      counter.differs(limit); counter.value = counter.self()->next()) {
    total += counter.value;
  }
  for (struct Step {} step; total < 6; ++total) {
    (void)step;
  }
  for (typedef int Count; total < 10; total += Count(1)) {
  }
  return total;
}
