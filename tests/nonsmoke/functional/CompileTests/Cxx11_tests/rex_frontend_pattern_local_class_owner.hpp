#pragma GCC system_header

// Each instantiated member's local class is instantiated from the local
// class of the member's pattern, which is written in the pattern's body.
template <class T> struct rex_vector {
  T *data;
  void append(int count) {
    struct Guard {
      T *first;
      Guard(T *pointer) : first(pointer) {}
      ~Guard() { first = nullptr; }
    };
    Guard guard(data);
    (void)count;
  }
  template <class U> void assign(U value) {
    struct Holder {
      U held;
      Holder(U initial) : held(initial) {}
      ~Holder() { held = U(); }
    };
    Holder holder(value);
  }
};
