// `virtual`, `= 0`, `final`, `override` and `static` belong to the member
// function, but only the declaration in its own class definition writes
// them, and `virtual` only where the source does.  Out-of-line definitions
// and friend declarations in another class write none of them.

struct Base {
  virtual int f(int) const = 0;
  virtual int g(int);
  static int count(int);
  virtual ~Base();
};

int Base::f(int a) const { return a; }
int Base::g(int a) { return a + 1; }
int Base::count(int a) { return a * 2; }
Base::~Base() {}

struct Derived final : Base {
  int f(int a) const override;
  int g(int a) final;
};

int Derived::f(int a) const { return Base::f(a) + 10; }
int Derived::g(int a) { return a + 20; }

class Gate {
  friend int Base::g(int);
  friend int Base::count(int);
  friend int Derived::f(int) const;
  static int seed;

public:
  static int current() { return seed; }
};

int Gate::seed = 3;

// Later declarations of a function a friend declaration introduced, and an
// explicit instantiation naming one, are not friend declarations.
namespace N {
struct Holder {
  friend int peek(const Holder &);
  int v;
};
int peek(const Holder &holder) { return holder.v; }
} // namespace N

template <class T> struct Wrap;
template <class T> int unwrap(Wrap<T>);
template <class T> struct Wrap {
  friend int unwrap<>(Wrap<T>);
  T v;
};
template <class T> int unwrap(Wrap<T> wrap) { return wrap.v; }
template int unwrap(Wrap<int>);

// An explicit specialization declared outside the class writes no `static`.
template <class T> struct Owner {
  static int value();
};
template <> int Owner<int>::value();
template <> int Owner<int>::value() { return 5; }

extern int shared;
int shared = 4;

int main() {
  Derived derived;
  Base &base = derived;
  return base.f(1) + base.g(2) + Base::count(3) + Gate::current() + shared +
         N::peek(N::Holder{2}) + unwrap(Wrap<int>{3}) + Owner<int>::value() -
         56;
}
