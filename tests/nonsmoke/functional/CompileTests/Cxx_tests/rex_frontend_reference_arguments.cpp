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

template <const int *P> struct Pointer {
  static int get() { return *P; }
};

// Every instance of a function has its own variables.
template <class T> int in_function(T) {
  static const int local = sizeof(T), other = 3;
  return variable<local> + function<local>() + Class<local>::get() +
         Class<local>().member + Pointer<&local>::get() + sum<local, other>();
}

template <class T> struct Members {
  int value = 0;
  Members() {
    static const int local = 2;
    value += variable<local> + Class<local>::get();
  }
  template <class U> int get() {
    static const int local = sizeof(T) + sizeof(U);
    return variable<local> + Class<local>::get();
  }
};

template <class T> int in_closure(T) {
  static const int local = sizeof(T);
  auto generic = [](auto x) {
    static const int local = sizeof(x) + 1;
    return variable<local> + Class<local>::get();
  };
  return generic(1.0) + [] { return variable<local> + Class<local>::get(); }();
}

template <class T> int in_local_class(T) {
  static const int local = sizeof(T);
  struct Local : Class<local> {
    int get() {
      static const int local = sizeof(T) + 1;
      return variable<local> + Class<local>::get();
    }
  };
  return Local().get() + Local().member;
}

// The argument of one instance is a variable of another one.
template <const int &V> int next() {
  static const int local = V + 1;
  return variable<local> + Class<local>::get() + variable<V>;
}
template <class T> int first(T) {
  static const int local = sizeof(T);
  return next<local>();
}

// So is the argument of its argument.
template <class T> struct Size {
  static int get() { return sizeof(T); }
};
template <class T> int in_type(T) {
  static const int local = sizeof(T);
  return Size<Class<local>>::get();
}

int locals() {
  return in_function('a') + in_function(1) + Members<char>().get<int>() +
         in_closure('a') + in_local_class('a') + first('a') + first(1) +
         in_type('a');
}

int main() { return parenthesized() == 71 && locals() == 94 ? 0 : 1; }
