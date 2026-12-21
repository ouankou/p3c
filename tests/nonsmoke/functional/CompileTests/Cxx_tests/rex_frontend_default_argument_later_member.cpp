// A default argument is a complete-class context: it may call a static member
// the class declares later.  A call that relies on the default argument uses
// the same expression.
struct RexDefaultArgumentOwner {
  RexDefaultArgumentOwner(int value = rex_later());
  void rex_use(int value = rex_later());
  void rex_call() { rex_use(); }
  static int rex_later();
};

void rex_default_argument_caller() {
  RexDefaultArgumentOwner owner;
  owner.rex_use();
}
