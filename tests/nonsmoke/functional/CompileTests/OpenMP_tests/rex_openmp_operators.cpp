// Operators that classes and enumerations define

namespace geometry {
struct Point {
  int x;
  int y;
  Point operator+(const Point &other) const;
  Point &operator+=(const Point &other);
  long operator*(const Point &other) const;
  Point operator*(int factor) const;
  double operator*(double factor) const;
  Point operator-() const;
  bool operator!() const;
  Point &operator++();
  Point operator++(int);
  const int *operator==(const Point &other) const;
};
long operator*(int factor, const Point &point);
char operator<(const Point &left, const Point &right);
Point operator<<(const Point &point, int distance);
int operator<<(const Point &point, const char *text);

enum class Side : unsigned char { left = 1, right = 2 };
Side operator|(Side first, Side second);
Side &operator|=(Side &first, Side second);
int operator~(Side side);

enum Axis { horizontal, vertical };
Axis operator+(Axis axis, Axis other);
} // namespace geometry

struct Row {
  int &operator[](int column);
  const int &operator[](int column) const;
  short operator[](const char *name) const;
};

struct Element {
  int value;
  const long number;
};

struct Position {
  Element &operator*() const;
  Element *operator->() const;
  friend bool operator!=(const Position &left, const Position &right) {
    return &*left != &*right;
  }
};

struct Handle {
  Position operator->();
  const Element *operator->() const;
};

struct Length {
  Length(int millimeters);
  int operator=(int millimeters);
  Length &operator=(const Length &other) = default;
  bool operator>(const Length &other) const;
};
long operator-(const Length &left, const Length &right);

struct Distance : Length {
  using Length::Length;
};

struct Series {
  int operator()(int index) const;
  double operator()(double position) const;
  long operator()(int index, int count);
  float operator()(int index, int count) const;
  char *operator()(const char *name, int first = 0) const;
  Series *operator&();
  int operator&&(bool flag) const;
};

template <typename T> struct Box {
  T content;
  T &operator*();
  const T &operator*() const;
  T operator+(const T &other) const;
};

namespace places {
struct Place {
  int *operator&();
  const long *operator&() const;
};
extern Place place;
extern const Place fixed_place;

struct Home {
  static Place shared;
  static int count;
  Place own;
  int rooms;
};

enum class Side { left };
short *operator&(Side side);
extern Side side;
} // namespace places
extern places::Place outside;

void members(geometry::Point p, const geometry::Point &q, int number,
             float fraction, double factor, char letter) {
  (void)((p + q).x);
#pragma omp parallel if((p + q).x)
  ;
  (void)((p + q).x);
#pragma acc parallel if((p + q).x)
  ;
  (void)((p += q).x);
#pragma omp parallel if((p += q).x)
  ;
  (void)((p += q).x);
#pragma acc parallel if((p += q).x)
  ;
  (void)(&(p += q));
#pragma omp parallel if(&(p += q))
  ;
  (void)(&(p += q));
#pragma acc parallel if(&(p += q))
  ;
  (void)(p * q);
#pragma omp parallel if(p * q)
  ;
  (void)(p * q);
#pragma acc parallel if(p * q)
  ;
  (void)((p * number).y);
#pragma omp parallel if((p * number).y)
  ;
  (void)((p * number).y);
#pragma acc parallel if((p * number).y)
  ;
  (void)(p * factor);
#pragma omp parallel if(p * factor)
  ;
  (void)(p * factor);
#pragma acc parallel if(p * factor)
  ;
  (void)(p * fraction);
#pragma omp parallel if(p * fraction)
  ;
  (void)(p * fraction);
#pragma acc parallel if(p * fraction)
  ;
  (void)((p * letter).y);
#pragma omp parallel if((p * letter).y)
  ;
  (void)((p * letter).y);
#pragma acc parallel if((p * letter).y)
  ;
  (void)((-q).x);
#pragma omp parallel if((-q).x)
  ;
  (void)((-q).x);
#pragma acc parallel if((-q).x)
  ;
  (void)(!q);
#pragma omp parallel if(!q)
  ;
  (void)(!q);
#pragma acc parallel if(!q)
  ;
  (void)((++p).x);
#pragma omp parallel if((++p).x)
  ;
  (void)((++p).x);
#pragma acc parallel if((++p).x)
  ;
  (void)((p++).x);
#pragma omp parallel if((p++).x)
  ;
  (void)((p++).x);
#pragma acc parallel if((p++).x)
  ;
  (void)(p == q);
#pragma omp parallel if(p == q)
  ;
  (void)(p == q);
#pragma acc parallel if(p == q)
  ;
  (void)(*(p == q));
#pragma omp parallel if(*(p == q))
  ;
  (void)(*(p == q));
#pragma acc parallel if(*(p == q))
  ;
}

