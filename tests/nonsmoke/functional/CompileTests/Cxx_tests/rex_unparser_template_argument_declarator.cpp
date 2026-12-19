// An array or function type used as a template argument is a complete
// type-id.  A pointer or reference declarator around the specialization
// applies to the specialization, so it must not parenthesize the argument:
// `const box<U[]> &` is not `const box<U()[]> &`.

template <typename T> struct box {};

template <typename U> int take_array(const box<U[]> &) { return 1; }
template <typename R, typename... A> int take_function(const box<R(A...)> &) {
  return 2;
}
template <typename U> int take_pointer(const box<U (*)[2]> *) { return 3; }
template <typename U> int take_rvalue(box<U[]> &&) { return 4; }
template <typename U> int take_nested(const box<box<U[]>> &) { return 5; }

int main() {
  box<int[]> array;
  box<int(char)> function;
  box<int (*)[2]> pointer;
  box<box<int[]>> nested;
  return take_array(array) + take_function(function) + take_pointer(&pointer) +
                     take_rvalue(box<int[]>()) + take_nested(nested) ==
                 15
             ? 0
             : 1;
}
