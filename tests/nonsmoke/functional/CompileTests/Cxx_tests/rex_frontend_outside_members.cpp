// Definitions of members whose class is in a header, which is not always
// written.
#include "rex_frontend_outside_members.h"

static int twice(int value) { return value * 2; }

int app::Settings::plain = 1, app::Settings::second = 2;
const int app::Settings::constant;
constexpr int app::Settings::fixed[3];
const char *const app::Settings::texts[] = {"one", "two"};
app::Settings::Level app::Settings::level = high;
app::Value app::Settings::made(3, 4);
app::Value app::Settings::braced{5, 6};
int (*app::Settings::callback)(int) = twice;
int *const app::Settings::pointer = &hidden;
thread_local int app::Settings::local = 9;
int app::Settings::hidden = compute();
int app::Settings::Part::size = sizeof(app::Settings::Part);

struct app::Widget::Implementation {
  int value = 5;
};
app::Widget::Widget() : implementation(new Implementation) {}
app::Widget::~Widget() { delete implementation; }
int app::Widget::get() const { return implementation->value; }

struct app::Outer::Inner {
  int width;
  static int count;
  struct Deep;
};
int app::Outer::Inner::count = 4;
struct app::Outer::Inner::Deep {
  int level = 6;
};
struct app::Outer::Other : app::Outer::Inner {
  int height;
};
enum app::Outer::Kind : int { small = 3, large };
enum class app::Outer::Mode : short { on = 5 };
union app::Outer::Mix {
  int integer;
  float real;
};
template <typename T> struct app::Outer::Box {
  T content;
};
template <> struct app::Outer::Cube<int> {
  int width;
};
template <typename T> T app::Outer::scaled = T(8);
template <typename T> T app::Outer::twice(T value) { return value + value; }
template <> int app::Outer::twice<int>(int value) { return value * 3; }

app::Outer::operator app::Outer::Number() const { return number; }
app::Outer::operator char const *() const { return "outer"; }

namespace app {

const Settings::Part *Settings::Part::current = nullptr;
int Settings::sum() { return plain + second + hidden + *pointer; }

static Outer::Inner single{2};
Outer::Outer() { number = 9; }
Outer::Inner *Outer::first() { return &single; }
int Outer::from(const Inner &value) { return value.width; }
int Outer::operator+(int value) const { return number + value; }

template <typename T> struct List<T>::Node {
  Node *next;
  T value;
};
template <typename T> int List<T>::length() const {
  int result = 0;
  for (Node *each = head; each != nullptr; each = each->next)
    ++result;
  return result;
}
template <typename T> int List<T>::made = 2;
template <typename T> T List<T>::last = T(3);
template <> int List<char>::made = 11;
template <> int List<char>::Inner::depth = 12;

int Versioned::id = 13;
int Record::count = 14;

} // namespace app

app::Settings::Part Shared::part = {21};

static int checkSettings() {
  using app::Settings;
  int failures = Settings::sum() != 87;
  failures += Settings::texts[1][1] != 'w' || Settings::level != Settings::high;
  failures += Settings::made.number != 7 || Settings::braced.number != 11;
  failures += Settings::callback(4) != 8 || Settings::local != 9;
  failures += *&Settings::constant != 5 || *&Settings::fixed[2] != 3;
  failures += Settings::Part::size != static_cast<int>(sizeof(int)) ||
              Settings::Part::current != nullptr;
  failures += app::Versioned::id != 13 || Shared::part.width != 21;
  return failures;
}

static int checkClasses() {
  using app::Outer;
  Outer outer;
  const char *text = static_cast<const char *>(outer);
  int failures = outer != 9 || outer + 1 != 10 || text[0] != 'o';
  failures += outer.first()->width != 2 || Outer::from(app::single) != 2;
  failures += Outer::Inner::count != 4 || Outer::Inner::Deep().level != 6;
  failures += Outer::large != 4 || static_cast<int>(Outer::Mode::on) != 5;
  Outer::Other other;
  other.height = 1;
  Outer::Mix mix{12};
  Outer::Box<int> box{3};
  Outer::Cube<int> cube{4};
  failures += other.height != 1 || mix.integer != 12;
  failures += box.content != 3 || cube.width != 4;
  failures +=
      Outer::scaled<int> != 8 || Outer::twice(2) != 6 || Outer::twice(2L) != 4;
  failures += app::Widget().get() != 5;
  app::Record record = {15, nullptr};
  app::RecordPointer pointer = &record;
  failures += pointer->number + app::Record::count != 29;
  return failures;
}

static int checkTemplates() {
  app::List<int> list;
  app::List<int>::Node node{nullptr, 5};
  list.head = &node;
  int failures = list.length() != 1 || list.head->value != 5;
  failures += app::List<int>::made != 2 || app::List<int>::last != 3;
  failures += app::List<char>::made != 11 ||
              app::List<char>::Inner::depth != 12 ||
              app::List<long>::Inner::depth != 7;
  return failures;
}

int main() { return checkSettings() + checkClasses() + checkTemplates(); }