void functions(geometry::Point p, const geometry::Point &q, short number,
               const char *text) {
  (void)(2 * p);
#pragma omp parallel if(2 * p)
  ;
  (void)(2 * p);
#pragma acc parallel if(2 * p)
  ;
  (void)(number * q);
#pragma omp parallel if(number * q)
  ;
  (void)(number * q);
#pragma acc parallel if(number * q)
  ;
  (void)(p < q);
#pragma omp parallel if(p < q)
  ;
  (void)(p < q);
#pragma acc parallel if(p < q)
  ;
  (void)((p << 1).x);
#pragma omp parallel if((p << 1).x)
  ;
  (void)((p << 1).x);
#pragma acc parallel if((p << 1).x)
  ;
  (void)(p << text);
#pragma omp parallel if(p << text)
  ;
  (void)(p << text);
#pragma acc parallel if(p << text)
  ;
}

void enumerations(geometry::Side side, geometry::Axis axis) {
  using geometry::Side;
  (void)(side | Side::left);
#pragma omp parallel if(side | Side::left)
  ;
  (void)(side | Side::left);
#pragma acc parallel if(side | Side::left)
  ;
  (void)(side |= Side::right);
#pragma omp parallel if(side |= Side::right)
  ;
  (void)(side |= Side::right);
#pragma acc parallel if(side |= Side::right)
  ;
  (void)(~side);
#pragma omp parallel if(~side)
  ;
  (void)(~side);
#pragma acc parallel if(~side)
  ;
  (void)(side == Side::left);
#pragma omp parallel if(side == Side::left)
  ;
  (void)(side == Side::left);
#pragma acc parallel if(side == Side::left)
  ;
  (void)(axis + geometry::vertical);
#pragma omp parallel if(axis + geometry::vertical)
  ;
  (void)(axis + geometry::vertical);
#pragma acc parallel if(axis + geometry::vertical)
  ;
  (void)(axis + 1);
#pragma omp parallel if(axis + 1)
  ;
  (void)(axis + 1);
#pragma acc parallel if(axis + 1)
  ;
  (void)(axis * 2);
#pragma omp parallel if(axis * 2)
  ;
  (void)(axis * 2);
#pragma acc parallel if(axis * 2)
  ;
}

void subscripts(Row row, const Row &fixed, Row *rows, int column,
                const char *name) {
  (void)(row[0]);
#pragma omp parallel if(row[0])
  ;
  (void)(row[0]);
#pragma acc parallel if(row[0])
  ;
  (void)(fixed[column]);
#pragma omp parallel if(fixed[column])
  ;
  (void)(fixed[column]);
#pragma acc parallel if(fixed[column])
  ;
  (void)(&fixed[1]);
#pragma omp parallel if(&fixed[1])
  ;
  (void)(&fixed[1]);
#pragma acc parallel if(&fixed[1])
  ;
  (void)(row[name]);
#pragma omp parallel if(row[name])
  ;
  (void)(row[name]);
#pragma acc parallel if(row[name])
  ;
  (void)(rows[1][2]);
#pragma omp parallel if(rows[1][2])
  ;
  (void)(rows[1][2]);
#pragma acc parallel if(rows[1][2])
  ;
  (void)((*rows)[column]);
#pragma omp parallel if((*rows)[column])
  ;
  (void)((*rows)[column]);
#pragma acc parallel if((*rows)[column])
  ;
}

