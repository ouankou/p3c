// Static data members and classes that are instantiated explicitly, before and
// after their use.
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

int main() {
  if (use() != 4 || text<int>::limit != 5 || text<long>::limit != 8)
    return 1;
  text<char> t;
  text<long> l;
  text<short> s;
  if (t.add() != 2 || l.add() != 8 || s.add() != 2)
    return 2;
  return text<short>::limit == 5 && text<double>::counter == 0 ? 0 : 3;
}
