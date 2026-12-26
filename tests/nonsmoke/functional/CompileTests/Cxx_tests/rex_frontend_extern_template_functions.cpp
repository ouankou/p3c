// Function templates that are used after an explicit instantiation declaration.

template <typename T> struct facet {
  T value;
};
template <typename T> constexpr const T &use_facet(const facet<T> &f) {
  return f.value;
}
extern template const int &use_facet<int>(const facet<int> &);
extern template const long &use_facet<long>(const facet<long> &);
extern template const char &use_facet<char>(const facet<char> &);

template <typename T> struct reader {
  template <typename U> static constexpr U convert(const facet<T> &f) {
    return static_cast<U>(use_facet<T>(f));
  }
};
extern template char reader<int>::convert<char>(const facet<int> &);
extern template struct reader<char>;

template <typename T> static constexpr T internal(T t) { return t; }
template int internal<int>(int);
template <typename T> extern constexpr T external(T t) { return t; }
template int external<int>(int);
template <typename T> inline constexpr T in_line(T t) { return t; }
template int in_line<int>(int);

constexpr facet<int> number{3};
constexpr facet<long> large{4};
constexpr facet<char> letter{'a'};
static_assert(use_facet(number) == 3, "");
static_assert(use_facet<long>(large) == 4, "");

int main() {
  constexpr int first = use_facet(number);
  constexpr int second = reader<long>::convert<int>(large);
  constexpr char third = reader<int>::convert<char>(number);
  constexpr int fourth = reader<char>::convert<int>(letter);
  constexpr int fifth = internal(5) + external(6) + in_line(7);
  if (fifth != 18)
    return 1;
  return first == 3 && second == 4 && third == 3 && fourth == 'a' ? 0 : 2;
}