void pointers(Position position, const Position &end, Handle handle,
              const Handle &fixed) {
  (void)(*position);
#pragma omp parallel if(*position)
  ;
  (void)(*position);
#pragma acc parallel if(*position)
  ;
  (void)((*position).number);
#pragma omp parallel if((*position).number)
  ;
  (void)((*position).number);
#pragma acc parallel if((*position).number)
  ;
  (void)(position->value);
#pragma omp parallel if(position->value)
  ;
  (void)(position->value);
#pragma acc parallel if(position->value)
  ;
  (void)(position->number);
#pragma omp parallel if(position->number)
  ;
  (void)(position->number);
#pragma acc parallel if(position->number)
  ;
  (void)(position != end);
#pragma omp parallel if(position != end)
  ;
  (void)(position != end);
#pragma acc parallel if(position != end)
  ;
  (void)(handle->value);
#pragma omp parallel if(handle->value)
  ;
  (void)(handle->value);
#pragma acc parallel if(handle->value)
  ;
  (void)(fixed->value);
#pragma omp parallel if(fixed->value)
  ;
  (void)(fixed->value);
#pragma acc parallel if(fixed->value)
  ;
  (void)(&fixed->value);
#pragma omp parallel if(&fixed->value)
  ;
  (void)(&fixed->value);
#pragma acc parallel if(&fixed->value)
  ;
}

void assignments(Length length, const Length &other, Distance distance,
                 Position position, Position first) {
  (void)(length = 1);
#pragma omp parallel if(length = 1)
  ;
  (void)(length = 1);
#pragma acc parallel if(length = 1)
  ;
  (void)((length = 1) > 0);
#pragma omp parallel if((length = 1) > 0)
  ;
  (void)((length = 1) > 0);
#pragma acc parallel if((length = 1) > 0)
  ;
  (void)(length = other);
#pragma omp parallel if(length = other)
  ;
  (void)(length = other);
#pragma acc parallel if(length = other)
  ;
  (void)(length > other);
#pragma omp parallel if(length > other)
  ;
  (void)(length > other);
#pragma acc parallel if(length > other)
  ;
  (void)(length > 2);
#pragma omp parallel if(length > 2)
  ;
  (void)(length > 2);
#pragma acc parallel if(length > 2)
  ;
  (void)(length - other);
#pragma omp parallel if(length - other)
  ;
  (void)(length - other);
#pragma acc parallel if(length - other)
  ;
  (void)(distance - other);
#pragma omp parallel if(distance - other)
  ;
  (void)(distance - other);
#pragma acc parallel if(distance - other)
  ;
  (void)(distance > other);
#pragma omp parallel if(distance > other)
  ;
  (void)(distance > other);
#pragma acc parallel if(distance > other)
  ;
  (void)(distance = distance);
#pragma omp parallel if(distance = distance)
  ;
  (void)(distance = distance);
#pragma acc parallel if(distance = distance)
  ;
  (void)(position = first);
#pragma omp parallel if(position = first)
  ;
  (void)(position = first);
#pragma acc parallel if(position = first)
  ;
}

void calls(Series series, const Series &fixed, bool flag, double position,
           char letter, char *name) {
  (void)(series(1));
#pragma omp parallel if(series(1))
  ;
  (void)(series(1));
#pragma acc parallel if(series(1))
  ;
  (void)(series(position));
#pragma omp parallel if(series(position))
  ;
  (void)(series(position));
#pragma acc parallel if(series(position))
  ;
  (void)(series(letter));
#pragma omp parallel if(series(letter))
  ;
  (void)(series(letter));
#pragma acc parallel if(series(letter))
  ;
  (void)(series(1, 2));
#pragma omp parallel if(series(1, 2))
  ;
  (void)(series(1, 2));
#pragma acc parallel if(series(1, 2))
  ;
  (void)(fixed(1, 2));
#pragma omp parallel if(fixed(1, 2))
  ;
  (void)(fixed(1, 2));
#pragma acc parallel if(fixed(1, 2))
  ;
  (void)(fixed(name));
#pragma omp parallel if(fixed(name))
  ;
  (void)(fixed(name));
#pragma acc parallel if(fixed(name))
  ;
  (void)(&series);
#pragma omp parallel if(&series)
  ;
  (void)(&series);
#pragma acc parallel if(&series)
  ;
  (void)(&fixed);
#pragma omp parallel if(&fixed)
  ;
  (void)(&fixed);
#pragma acc parallel if(&fixed)
  ;
  (void)(fixed && flag);
#pragma omp parallel if(fixed && flag)
  ;
  (void)(fixed && flag);
#pragma acc parallel if(fixed && flag)
  ;
}

