#pragma GCC system_header

template <class T, class A> struct rex_buffer {
  T *data;
  void append(int count);
};

// The out-of-line definition repeats the class's template header; the local
// class belongs to the member function, which has no template header of its
// own.
template <class T, class A> void rex_buffer<T, A>::append(int count) {
  struct Guard {
    T *first;
    Guard(T *pointer) : first(pointer) {}
    ~Guard() { first = nullptr; }
  };
  Guard guard(data);
  (void)count;
}
