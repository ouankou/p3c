// Static data members whose types have typedefs among their template
// arguments.
typedef int number;
typedef long big;

template <class T> struct box {
  T value;
};

struct outer {
  static box<number> first;
  static const box<box<big>> second;
  inline static box<number *> third{nullptr};
  struct inner {
    static box<number> fourth;
  };
};
box<number> outer::first{1};
const box<box<big>> outer::second{{2}};
box<number> outer::inner::fourth{3};

template <class T> struct shared {
  static box<number> first;
  static box<T> second;
};
template <class T> box<number> shared<T>::first{4};
template <class T> box<T> shared<T>::second{5};

namespace lib {
class counter {
  static box<big> count;

public:
  static big next() { return ++count.value; }
};
box<big> counter::count{5};
} // namespace lib

int main() {
  outer::third.value = &outer::first.value;
  return *outer::third.value + outer::second.value.value +
             outer::inner::fourth.value + shared<char>::first.value +
             shared<big>::second.value + lib::counter::next() !=
         21;
}