void instances(Box<double> box, const Box<long> &fixed, double number) {
  (void)(*box);
#pragma omp parallel if(*box)
  ;
  (void)(*box);
#pragma acc parallel if(*box)
  ;
  (void)(*fixed);
#pragma omp parallel if(*fixed)
  ;
  (void)(*fixed);
#pragma acc parallel if(*fixed)
  ;
  (void)(&*fixed);
#pragma omp parallel if(&*fixed)
  ;
  (void)(&*fixed);
#pragma acc parallel if(&*fixed)
  ;
  (void)(box + number);
#pragma omp parallel if(box + number)
  ;
  (void)(box + number);
#pragma acc parallel if(box + number)
  ;
  (void)(box + 1);
#pragma omp parallel if(box + 1)
  ;
  (void)(box + 1);
#pragma acc parallel if(box + 1)
  ;
}

namespace library {
struct Value {
  int content;
};
inline namespace version_1 {
short operator*(Value, Value);
}
} // namespace library

struct Holder {
  int &operator*() &;
  const int &operator*() const &;
  long operator*() &&;
  int operator-();
  long operator-() const volatile;
  int operator+(const int (&)[4]) const;
  long operator+(void *) const;
};
Holder hold();

void qualifiers(library::Value value, Holder holder, const Holder &fixed,
                volatile Holder &changing, int (&elements)[4]) {
  (void)(value * value);
#pragma omp parallel if(value * value)
  ;
  (void)(value * value);
#pragma acc parallel if(value * value)
  ;
  (void)(*holder);
#pragma omp parallel if(*holder)
  ;
  (void)(*holder);
#pragma acc parallel if(*holder)
  ;
  (void)(*fixed);
#pragma omp parallel if(*fixed)
  ;
  (void)(*fixed);
#pragma acc parallel if(*fixed)
  ;
  (void)(*hold());
#pragma omp parallel if(*hold())
  ;
  (void)(*hold());
#pragma acc parallel if(*hold())
  ;
  (void)(-holder);
#pragma omp parallel if(-holder)
  ;
  (void)(-holder);
#pragma acc parallel if(-holder)
  ;
  (void)(-changing);
#pragma omp parallel if(-changing)
  ;
  (void)(-changing);
#pragma acc parallel if(-changing)
  ;
  (void)(holder + elements);
#pragma omp parallel if(holder + elements)
  ;
  (void)(holder + elements);
#pragma acc parallel if(holder + elements)
  ;
}

