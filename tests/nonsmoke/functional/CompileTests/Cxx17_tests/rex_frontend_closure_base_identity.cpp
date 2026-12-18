// A closure type passed through a function template becomes the base of a
// class template specialization.  The specialization is instantiated outside
// the function that owns the lambda, but it must use the closure's single
// Sage identity.
template <typename T> struct Wrap : T {};

template <typename T> constexpr auto make_wrap(T &&t) {
  return Wrap<T>{static_cast<T &&>(t)};
}

int main() {
  auto wrapped = make_wrap([](float f) { return f > 0.0f; });
  return wrapped(1.0f) ? 0 : 1;
}
