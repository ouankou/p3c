// A call to a function that returns a reference to an array is a glvalue of
// array type; a structured binding declaration binds its elements.
int (&array_lvalue())[2];
int (&&array_xvalue())[2];

auto [copied_first, copied_second] = array_lvalue();
auto &[bound_first, bound_second] = array_lvalue();
auto [moved_first, moved_second] = array_xvalue();

int structured_binding_array_reference() {
  auto [first, second] = array_lvalue();
  return first + second + copied_first + bound_second + moved_first;
}
