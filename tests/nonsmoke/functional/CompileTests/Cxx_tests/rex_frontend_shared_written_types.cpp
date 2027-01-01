// The variables of one declaration share the type that is written in front of
// them, including the typedefs among its template arguments.
typedef int number;

template <class T> struct box {
  T value;
};

template <class T, int N> struct list {
  typedef T *iterator;
  T values[N];
  iterator begin() { return values; }
  iterator end() { return values + N; }
};

template <class T> struct callback;
template <class R, class... Arguments> struct callback<R(Arguments...)> {
  R (*function)(Arguments...);
  R operator()(Arguments... arguments) { return function(arguments...); }
};

namespace lib {
typedef long big;
const int size = 2;
template <class T> struct pair {
  T first, second;
};
} // namespace lib

box<number> global{1}, other{2};
static const box<lib::big> constant{3}, next{4};

struct outer {
  static box<number> first, second;
  box<number> member, last;
};
box<number> outer::first{5}, outer::second{6};

template <class T> struct shared {
  static box<number> first, second;
};
template <class T> box<number> shared<T>::first{7};
template <class T> box<number> shared<T>::second{8};

template <class T> int inTemplate(T value) {
  box<T> first{value}, second{value};
  box<number> third{1}, fourth{2};
  return first.value + second.value + third.value + fourth.value;
}

static int globals() {
  outer object{{9}, {10}};
  return global.value + other.value + constant.value + next.value +
         outer::first.value + outer::second.value + object.member.value +
         object.last.value + shared<char>::first.value +
         shared<char>::second.value;
}

static int locals() {
  box<number> none, same;
  none = same = {1};
  box<box<number>> nested{{2}}, second{{3}};
  list<number, lib::size> numbers{{4, 5}}, more{{6, 7}};
  lib::pair<lib::big> longs{8, 9}, others{10, 11};
  static box<number> kept{12}, also{13}, *pointer = &also;
  return none.value + same.value + nested.value.value + second.value.value +
         numbers.values[1] + more.values[0] + longs.first + others.second +
         kept.value + pointer->value;
}

static int twice(int n) { return 2 * n; }
static int square(int n) { return n * n; }

static int loops() {
  list<number, 3> numbers{{1, 2, 3}};
  callback<number(number)> first{twice}, second{square};
  int sum = 0;
  for (list<number, 3>::iterator i = numbers.begin(), end = numbers.end();
       i != end; ++i)
    sum += first(*i);
  for (box<number> i{0}, end{3}; i.value < end.value; ++i.value)
    sum += second(i.value);
  return sum;
}

int main() {
  if (globals() != 1 + 2 + 3 + 4 + 5 + 6 + 9 + 10 + 7 + 8)
    return 1;
  if (locals() != 1 + 1 + 2 + 3 + 5 + 6 + 8 + 11 + 12 + 13)
    return 2;
  if (loops() != 12 + 5)
    return 3;
  return inTemplate(5) + inTemplate(6L) != 28;
}
