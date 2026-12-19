// A friend declaration without a class-key, such as libstdc++'s
// `friend _Iterator<!_Const, _Ptr>;`, names its friend through the written
// template-id.  The generated code must keep its arguments and their
// qualification.

namespace outer {
template <bool C, typename Q> class peer {
  int value = 7;
  template <bool, typename> friend class view;
};
template <bool C, typename Q> class view;
} // namespace outer

template <typename T> struct box {};

template <bool C, typename Q> class view {
  friend view<!C, Q>;
  friend outer::peer<C, Q>;
  friend ::outer::peer<!C, int>;
  friend box<Q>;
  friend Q;

  int value = C ? 1 : 2;

public:
  int peek(const view<!C, Q> &other) const { return other.value; }
};

struct holder {
  friend box<int>;
  friend view<true, char>;
  friend outer::peer<false, int>;
};

int main() {
  view<true, char> yes;
  view<false, char> no;
  return yes.peek(no) + no.peek(yes) == 3 ? 0 : 1;
}
