// The implicit copy constructor of an instantiated class copies its anonymous
// union member, which, with the union, is a semantic member of the
// instantiation, as in GCC 16's std::__detail::_ExecutorFrame.
template <class T> struct Frame {
  Frame(T position) : position(position) {}
  union {
    T position;
    long value;
  };
};

template <class T> struct Outer {
  struct Inner {
    Inner(long value) : value(value) {}
    union {
      T position;
      long value;
    };
  };
};

int main() {
  Frame<const char *> frame("x");
  Frame<const char *> frame_copy(frame);
  Outer<const char *>::Inner inner(2);
  Outer<const char *>::Inner inner_copy(inner);
  return frame_copy.position != nullptr && inner_copy.value == 2 ? 0 : 1;
}
