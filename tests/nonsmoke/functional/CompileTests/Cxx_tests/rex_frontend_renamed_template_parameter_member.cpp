// An out-of-class member definition can name its template parameters
// differently from the class template that declares the member.  A type
// that depends on a template parameter is the same type under either name.
template <class T> struct rex_renamed {
  int pick(typename T::first value);
  int pick(typename T::second value);
};

template <class S> int rex_renamed<S>::pick(typename S::first value) {
  return 1;
}

template <class S> int rex_renamed<S>::pick(typename S::second value) {
  return 2;
}

template <class T> struct rex_renamed<T *> {
  int pick(typename T::first value);
  int pick(typename T::second value);
};

template <class P> int rex_renamed<P *>::pick(typename P::first value) {
  return 11;
}

template <class Q> int rex_renamed<Q *>::pick(typename Q::second value) {
  return 12;
}

struct rex_renamed_types {
  typedef int first;
  typedef float second;
};

int rex_use_renamed() {
  rex_renamed<rex_renamed_types> plain;
  rex_renamed<rex_renamed_types *> pointer;
  return plain.pick(0) + plain.pick(0.0f) + pointer.pick(0) +
         pointer.pick(0.0f);
}
