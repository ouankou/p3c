// Declarations in a linkage block that belong to another scope than the one
// around the block
namespace shapes {
extern int variable;
void function();
struct type;
enum class kind : int;
template <class T> struct box {
  T value;
  int get();
  static int count;
};
template <class T> int box<T>::get() { return 1; }
template <class T> int box<T>::count = 1;
template <class T> T twice(T value) { return value + value; }
template <class T> T zero = T(0);
} // namespace shapes

int calls = 0;

extern "C++" {
int shapes::variable = 2;
void shapes::function() { calls += variable; }
struct shapes::type {
  int member;
};
enum class shapes::kind : int { one = 1, two };
template <> struct shapes::box<int> {
  int size();
};
int shapes::box<int>::size() { return 3; }
template <> int shapes::box<char>::get() { return 4; }
template <> int shapes::box<char>::count = 5;
template struct shapes::box<long>;
extern template struct shapes::box<short>;
template int shapes::twice<int>(int);
template int shapes::zero<int>;
template <> int shapes::zero<char *> = 6;
template <> char shapes::twice<char>(char value) { return value; }
int own() { return 7; }
}

extern "C++" void shapes::function();
template struct shapes::box<short>;

int main() {
  shapes::type object = {2};
  shapes::function();
  const bool all =
      calls == object.member && shapes::kind::two == shapes::kind(2) &&
      shapes::box<int>().size() == 3 && shapes::box<char>().get() == 4 &&
      shapes::box<char>::count == 5 && shapes::box<long>().get() == 1 &&
      shapes::box<short>::count == 1 && shapes::twice(4) == 8 &&
      shapes::twice('a') == 'a' && shapes::zero<int> == 0 &&
      shapes::zero<char *> == 6 && own() == 7;
  return all ? 0 : 1;
}
