// Classes whose members the source file defines.
#ifndef REX_FRONTEND_OUTSIDE_MEMBERS_H
#define REX_FRONTEND_OUTSIDE_MEMBERS_H

namespace app {

struct Value {
  int number;
  Value(int first, int second) : number(first + second) {}
};

class Settings {
public:
  enum Level { low, high };
  struct Part {
    static int size;
    static const Part *current;
    int width;
  };
  static int plain, second;
  static const int constant = 5;
  static constexpr int fixed[3] = {1, 2, 3};
  static const char *const texts[];
  static Level level;
  static Value made;
  static Value braced;
  static int (*callback)(int);
  static int *const pointer;
  static thread_local int local;
  static int sum();

private:
  static int hidden;
  static int compute() { return 40 + 2; }
};

class Widget {
public:
  Widget();
  ~Widget();
  int get() const;

private:
  struct Implementation;
  Implementation *implementation;
};

struct Outer {
  typedef int Number;
  struct Inner;
  struct Other;
  enum Kind : int;
  enum class Mode : short;
  union Mix;
  template <typename T> struct Box;
  template <typename T> struct Cube;
  template <typename T> static T scaled;
  template <typename T> static T twice(T value);
  Outer();
  Inner *first();
  static int from(const Inner &value);
  operator Number() const;
  explicit operator const char *() const;
  Number operator+(Number value) const;
  Number number = 1;
};

template <typename T> struct List {
  struct Node;
  Node *head = nullptr;
  int length() const;
  static int made;
  static T last;
  struct Inner {
    static int depth;
  };
};
template <typename T> int List<T>::Inner::depth = 7;

// A typedef introduces the class.
typedef struct Record *RecordPointer;
struct Record {
  int number;
  Record *next;
  static int count;
};

inline namespace v1 {
struct Versioned {
  static int id;
};
} // namespace v1

} // namespace app

struct Shared {
  static app::Settings::Part part;
};

#endif
