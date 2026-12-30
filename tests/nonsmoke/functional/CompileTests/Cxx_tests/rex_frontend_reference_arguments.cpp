// Variables and functions as arguments of reference parameters

static constexpr int constant = 7;
static int number = 2;
static int numbers[2] = {5, 6};
int one() { return 1; }

namespace names {
static int number = 3;
}
struct Owner {
  static int number;
};
int Owner::number = 4;

template <class A, class B> constexpr bool same = false;
template <class A> constexpr bool same<A, A> = true;

template <const int &V> struct Class {
  static int get() { return V; }
  int member = V;
};
template <const int &V> int function() { return V; }
template <const int &V> int variable = V;
template <const int &V> using Alias = decltype(V);
template <const int &...V> int sum() { return (V + ... + 0); }

// The parentheses decide on the type.
template <decltype(auto) V>
constexpr bool is_reference = same<decltype(V), const int &>;
static_assert(is_reference<(constant)>);
static_assert(!is_reference<constant>);

template <int &V> int modifiable() { return V; }
template <auto &V> int deduced() { return V; }
template <int (&V)[2]> int array() { return V[1]; }
template <int (&V)()> int call() { return V(); }
template <const int &V> int nested() { return function<(V)>() + variable<V>; }

int parenthesized() {
  Alias<(constant)> alias = constant;
  return modifiable<(number)>() + modifiable<(names::number)>() +
         modifiable<(::number)>() + modifiable<(Owner::number)>() +
         deduced<(constant)>() + array<(numbers)>() + call<(one)>() +
         Class<(constant)>::get() + variable<(constant)> +
         sum<(constant), number, (number)>() + nested<(constant)>() + alias;
}

int main() { return parenthesized() == 71 ? 0 : 1; }
