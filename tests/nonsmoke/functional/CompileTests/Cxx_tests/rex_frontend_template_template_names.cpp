// Each declaration of a template can have its own names for the parameters.
// Template arguments that name a template template parameter use the name that
// belongs to the place where they stand.
template <class T> struct box {
  T x;
};
namespace shapes {
template <class T> struct bag {
  T x, y;
};
} // namespace shapes
template <template <class> class X, class T = int> struct holder {
  X<T> x;
  static const int size = sizeof(X<T>);
};

// Members
template <template <class> class Template> struct use {
  static int shared;
  struct inner;
  holder<Template> get(holder<Template>);
  int size() const;
  template <template <class> class Second>
  int both(holder<Template>, const holder<Second> *);
  template <class T> int cast(holder<Template, T>) const;
};
template <template <class> class Other> int use<Other>::shared = 3;
template <template <class> class A> struct use<A>::inner {
  holder<A> value;
};
template <template <class> class B> holder<B> use<B>::get(holder<B> a) {
  holder<B> result = a;
  result.x.x += shared;
  return result;
}
template <template <class> class C> int use<C>::size() const {
  return holder<C>::size + sizeof(typename use<C>::inner);
}
template <template <class> class D>
template <template <class> class E>
int use<D>::both(holder<D> a, const holder<E> *b) {
  const holder<D> x = a;
  const holder<E> *y = b;
  return x.x.x * 10 + y->x.x;
}
template <template <class> class F>
template <class U>
int use<F>::cast(holder<F, U> a) const {
  return static_cast<int>(a.x.x);
}

// Functions that are declared first
template <template <class> class A> int sum(const holder<A> &, int = 1);
template <template <class> class B> struct user;
template <template <class> class C> struct user {
  explicit user(int k) { value.x.x = k; }
  template <template <class> class D> friend int sum(const holder<D> &, int);

private:
  holder<C> value;
};
template <template <class> class E> int sum(const holder<E> &h, int k) {
  user<E> other(k);
  return h.x.x + other.value.x.x;
}

// Parameters without a name in the first declaration
template <template <class> class> struct unnamed;
template <template <class> class A> struct unnamed {
  holder<A> h;
};

// Packs and partial specializations
template <class... T> struct list {};
template <template <class...> class... X> struct many {
  static const int count = sizeof...(X);
};
template <template <class...> class... A> struct pack {
  int count() const;
  many<A...> all() const;
};
template <template <class...> class... B> int pack<B...>::count() const {
  return many<B...>::count;
}
template <template <class...> class... C> many<C...> pack<C...>::all() const {
  return many<C...>();
}
template <class T> struct match {
  static const int value = 0;
};
template <template <class...> class A> struct match<many<A>> {
  static const int value = 1;
  int f(many<A>) const;
};
template <template <class...> class B> int match<many<B>>::f(many<B>) const {
  return 7;
}

// Two parameters, and arguments that aren't parameters
template <template <class> class A, template <class> class B> struct both {
  holder<A> a;
  holder<B> b;
};
template <template <class> class A> struct swapped {
  template <template <class> class B> using type = both<B, A>;
};
template <template <class> class X = shapes::bag> struct standard {
  X<char> x;
};

int main() {
  holder<box> h = {{4}};
  holder<shapes::bag> two = {{5, 6}};
  holder<box, char> letter = {{'a'}};
  use<box> u;
  use<box>::inner i = {{{5}}};
  if (u.get(h).x.x != 7 || use<shapes::bag>::shared != 3 || i.value.x.x != 5 ||
      u.size() != 2 * sizeof(int) || u.both(h, &two) != 45 ||
      u.cast(letter) != 'a')
    return 1;
  if (sum(h) != 5 || sum(two, 2) != 7)
    return 2;
  unnamed<box> no_name = {{{2}}};
  if (no_name.h.x.x != 2)
    return 3;
  pack<list, match> lists;
  if (lists.count() != 2 || sizeof(lists.all()) != 1 ||
      match<many<list>>::value != 1 || match<int>::value != 0 ||
      match<many<list>>().f(many<list>()) != 7)
    return 4;
  swapped<box>::type<shapes::bag> pair = {{{8, 9}}, {{10}}};
  standard<> characters = {{'b', 'c'}};
  if (pair.a.x.y != 9 || pair.b.x.x != 10 || characters.x.y != 'c')
    return 5;
  return 0;
}