// Overloaded functions that differ in the conversions of their arguments
namespace ranking {
struct Base {
  int content;
};
struct Middle : Base {
  int operator+(int) const;
  int operator-(int) const;
  short operator-(const char *) const;
};
struct Derived : Middle {
  using Middle::operator-;
  long operator-(double) const;
};
long operator+(const Derived &, int);
long operator-(const Base &, int);
Derived makeObject();
const Derived makeConstant();

struct Temporaries {
  int operator()(Derived &&) const;
  long operator()(const Derived &&) const;
  short operator()(const Derived &) const;
  int operator()(int &&) const;
  long operator()(const int &) const;
};
struct Hierarchy {
  int operator()(const Base &) const;
  long operator()(const Middle &) const;
  int operator()(const Base *) const;
  short operator()(const void *) const;
  char operator()(bool) const;
};
struct Qualified {
  int operator()(Base &) const;
  long operator()(const Base &) const;
  short operator()(const volatile Base &) const;
  int operator()(int *) const;
  long operator()(const int *) const;
  short operator()(const volatile int *) const;
};
struct Mixed {
  int operator()(Derived, long) const;
  long operator()(const Derived &, int) const;
  int operator()(int) const;
  long operator()(...) const;
  short operator[](long &&) const;
};

struct Meters {
  operator int() const;
};
struct Kilometers : Meters {};
struct Units {
  int operator()(long) const;
  long operator()(int) const;
};
struct Extents {
  int operator()(const int (&)[2]) const;
  long operator()(const int (&)[4]) const;
  short operator()(const int *) const;
};

struct Amount {
  Amount(int);
};
long operator%(const Amount &, const Amount &);
long operator%(const Amount &, const char *);
enum Level { low, high };
enum Size : unsigned char { small, large };
struct Sizes {
  int operator()(int) const;
  long operator()(unsigned char) const;
  short operator()(double) const;
};
} // namespace ranking

void conversions(ranking::Derived object, const ranking::Derived &fixed,
                 volatile ranking::Derived &changing, int number,
                 const int &constant, int (&elements)[4], int (&pair)[2],
                 int (&others)[3], double factor, const char *text,
                 ranking::Extents extents,
                 ranking::Temporaries temporaries, ranking::Hierarchy hierarchy,
                 ranking::Qualified qualified, ranking::Mixed mixed) {
  (void)(object + 1);
#pragma omp parallel if(object + 1)
  ;
  (void)(object + 1);
#pragma acc parallel if(object + 1)
  ;
  (void)(fixed + 1);
#pragma omp parallel if(fixed + 1)
  ;
  (void)(fixed + 1);
#pragma acc parallel if(fixed + 1)
  ;
  (void)(object - 1);
#pragma omp parallel if(object - 1)
  ;
  (void)(object - 1);
#pragma acc parallel if(object - 1)
  ;
  (void)(object - factor);
#pragma omp parallel if(object - factor)
  ;
  (void)(object - factor);
#pragma acc parallel if(object - factor)
  ;
  (void)(object - text);
#pragma omp parallel if(object - text)
  ;
  (void)(object - text);
#pragma acc parallel if(object - text)
  ;
  (void)(temporaries(ranking::makeObject()));
#pragma omp parallel if(temporaries(ranking::makeObject()))
  ;
  (void)(temporaries(ranking::makeObject()));
#pragma acc parallel if(temporaries(ranking::makeObject()))
  ;
  (void)(temporaries(ranking::makeConstant()));
#pragma omp parallel if(temporaries(ranking::makeConstant()))
  ;
  (void)(temporaries(ranking::makeConstant()));
#pragma acc parallel if(temporaries(ranking::makeConstant()))
  ;
  (void)(temporaries(object));
#pragma omp parallel if(temporaries(object))
  ;
  (void)(temporaries(object));
#pragma acc parallel if(temporaries(object))
  ;
  (void)(temporaries(number));
#pragma omp parallel if(temporaries(number))
  ;
  (void)(temporaries(number));
#pragma acc parallel if(temporaries(number))
  ;
  (void)(temporaries(number + 1));
#pragma omp parallel if(temporaries(number + 1))
  ;
  (void)(temporaries(number + 1));
#pragma acc parallel if(temporaries(number + 1))
  ;
  (void)(hierarchy(object));
#pragma omp parallel if(hierarchy(object))
  ;
  (void)(hierarchy(object));
#pragma acc parallel if(hierarchy(object))
  ;
  (void)(hierarchy(&object));
#pragma omp parallel if(hierarchy(&object))
  ;
  (void)(hierarchy(&object));
#pragma acc parallel if(hierarchy(&object))
  ;
  (void)(hierarchy(&number));
#pragma omp parallel if(hierarchy(&number))
  ;
  (void)(hierarchy(&number));
#pragma acc parallel if(hierarchy(&number))
  ;
  (void)(hierarchy(number == 1));
#pragma omp parallel if(hierarchy(number == 1))
  ;
  (void)(hierarchy(number == 1));
#pragma acc parallel if(hierarchy(number == 1))
  ;
  (void)(qualified(object));
#pragma omp parallel if(qualified(object))
  ;
  (void)(qualified(object));
#pragma acc parallel if(qualified(object))
  ;
  (void)(qualified(fixed));
#pragma omp parallel if(qualified(fixed))
  ;
  (void)(qualified(fixed));
#pragma acc parallel if(qualified(fixed))
  ;
  (void)(qualified(changing));
#pragma omp parallel if(qualified(changing))
  ;
  (void)(qualified(changing));
#pragma acc parallel if(qualified(changing))
  ;
  (void)(qualified(&number));
#pragma omp parallel if(qualified(&number))
  ;
  (void)(qualified(&number));
#pragma acc parallel if(qualified(&number))
  ;
  (void)(qualified(&constant));
#pragma omp parallel if(qualified(&constant))
  ;
  (void)(qualified(&constant));
#pragma acc parallel if(qualified(&constant))
  ;
  (void)(qualified(elements));
#pragma omp parallel if(qualified(elements))
  ;
  (void)(qualified(elements));
#pragma acc parallel if(qualified(elements))
  ;
  (void)(mixed(object, 1));
#pragma omp parallel if(mixed(object, 1))
  ;
  (void)(mixed(object, 1));
#pragma acc parallel if(mixed(object, 1))
  ;
  (void)(mixed(number));
#pragma omp parallel if(mixed(number))
  ;
  (void)(mixed(number));
#pragma acc parallel if(mixed(number))
  ;
  (void)(mixed(object));
#pragma omp parallel if(mixed(object))
  ;
  (void)(mixed(object));
#pragma acc parallel if(mixed(object))
  ;
  (void)(mixed[number]);
#pragma omp parallel if(mixed[number])
  ;
  (void)(mixed[number]);
#pragma acc parallel if(mixed[number])
  ;
  (void)(extents(pair));
#pragma omp parallel if(extents(pair))
  ;
  (void)(extents(pair));
#pragma acc parallel if(extents(pair))
  ;
  (void)(extents(elements));
#pragma omp parallel if(extents(elements))
  ;
  (void)(extents(elements));
#pragma acc parallel if(extents(elements))
  ;
  (void)(extents(others));
#pragma omp parallel if(extents(others))
  ;
  (void)(extents(others));
#pragma acc parallel if(extents(others))
  ;
}

