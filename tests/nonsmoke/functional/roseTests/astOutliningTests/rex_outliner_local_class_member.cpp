// Outlining from a member function of a local class.  The class is visible
// at the outlined call, so it is passed to the outlined function as a
// template argument.  An instantiation of rex_bump_with copies the local
// class; that copy is not the transformation target.
int rex_bump(int rex_value) {
  struct rex_guard {
    int *rex_target;
    ~rex_guard() {
#pragma rose_outline
      { *rex_target = *rex_target + 1; }
    }
  };
  { rex_guard rex_g = {&rex_value}; }
  return rex_value;
}

template <class T> T rex_bump_with(T rex_value, T rex_step) {
  struct rex_guard {
    T *rex_target;
    T rex_step;
    ~rex_guard() {
#pragma rose_outline
      { *rex_target = *rex_target + rex_step; }
    }
  };
  { rex_guard rex_g = {&rex_value, rex_step}; }
  return rex_value;
}

// The outlined function can't be a friend of this class, because it's a
// template. It doesn't need the private member.
int rex_bump_once(int rex_value) {
  class rex_guard {
    bool rex_done;

  public:
    int *rex_target;
    explicit rex_guard(int *rex_target)
        : rex_done(false), rex_target(rex_target) {}
    void rex_finish() {
      if (rex_done)
        return;
      rex_done = true;
#pragma rose_outline
      { *rex_target = *rex_target + 1; }
    }
  };
  rex_guard rex_g(&rex_value);
  rex_g.rex_finish();
  rex_g.rex_finish();
  return rex_value;
}

int main() {
  return rex_bump(20) + rex_bump_with(19, 2) == 42 && rex_bump_once(4) == 5 ? 0
                                                                            : 1;
}
