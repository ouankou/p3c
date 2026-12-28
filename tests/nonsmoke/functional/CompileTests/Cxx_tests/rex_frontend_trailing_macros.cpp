// Functions that end with a macro
#define ATTRIBUTE(name) __attribute__((name))
extern int first ATTRIBUTE(unused);
#define NOTHROW noexcept
#define PURE = 0
#define DEFAULT = default
#define DELETE = delete
#define FINAL final
#define CONST const
#define RETURNS(type) ->type

int value() NOTHROW;
template <class T> T twice(T) NOTHROW;
auto trailing() RETURNS(long);

struct base {
  base() DEFAULT;
  base(const base &) DELETE;
  virtual int get() const PURE;
  int plain() CONST;
  template <class T> T convert() const NOTHROW;
  friend int value() NOTHROW;
  virtual ~base() DEFAULT;
};
struct derived : base {
  int get() const FINAL;
  static int counter ATTRIBUTE(unused);
};

int first = 1;
int derived::counter = 2;
int value() noexcept { return 3; }
template <class T> T twice(T t) noexcept { return t + t; }
auto trailing() -> long { return 4; }
int base::plain() const { return 5; }
template <class T> T base::convert() const noexcept { return T(plain()); }
int derived::get() const { return 6; }

int main() {
  derived object;
  const base &view = object;
  if (first != 1 || derived::counter != 2 || value() != 3)
    return 1;
  if (twice(2L) != trailing() || view.plain() != 5)
    return 2;
  return view.get() - 1 - object.convert<int>();
}