void units(ranking::Units units, ranking::Meters meters,
           const ranking::Kilometers &kilometers, ranking::Level level,
           ranking::Amount amount, ranking::Size size, ranking::Sizes sizes,
           const char *text) {
  using ranking::operator%;
  (void)(units(meters));
#pragma omp parallel if(units(meters))
  ;
  (void)(units(meters));
#pragma acc parallel if(units(meters))
  ;
  (void)(units(kilometers));
#pragma omp parallel if(units(kilometers))
  ;
  (void)(units(kilometers));
#pragma acc parallel if(units(kilometers))
  ;
  (void)(amount % 2);
#pragma omp parallel if(amount % 2)
  ;
  (void)(amount % 2);
#pragma acc parallel if(amount % 2)
  ;
  (void)(amount % text);
#pragma omp parallel if(amount % text)
  ;
  (void)(amount % text);
#pragma acc parallel if(amount % text)
  ;
  (void)(level % 2);
#pragma omp parallel if(level % 2)
  ;
  (void)(level % 2);
#pragma acc parallel if(level % 2)
  ;
  (void)(sizes(level));
#pragma omp parallel if(sizes(level))
  ;
  (void)(sizes(level));
#pragma acc parallel if(sizes(level))
  ;
  (void)(sizes(size));
#pragma omp parallel if(sizes(size))
  ;
  (void)(sizes(size));
#pragma acc parallel if(sizes(size))
  ;
  (void)(&outside);
#pragma omp parallel if(&outside)
  ;
  (void)(&outside);
#pragma acc parallel if(&outside)
  ;
  (void)(&::outside);
#pragma omp parallel if(&::outside)
  ;
  (void)(&::outside);
#pragma acc parallel if(&::outside)
  ;
  (void)(&places::place);
#pragma omp parallel if(&places::place)
  ;
  (void)(&places::place);
#pragma acc parallel if(&places::place)
  ;
  (void)(&places::fixed_place);
#pragma omp parallel if(&places::fixed_place)
  ;
  (void)(&places::fixed_place);
#pragma acc parallel if(&places::fixed_place)
  ;
  (void)(*&places::place > 0);
#pragma omp parallel if(*&places::place > 0)
  ;
  (void)(*&places::place > 0);
#pragma acc parallel if(*&places::place > 0)
  ;
  (void)(&places::Home::shared);
#pragma omp parallel if(&places::Home::shared)
  ;
  (void)(&places::Home::shared);
#pragma acc parallel if(&places::Home::shared)
  ;
  (void)(*&places::Home::shared);
#pragma omp parallel if(*&places::Home::shared)
  ;
  (void)(*&places::Home::shared);
#pragma acc parallel if(*&places::Home::shared)
  ;
  (void)(&places::Home::count);
#pragma omp parallel if(&places::Home::count)
  ;
  (void)(&places::Home::count);
#pragma acc parallel if(&places::Home::count)
  ;
  (void)(&places::Home::own);
#pragma omp parallel if(&places::Home::own)
  ;
  (void)(&places::Home::own);
#pragma acc parallel if(&places::Home::own)
  ;
  (void)(&places::Home::rooms);
#pragma omp parallel if(&places::Home::rooms)
  ;
  (void)(&places::Home::rooms);
#pragma acc parallel if(&places::Home::rooms)
  ;
  (void)(&places::side);
#pragma omp parallel if(&places::side)
  ;
  (void)(&places::side);
#pragma acc parallel if(&places::side)
  ;
  (void)(&places::Side::left);
#pragma omp parallel if(&places::Side::left)
  ;
  (void)(&places::Side::left);
#pragma acc parallel if(&places::Side::left)
  ;
}

