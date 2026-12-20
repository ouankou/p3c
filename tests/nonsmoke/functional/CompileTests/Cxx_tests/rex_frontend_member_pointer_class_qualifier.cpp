// The class of a pointer to member keeps the qualifier the source writes.
// Inside Holder, `C`, `N` and `X` name Holder's own members, so `::C::*`,
// `::N::C::*` and `::X<int>::*` must keep their leading `::`, and a
// qualified class such as `C::D` must be qualified only once.  A dependent
// class such as `Box<T>::In` is a nested-name-specifier and takes no
// `typename`.

namespace N {
struct C {
  struct D {
    int x;
  };
  int y;
};
} // namespace N

struct C {
  struct D {
    int w;
  };
  int v;
};

template <class T> struct X {
  struct Y {
    int q;
  };
  int r;
};

struct Value {
  int v;
};

namespace M {
struct E {
  struct Value w;
};
} // namespace M

// The class operand does not take the pointee's `struct`.
typedef struct Value M::E::*ElaboratedMember;

template <class T> struct Box {
  struct In {
    int v;
  };
  typedef int ::Box<T>::In::*GlobalIn;
  typedef int Box<T>::In::*OwnIn;
  typedef int ::Box<T>::*GlobalBox;
  int value;
};

struct Holder {
  struct C {
    struct D {
      int z;
    };
  };
  struct N {
    int u;
  };
  template <class T> struct X {
    int s;
  };

  int ::C::D::*global_nested();
  int ::C::*global_class();
  int ::N::C::D::*global_namespace();
  int C::D::*own_nested();
  int X<int>::*own_template();
  int ::X<int>::*global_template();
  int ::X<int>::Y::*global_template_nested();
  int ::N::C::*field;
};

int ::C::D::*Holder::global_nested() { return &::C::D::w; }
int ::C::*Holder::global_class() { return &::C::v; }
int ::N::C::D::*Holder::global_namespace() { return &::N::C::D::x; }
int Holder::C::D::*Holder::own_nested() { return &Holder::C::D::z; }
int Holder::X<int>::*Holder::own_template() { return &Holder::X<int>::s; }
int ::X<int>::*Holder::global_template() { return &::X<int>::r; }
int X<int>::Y::*Holder::global_template_nested() { return &::X<int>::Y::q; }

int C::D::*outer_nested() { return &C::D::w; }

int main() {
  Holder holder;
  holder.field = &N::C::y;

  ::C::D global_d = {1};
  ::C global_c = {2};
  N::C::D namespace_d = {3};
  N::C namespace_c = {4};
  Holder::C::D own_d = {5};
  Holder::X<int> own_x = {6};
  ::X<int> global_x = {7};
  ::X<int>::Y global_y = {8};

  Box<int> box = {9};
  Box<int>::In box_in = {10};
  Box<int>::GlobalIn global_in = &Box<int>::In::v;
  Box<int>::OwnIn own_in = global_in;
  Box<int>::GlobalBox global_box = &Box<int>::value;

  M::E elaborated = {{11}};
  ElaboratedMember elaborated_member = &M::E::w;

  int total =
      (elaborated.*elaborated_member).v + box_in.*own_in + box.*global_box +
      global_d.*holder.global_nested() + global_c.*holder.global_class() +
      namespace_d.*holder.global_namespace() + own_d.*holder.own_nested() +
      own_x.*holder.own_template() + global_x.*holder.global_template() +
      global_y.*holder.global_template_nested() + namespace_c.*holder.field +
      global_d.*outer_nested();
  return total - 67;
}
