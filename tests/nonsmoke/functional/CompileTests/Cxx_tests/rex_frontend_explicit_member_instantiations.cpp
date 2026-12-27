// Members and classes that are instantiated explicitly, before and after their
// use.
template <typename C> struct text {
  static const unsigned long npos = static_cast<unsigned long>(-1);
  static const unsigned long limit;
  static int counter;
  C item;
  int add() { return ++counter; }
  unsigned long find(C) const { return npos; }
  int size(unsigned long n = npos) const { return n == npos ? 3 : 4; }
};
template <typename C> const unsigned long text<C>::npos;
template <typename C> const unsigned long text<C>::limit = 5;
template <typename C> int text<C>::counter = 1;

extern template struct text<char>;
inline int use() {
  text<char> t;
  return t.size() + (text<char>::npos == t.find('c'));
}
template <> const unsigned long text<long>::limit = 8;
template <> int text<long>::counter = 7;
template <> int text<double>::counter;
template <> int text<double>::counter = 0;
template struct text<char>;
template struct text<short>;

// Constructors, destructors and other functions
template <typename T> struct holder {
  T value;
  holder(T t);
  template <typename U> holder(U *u, T t);
  ~holder();
  T get() const;
};
template <typename T> holder<T>::holder(T t) : value(t) {}
template <typename T>
template <typename U>
holder<T>::holder(U *u, T t) : value(t + T(*u)) {}
template <typename T> holder<T>::~holder() { value = 0; }
template <typename T> T holder<T>::get() const { return value; }
extern template holder<int>::holder(int);
extern template holder<int>::~holder();
extern template int holder<int>::get() const;
inline holder<int> make(int i) { return holder<int>(i); }
inline int read(const holder<int> &h) { return h.get(); }
template holder<int>::holder(int);
template holder<int>::~holder();
template int holder<int>::get() const;
template holder<int>::holder(char *, int);

int functions() {
  holder<int> local(1);
  holder<int> *pointer = new holder<int>(2);
  char c = 1;
  int result = local.get() + pointer->get() + read(holder<int>(3)) +
               make(4).get() + holder<int>(&c, 4).get();
  delete pointer;
  return result - 15;
}

int main() {
  if (use() != 4 || text<int>::limit != 5 || text<long>::limit != 8)
    return 1;
  if (functions() != 0)
    return 4;
  text<char> t;
  text<long> l;
  text<short> s;
  if (t.add() != 2 || l.add() != 8 || s.add() != 2)
    return 2;
  return text<short>::limit == 5 && text<double>::counter == 0 ? 0 : 3;
}
