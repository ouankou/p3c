// `T{}` names its class through an alias of a template-id.  The braced
// operand keeps the written alias type, whose source template-id is a
// distinct type node from the cast's canonical semantic class type.
template <typename T, T v> struct integral_constant {};
template <bool B> using bool_constant = integral_constant<bool, B>;
using true_type = bool_constant<true>;
template <class U> struct S {};
using S_int = S<int>;

void take(true_type) {}
void take(S_int) {}

int main() {
  take(true_type{});
  take(S_int{});
  return 0;
}