struct Clock {
  static int now() noexcept;
  static int later();
  static int print(const char *, ...) noexcept;
};
struct Quietly {
  long operator()(int (*)() noexcept) const;
};
struct Anyhow {
  long operator()(int (*)()) const;
  char operator()(int (*)() noexcept) const;
};
struct Formats {
  long operator()(int (*)(const char *, ...) noexcept) const;
};
void staticMembers(Quietly quietly, Anyhow anyhow, Formats formats) {
  (void)(&Clock::now);
#pragma omp parallel if(&Clock::now)
  ;
  (void)(&Clock::now);
#pragma acc parallel if(&Clock::now)
  ;
  (void)(&Clock::later);
#pragma omp parallel if(&Clock::later)
  ;
  (void)(&Clock::later);
#pragma acc parallel if(&Clock::later)
  ;
  (void)(&Clock::print);
#pragma omp parallel if(&Clock::print)
  ;
  (void)(&Clock::print);
#pragma acc parallel if(&Clock::print)
  ;
  (void)(quietly(&Clock::now));
#pragma omp parallel if(quietly(&Clock::now))
  ;
  (void)(quietly(&Clock::now));
#pragma acc parallel if(quietly(&Clock::now))
  ;
  (void)(anyhow(&Clock::now));
#pragma omp parallel if(anyhow(&Clock::now))
  ;
  (void)(anyhow(&Clock::now));
#pragma acc parallel if(anyhow(&Clock::now))
  ;
  (void)(anyhow(&Clock::later));
#pragma omp parallel if(anyhow(&Clock::later))
  ;
  (void)(anyhow(&Clock::later));
#pragma acc parallel if(anyhow(&Clock::later))
  ;
  (void)(formats(&Clock::print));
#pragma omp parallel if(formats(&Clock::print))
  ;
  (void)(formats(&Clock::print));
#pragma acc parallel if(formats(&Clock::print))
  ;
}
