// A constraint is translated for every declaration of a function, so the
// declarations are matched by what the constraints mean.  Overloads that differ
// in their constraints only are different functions.
template <typename T> concept small = sizeof(T) <= 8;
template <typename T, typename U> concept same = __is_same(T, U);
template <typename T> struct wrap {
  typedef T type;
};

struct first {
  int one;
  typedef int first_type;
};
struct second {
  char two;
  typedef char second_type;
};
struct number {
  char operator+(int) const { return 0; }
  int operator+(long) const { return 0; }
};
union third {
  int one;
  char two;
};

template <typename T> struct access {
  T *pointer;
  T *operator->() const requires(!__is_enum(T)) { return pointer; }

  int trait() requires(__is_class(T)) { return 1; }
  int trait() requires(__is_union(T)) { return 2; }

  int pair() requires(__is_same(T, first)) { return 1; }
  int pair() requires(__is_same(T, second)) { return 2; }

  int parameter() requires requires(T value) { value.first::one; } { return 1; }
  int parameter() requires requires(T value) { value.second::two; } {
    return 2;
  }

  int type() requires requires { typename T::first_type; } { return 1; }
  int type() requires requires { typename T::second_type; } { return 2; }

  int result() requires requires(T value, const T *address) {
    { value.first::one } -> small;
    address->one;
    typename wrap<T>::type;
    requires small<T>;
  } { return 1; }
  int result() requires requires(T value, const T *address) {
    { value.second::two } noexcept -> small;
    address->two;
    typename wrap<T>;
    requires small<T>;
  } { return 2; }

  int operand() requires(small<decltype(T().one)>) { return 1; }
  int operand() requires(small<decltype(T().two)>) { return 2; }
  int parentheses() requires same<decltype(pointer->one), int> { return 1; }
  int parentheses() requires same<decltype((pointer->two)), char &> {
    return 2;
  }

  int later() requires(__is_class(T) && sizeof(T) == sizeof(int));
  int later() requires(__is_class(T) && sizeof(T) == sizeof(char));
};
template <typename T>
int access<T>::later() requires(__is_class(T) && sizeof(T) == sizeof(int)) {
  return 1;
}
template <typename T>
int access<T>::later() requires(__is_class(T) && sizeof(T) == sizeof(char)) {
  return 2;
}

template <typename T> requires(__is_class(T)) int function(T);
template <typename T> requires(__is_union(T)) int function(T);
template <typename U> requires(__is_class(U)) int function(U) { return 1; }
template <typename U> requires(__is_union(U)) int function(U) { return 2; }

template <typename T> int trailing(T) requires requires(T value) { value.one; };
template <typename T> int trailing(T) requires requires(T value) { value.two; };
template <typename U>
int trailing(U) requires requires(U value) { value.one; } {
  return 1;
}
template <typename U>
int trailing(U) requires requires(U value) { value.two; } {
  return 2;
}

// The type of a literal matters in a decltype.
template <typename T> requires same<decltype(T() + 1), int> int literal(T);
template <typename T> requires same<decltype(T() + 1L), int> int literal(T);
template <typename U> requires same<decltype(U() + 1), int> int literal(U) {
  return 1;
}
template <typename U> requires same<decltype(U() + 1L), int> int literal(U) {
  return 2;
}

// Every lambda has a type of its own.
using lambda = decltype([] {});
using other_lambda = decltype([] {});
template <typename T> requires(__is_same(T, lambda)) int closure(T);
template <typename T> requires(__is_same(T, other_lambda)) int closure(T);
template <typename U> requires(__is_same(U, lambda)) int closure(U) {
  return 1;
}
template <typename U> requires(__is_same(U, other_lambda)) int closure(U) {
  return 2;
}

template <typename T> int sum(access<T> object) {
  return object.pair() + 10 * object.parameter() + 100 * object.type() +
         1000 * object.result() + 10000 * object.operand() +
         100000 * object.parentheses() + 1000000 * object.later();
}

int main() {
  first one{1};
  second two{2};
  third three{3};
  access<first> a{&one};
  access<second> b{&two};
  access<third> c{&three};
  if (a->one != 1 || b->two != 2 || c->one != 3)
    return 1;
  if (a.trait() != 1 || b.trait() != 1 || c.trait() != 2)
    return 2;
  if (sum(a) != 1111111 || sum(b) != 2222222)
    return 3;
  if (function(one) != 1 || function(three) != 2)
    return 4;
  if (literal('a') != 1 || literal(number()) != 2)
    return 5;
  if (closure(lambda()) != 1 || closure(other_lambda()) != 2)
    return 6;
  return trailing(one) == 1 && trailing(two) == 2 ? 0 : 7;
}
