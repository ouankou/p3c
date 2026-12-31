// Calls of functions that have the same name

struct Text {
  operator const char *() const;
};
struct Number {
  Number(int);
};
struct Animal {};
struct Dog : Animal {};
enum Color { red, green };
enum class Size : short { small, large };

int over(int);
long over(long);
double over(double);
char over(const char *);
short over(Number, Number);
int *over();
bool over(int, long, char = 'x');

int many(int, int);
long many(int, ...);
char many(const char *, ...);

int by_reference(int &);
long by_reference(const int &);
char by_reference(int &&);

int pointer(void *);
long pointer(const int *);
char pointer(int *);
short pointer(bool);

int animal(Animal);
long animal(const Dog &);
char animal(const Animal *);
short animal(const void *);

int color(int);
long color(Color);
char color(Size);

int array(int (&)[2]);
long array(int (&)[3]);
char array(const char *);

int function(int (*)(int));
long function(double (*)(double));

namespace library {
struct Item {
  friend int hidden(Item, int);
  friend long hidden(Item, long);
};
struct Special : Item {};
int size(const Item &);
long size(const Special &);
int only(Item);
int over(Item);
long over(Special, int = 0);
inline namespace version {
char over(Item, char);
}
namespace inner {
int over(int, int, int);
}
} // namespace library
int size(int);

namespace more {
char over(char, char);
}

// A template that is no better than the other functions
template <class Type> int both(const Type &);
long both(const int &);
template <class Type> int both(Type *, Type);
char both(int, int);
template <class Type> long both(Type, Type, Type);

struct Base {
  int inherited(int);
  long inherited(long);
};
struct Box : Base {
  using Base::inherited;
  char inherited(int, int);
  char inherited(char);
  int get();
  const long get() const;
  long get(int) const;
  int get(int);
  char get(long);
  short get(long) const;
  static short get(Text);
  int &at(int);
  const int &at(int) const;
  int value(int) &;
  long value(int) &&;
  int variable;
  void members(int n, long l) {
    (void)(get());
#pragma omp parallel if (get())
    ;
    (void)(get());
#pragma acc parallel if (get())
    ;
    (void)(get(n));
#pragma omp parallel if (get(n))
    ;
    (void)(get(n));
#pragma acc parallel if (get(n))
    ;
    (void)(this->get(l));
#pragma omp parallel if (this->get(l))
    ;
    (void)(this->get(l));
#pragma acc parallel if (this->get(l))
    ;
    (void)(inherited(n));
#pragma omp parallel if (inherited(n))
    ;
    (void)(inherited(n));
#pragma acc parallel if (inherited(n))
    ;
    (void)(Base::inherited(l));
#pragma omp parallel if (Base::inherited(l))
    ;
    (void)(Base::inherited(l));
#pragma acc parallel if (Base::inherited(l))
    ;
    (void)(inherited(n, n));
#pragma omp parallel if (inherited(n, n))
    ;
    (void)(inherited(n, n));
#pragma acc parallel if (inherited(n, n))
    ;
    (void)(over(l));
#pragma omp parallel if (over(l))
    ;
    (void)(over(l));
#pragma acc parallel if (over(l))
    ;
  }
  void constant(int n) const {
    (void)(get());
#pragma omp parallel if (get())
    ;
    (void)(get());
#pragma acc parallel if (get())
    ;
    (void)(get(n));
#pragma omp parallel if (get(n))
    ;
    (void)(get(n));
#pragma acc parallel if (get(n))
    ;
    (void)(at(n));
#pragma omp parallel if (at(n))
    ;
    (void)(at(n));
#pragma acc parallel if (at(n))
    ;
  }
  static void none(Text text) {
    (void)(get(text));
#pragma omp parallel if (get(text))
    ;
    (void)(get(text));
#pragma acc parallel if (get(text))
    ;
  }
};

struct Pointer {
  Box *operator->() const;
};
Box make();

void types(int n, long l, double d, float f, char c, short s, unsigned u,
           bool b, const int constant, Text text, Dog dog, Color a_color,
           Size a_size, int *pointer_to_int, const int *pointer_to_constant,
           double *pointer_to_double, int (&two)[2], int (&three)[3],
           int (*of_int)(int), double (*of_double)(double), library::Item item,
           library::Special special, Box box, const Box constant_box,
           Box *boxes, const Box &reference, Pointer smart, Number number) {
  (void)(over(n));
#pragma omp parallel if (over(n))
  ;
  (void)(over(n));
#pragma acc parallel if (over(n))
  ;
  (void)(over(l));
#pragma omp parallel if (over(l))
  ;
  (void)(over(l));
#pragma acc parallel if (over(l))
  ;
  (void)(over(d));
#pragma omp parallel if (over(d))
  ;
  (void)(over(d));
#pragma acc parallel if (over(d))
  ;
  (void)(over(f));
#pragma omp parallel if (over(f))
  ;
  (void)(over(f));
#pragma acc parallel if (over(f))
  ;
  (void)(over(c));
#pragma omp parallel if (over(c))
  ;
  (void)(over(c));
#pragma acc parallel if (over(c))
  ;
  (void)(over(s));
#pragma omp parallel if (over(s))
  ;
  (void)(over(s));
#pragma acc parallel if (over(s))
  ;
  (void)(over(b));
#pragma omp parallel if (over(b))
  ;
  (void)(over(b));
#pragma acc parallel if (over(b))
  ;
  (void)(over(2.5));
#pragma omp parallel if (over(2.5))
  ;
  (void)(over(2.5));
#pragma acc parallel if (over(2.5))
  ;
  (void)(over(3L));
#pragma omp parallel if (over(3L))
  ;
  (void)(over(3L));
#pragma acc parallel if (over(3L))
  ;
  (void)(over('c'));
#pragma omp parallel if (over('c'))
  ;
  (void)(over('c'));
#pragma acc parallel if (over('c'))
  ;
  (void)(over("text"));
#pragma omp parallel if (over("text"))
  ;
  (void)(over("text"));
#pragma acc parallel if (over("text"))
  ;
  (void)(over(text));
#pragma omp parallel if (over(text))
  ;
  (void)(over(text));
#pragma acc parallel if (over(text))
  ;
  (void)(over());
#pragma omp parallel if (over())
  ;
  (void)(over());
#pragma acc parallel if (over())
  ;
  (void)(over(n, n));
#pragma omp parallel if (over(n, n))
  ;
  (void)(over(n, n));
#pragma acc parallel if (over(n, n))
  ;
  (void)(over(number, number));
#pragma omp parallel if (over(number, number))
  ;
  (void)(over(number, number));
#pragma acc parallel if (over(number, number))
  ;
  (void)(over(n, l));
#pragma omp parallel if (over(n, l))
  ;
  (void)(over(n, l));
#pragma acc parallel if (over(n, l))
  ;
  (void)(over(n, l, c));
#pragma omp parallel if (over(n, l, c))
  ;
  (void)(over(n, l, c));
#pragma acc parallel if (over(n, l, c))
  ;
  (void)(over(over(n)));
#pragma omp parallel if (over(over(n)))
  ;
  (void)(over(over(n)));
#pragma acc parallel if (over(over(n)))
  ;
  (void)(over(over(over(d)) + over(l)));
#pragma omp parallel if (over(over(over(d)) + over(l)))
  ;
  (void)(over(over(over(d)) + over(l)));
#pragma acc parallel if (over(over(over(d)) + over(l)))
  ;
  (void)(::over(n));
#pragma omp parallel if (::over(n))
  ;
  (void)(::over(n));
#pragma acc parallel if (::over(n))
  ;
  (void)(over(a_color));
#pragma omp parallel if (over(a_color))
  ;
  (void)(over(a_color));
#pragma acc parallel if (over(a_color))
  ;
  (void)(over(two[1]));
#pragma omp parallel if (over(two[1]))
  ;
  (void)(over(two[1]));
#pragma acc parallel if (over(two[1]))
  ;
  (void)(many(n, n));
#pragma omp parallel if (many(n, n))
  ;
  (void)(many(n, n));
#pragma acc parallel if (many(n, n))
  ;
  (void)(many(n));
#pragma omp parallel if (many(n))
  ;
  (void)(many(n));
#pragma acc parallel if (many(n))
  ;
  (void)(many(n, d));
#pragma omp parallel if (many(n, d))
  ;
  (void)(many(n, d));
#pragma acc parallel if (many(n, d))
  ;
  (void)(many(n, n, d));
#pragma omp parallel if (many(n, n, d))
  ;
  (void)(many(n, n, d));
#pragma acc parallel if (many(n, n, d))
  ;
  (void)(many("%d", n));
#pragma omp parallel if (many("%d", n))
  ;
  (void)(many("%d", n));
#pragma acc parallel if (many("%d", n))
  ;
  (void)(by_reference(n));
#pragma omp parallel if (by_reference(n))
  ;
  (void)(by_reference(n));
#pragma acc parallel if (by_reference(n))
  ;
  (void)(by_reference(constant));
#pragma omp parallel if (by_reference(constant))
  ;
  (void)(by_reference(constant));
#pragma acc parallel if (by_reference(constant))
  ;
  (void)(by_reference(n + 1));
#pragma omp parallel if (by_reference(n + 1))
  ;
  (void)(by_reference(n + 1));
#pragma acc parallel if (by_reference(n + 1))
  ;
  (void)(by_reference(three[n]));
#pragma omp parallel if (by_reference(three[n]))
  ;
  (void)(by_reference(three[n]));
#pragma acc parallel if (by_reference(three[n]))
  ;
  (void)(by_reference(l));
#pragma omp parallel if (by_reference(l))
  ;
  (void)(by_reference(l));
#pragma acc parallel if (by_reference(l))
  ;
  (void)(pointer(pointer_to_int));
#pragma omp parallel if (pointer(pointer_to_int))
  ;
  (void)(pointer(pointer_to_int));
#pragma acc parallel if (pointer(pointer_to_int))
  ;
  (void)(pointer(pointer_to_constant));
#pragma omp parallel if (pointer(pointer_to_constant))
  ;
  (void)(pointer(pointer_to_constant));
#pragma acc parallel if (pointer(pointer_to_constant))
  ;
  (void)(pointer(pointer_to_double));
#pragma omp parallel if (pointer(pointer_to_double))
  ;
  (void)(pointer(pointer_to_double));
#pragma acc parallel if (pointer(pointer_to_double))
  ;
  (void)(pointer(two));
#pragma omp parallel if (pointer(two))
  ;
  (void)(pointer(two));
#pragma acc parallel if (pointer(two))
  ;
  (void)(pointer(&n));
#pragma omp parallel if (pointer(&n))
  ;
  (void)(pointer(&n));
#pragma acc parallel if (pointer(&n))
  ;
  (void)(pointer(b));
#pragma omp parallel if (pointer(b))
  ;
  (void)(pointer(b));
#pragma acc parallel if (pointer(b))
  ;
  (void)(animal(dog));
#pragma omp parallel if (animal(dog))
  ;
  (void)(animal(dog));
#pragma acc parallel if (animal(dog))
  ;
  (void)(animal(&dog));
#pragma omp parallel if (animal(&dog))
  ;
  (void)(animal(&dog));
#pragma acc parallel if (animal(&dog))
  ;
  (void)(animal(&n));
#pragma omp parallel if (animal(&n))
  ;
  (void)(animal(&n));
#pragma acc parallel if (animal(&n))
  ;
  (void)(color(a_color));
#pragma omp parallel if (color(a_color))
  ;
  (void)(color(a_color));
#pragma acc parallel if (color(a_color))
  ;
  (void)(color(red));
#pragma omp parallel if (color(red))
  ;
  (void)(color(red));
#pragma acc parallel if (color(red))
  ;
  (void)(color(a_size));
#pragma omp parallel if (color(a_size))
  ;
  (void)(color(a_size));
#pragma acc parallel if (color(a_size))
  ;
  (void)(color(Size::large));
#pragma omp parallel if (color(Size::large))
  ;
  (void)(color(Size::large));
#pragma acc parallel if (color(Size::large))
  ;
  (void)(color(s));
#pragma omp parallel if (color(s))
  ;
  (void)(color(s));
#pragma acc parallel if (color(s))
  ;
  (void)(array(two));
#pragma omp parallel if (array(two))
  ;
  (void)(array(two));
#pragma acc parallel if (array(two))
  ;
  (void)(array(three));
#pragma omp parallel if (array(three))
  ;
  (void)(array(three));
#pragma acc parallel if (array(three))
  ;
  (void)(array("text"));
#pragma omp parallel if (array("text"))
  ;
  (void)(array("text"));
#pragma acc parallel if (array("text"))
  ;
  (void)(function(of_int));
#pragma omp parallel if (function(of_int))
  ;
  (void)(function(of_int));
#pragma acc parallel if (function(of_int))
  ;
  (void)(function(of_double));
#pragma omp parallel if (function(of_double))
  ;
  (void)(function(of_double));
#pragma acc parallel if (function(of_double))
  ;
  (void)(function(function(of_int) ? of_int : of_int));
#pragma omp parallel if (function(function(of_int) ? of_int : of_int))
  ;
  (void)(function(function(of_int) ? of_int : of_int));
#pragma acc parallel if (function(function(of_int) ? of_int : of_int))
  ;
  (void)(size(item));
#pragma omp parallel if (size(item))
  ;
  (void)(size(item));
#pragma acc parallel if (size(item))
  ;
  (void)(size(special));
#pragma omp parallel if (size(special))
  ;
  (void)(size(special));
#pragma acc parallel if (size(special))
  ;
  (void)(size(n));
#pragma omp parallel if (size(n))
  ;
  (void)(size(n));
#pragma acc parallel if (size(n))
  ;
  (void)(library::size(special));
#pragma omp parallel if (library::size(special))
  ;
  (void)(library::size(special));
#pragma acc parallel if (library::size(special))
  ;
  (void)(only(item));
#pragma omp parallel if (only(item))
  ;
  (void)(only(item));
#pragma acc parallel if (only(item))
  ;
  (void)(only(special));
#pragma omp parallel if (only(special))
  ;
  (void)(only(special));
#pragma acc parallel if (only(special))
  ;
  (void)(over(item));
#pragma omp parallel if (over(item))
  ;
  (void)(over(item));
#pragma acc parallel if (over(item))
  ;
  (void)(over(special));
#pragma omp parallel if (over(special))
  ;
  (void)(over(special));
#pragma acc parallel if (over(special))
  ;
  (void)(over(special, n));
#pragma omp parallel if (over(special, n))
  ;
  (void)(over(special, n));
#pragma acc parallel if (over(special, n))
  ;
  (void)(over(item, c));
#pragma omp parallel if (over(item, c))
  ;
  (void)(over(item, c));
#pragma acc parallel if (over(item, c))
  ;
  (void)(library::over(special));
#pragma omp parallel if (library::over(special))
  ;
  (void)(library::over(special));
#pragma acc parallel if (library::over(special))
  ;
  (void)(library::inner::over(1, 2, 3));
#pragma omp parallel if (library::inner::over(1, 2, 3))
  ;
  (void)(library::inner::over(1, 2, 3));
#pragma acc parallel if (library::inner::over(1, 2, 3))
  ;
  (void)(hidden(item, n));
#pragma omp parallel if (hidden(item, n))
  ;
  (void)(hidden(item, n));
#pragma acc parallel if (hidden(item, n))
  ;
  (void)(hidden(special, l));
#pragma omp parallel if (hidden(special, l))
  ;
  (void)(hidden(special, l));
#pragma acc parallel if (hidden(special, l))
  ;
  (void)(both(n));
#pragma omp parallel if (both(n))
  ;
  (void)(both(n));
#pragma acc parallel if (both(n))
  ;
  (void)(both(n, n));
#pragma omp parallel if (both(n, n))
  ;
  (void)(both(n, n));
#pragma acc parallel if (both(n, n))
  ;
  (void)(box.get());
#pragma omp parallel if (box.get())
  ;
  (void)(box.get());
#pragma acc parallel if (box.get())
  ;
  (void)(constant_box.get());
#pragma omp parallel if (constant_box.get())
  ;
  (void)(constant_box.get());
#pragma acc parallel if (constant_box.get())
  ;
  (void)(reference.get());
#pragma omp parallel if (reference.get())
  ;
  (void)(reference.get());
#pragma acc parallel if (reference.get())
  ;
  (void)(box.get(n));
#pragma omp parallel if (box.get(n))
  ;
  (void)(box.get(n));
#pragma acc parallel if (box.get(n))
  ;
  (void)(box.get(l));
#pragma omp parallel if (box.get(l))
  ;
  (void)(box.get(l));
#pragma acc parallel if (box.get(l))
  ;
  (void)(constant_box.get(n));
#pragma omp parallel if (constant_box.get(n))
  ;
  (void)(constant_box.get(n));
#pragma acc parallel if (constant_box.get(n))
  ;
  (void)(boxes->get());
#pragma omp parallel if (boxes->get())
  ;
  (void)(boxes->get());
#pragma acc parallel if (boxes->get())
  ;
  (void)(boxes[1].get());
#pragma omp parallel if (boxes[1].get())
  ;
  (void)(boxes[1].get());
#pragma acc parallel if (boxes[1].get())
  ;
  (void)((*boxes).get(l));
#pragma omp parallel if ((*boxes).get(l))
  ;
  (void)((*boxes).get(l));
#pragma acc parallel if ((*boxes).get(l))
  ;
  (void)((&constant_box)->get());
#pragma omp parallel if ((&constant_box)->get())
  ;
  (void)((&constant_box)->get());
#pragma acc parallel if ((&constant_box)->get())
  ;
  (void)(box.at(n));
#pragma omp parallel if (box.at(n))
  ;
  (void)(box.at(n));
#pragma acc parallel if (box.at(n))
  ;
  (void)(constant_box.at(n));
#pragma omp parallel if (constant_box.at(n))
  ;
  (void)(constant_box.at(n));
#pragma acc parallel if (constant_box.at(n))
  ;
  (void)(box.value(n));
#pragma omp parallel if (box.value(n))
  ;
  (void)(box.value(n));
#pragma acc parallel if (box.value(n))
  ;
  (void)(make().value(n));
#pragma omp parallel if (make().value(n))
  ;
  (void)(make().value(n));
#pragma acc parallel if (make().value(n))
  ;
  (void)(make().get());
#pragma omp parallel if (make().get())
  ;
  (void)(make().get());
#pragma acc parallel if (make().get())
  ;
  (void)(smart->get());
#pragma omp parallel if (smart->get())
  ;
  (void)(smart->get());
#pragma acc parallel if (smart->get())
  ;
  (void)(smart->get(l));
#pragma omp parallel if (smart->get(l))
  ;
  (void)(smart->get(l));
#pragma acc parallel if (smart->get(l))
  ;
  (void)(box.inherited(n));
#pragma omp parallel if (box.inherited(n))
  ;
  (void)(box.inherited(n));
#pragma acc parallel if (box.inherited(n))
  ;
  (void)(box.inherited(l));
#pragma omp parallel if (box.inherited(l))
  ;
  (void)(box.inherited(l));
#pragma acc parallel if (box.inherited(l))
  ;
  (void)(box.inherited(c));
#pragma omp parallel if (box.inherited(c))
  ;
  (void)(box.inherited(c));
#pragma acc parallel if (box.inherited(c))
  ;
  (void)(box.inherited(n, n));
#pragma omp parallel if (box.inherited(n, n))
  ;
  (void)(box.inherited(n, n));
#pragma acc parallel if (box.inherited(n, n))
  ;
  (void)(box.get(text));
#pragma omp parallel if (box.get(text))
  ;
  (void)(box.get(text));
#pragma acc parallel if (box.get(text))
  ;
  (void)(Box::get(text));
#pragma omp parallel if (Box::get(text))
  ;
  (void)(Box::get(text));
#pragma acc parallel if (Box::get(text))
  ;
  (void)(boxes->inherited(box.get(l)));
#pragma omp parallel if (boxes->inherited(box.get(l)))
  ;
  (void)(boxes->inherited(box.get(l)));
#pragma acc parallel if (boxes->inherited(box.get(l)))
  ;
  using namespace more;
  (void)(over(c, c));
#pragma omp parallel if (over(c, c))
  ;
  (void)(over(c, c));
#pragma acc parallel if (over(c, c))
  ;
}

void local(int n) {
  int (*over)(int) = nullptr;
  (void)(over(n));
#pragma omp parallel if (over(n))
  ;
  (void)(over(n));
#pragma acc parallel if (over(n))
  ;
  {
    using library::size;
    library::Special special;
    (void)(size(special));
#pragma omp parallel if (size(special))
    ;
    (void)(size(special));
#pragma acc parallel if (size(special))
    ;
  }
}

namespace blocks {

struct Item {
  int value;
};
long found(Item);
long other(Item);
long pair(Item, int);
int operator+(Item, Item);

namespace outer {
int other(Item);
long number(int);
int number(double);
long late(int);

void first() {
  double late(double);
  double later(double);
}

// A function that a block declares hides all others, and the namespaces of the
// arguments don't matter then.
void calls(Item item, int n) {
  {
    int found(Item);
    int number(double);
    (void)(found(item) > 0);
#pragma omp parallel if (found(item) > 0)
    ;
    (void)(found(item) > 0);
#pragma acc parallel if (found(item) > 0)
    ;
    (void)(number(n) > 0);
#pragma omp parallel if (number(n) > 0)
    ;
    (void)(number(n) > 0);
#pragma acc parallel if (number(n) > 0)
    ;
    (void)(item + item);
#pragma omp parallel if (item + item)
    ;
    (void)(item + item);
#pragma acc parallel if (item + item)
    ;
    {
      extern int other(Item);
      (void)(found(item) + other(item));
#pragma omp parallel if (found(item) + other(item))
      ;
      (void)(found(item) + other(item));
#pragma acc parallel if (found(item) + other(item))
      ;
    }
  }
  (void)(number(n) > 0);
#pragma omp parallel if (number(n) > 0)
  ;
  (void)(number(n) > 0);
#pragma acc parallel if (number(n) > 0)
  ;
  (void)(late(n) > 0);
#pragma omp parallel if (late(n) > 0)
  ;
  (void)(late(n) > 0);
#pragma acc parallel if (late(n) > 0)
  ;
  {
    int pair(double);
    (void)(pair(n) > 0);
#pragma omp parallel if (pair(n) > 0)
    ;
    (void)(pair(n) > 0);
#pragma acc parallel if (pair(n) > 0)
    ;
    {
      using blocks::pair;
      (void)(pair(item, 1) > 0);
#pragma omp parallel if (pair(item, 1) > 0)
      ;
      (void)(pair(item, 1) > 0);
#pragma acc parallel if (pair(item, 1) > 0)
      ;
    }
  }
}

double later(double);

void second(int n) {
  (void)(later(n) > 0);
#pragma omp parallel if (later(n) > 0)
  ;
  (void)(later(n) > 0);
#pragma acc parallel if (later(n) > 0)
  ;
}

} // namespace outer
} // namespace blocks

namespace elsewhere {
long found(blocks::Item);

void calls(blocks::Item item) {
  {
    long found(blocks::Item);
    (void)(found(item) > 0);
#pragma omp parallel if (found(item) > 0)
    ;
    (void)(found(item) > 0);
#pragma acc parallel if (found(item) > 0)
    ;
  }
  (void)(blocks::found(item) > 0);
#pragma omp parallel if (blocks::found(item) > 0)
  ;
  (void)(blocks::found(item) > 0);
#pragma acc parallel if (blocks::found(item) > 0)
  ;
}
} // namespace elsewhere

namespace statics {
// The object doesn't matter for a static function.
struct Text {};
struct A {
  static int f(int);
  static long f(long);
  static int g(int);
  long g(double) const;
  short g(double);
  static int h(int);
  long h(long) const;
  static int k(int, int = 1);
  long k(double) const;
  int m(int) const;
  static long m(int, int = 2);
  static int v(...);
  long v(int) const;
  void self(int n) const;
};
struct B : A {
  using A::f;
  static short f(short);
  static char only(const Text &);
  char only(int);
};
int run(const A &a, A &b, const B &c, const volatile A &d, const A *p, int n,
        long l, short s, double x) {
  (void)(a.f(0));
#pragma omp parallel if (a.f(0))
  ;
  (void)(a.f(0));
#pragma acc parallel if (a.f(0))
  ;
  (void)(a.f(l) > 0);
#pragma omp parallel if (a.f(l) > 0)
  ;
  (void)(a.f(l) > 0);
#pragma acc parallel if (a.f(l) > 0)
  ;
  (void)(b.f(n) > 0);
#pragma omp parallel if (b.f(n) > 0)
  ;
  (void)(b.f(n) > 0);
#pragma acc parallel if (b.f(n) > 0)
  ;
  (void)(c.f(s) > 0);
#pragma omp parallel if (c.f(s) > 0)
  ;
  (void)(c.f(s) > 0);
#pragma acc parallel if (c.f(s) > 0)
  ;
  (void)(c.f(n) > 0);
#pragma omp parallel if (c.f(n) > 0)
  ;
  (void)(c.f(n) > 0);
#pragma acc parallel if (c.f(n) > 0)
  ;
  (void)(d.f(n) > 0);
#pragma omp parallel if (d.f(n) > 0)
  ;
  (void)(d.f(n) > 0);
#pragma acc parallel if (d.f(n) > 0)
  ;
  (void)(p->f(l) > 0);
#pragma omp parallel if (p->f(l) > 0)
  ;
  (void)(p->f(l) > 0);
#pragma acc parallel if (p->f(l) > 0)
  ;
  (void)(A::f(l) > 0);
#pragma omp parallel if (A::f(l) > 0)
  ;
  (void)(A::f(l) > 0);
#pragma acc parallel if (A::f(l) > 0)
  ;
  (void)(B::f(s) > 0);
#pragma omp parallel if (B::f(s) > 0)
  ;
  (void)(B::f(s) > 0);
#pragma acc parallel if (B::f(s) > 0)
  ;
  (void)(a.g(n) > 0);
#pragma omp parallel if (a.g(n) > 0)
  ;
  (void)(a.g(n) > 0);
#pragma acc parallel if (a.g(n) > 0)
  ;
  (void)(b.g(n) > 0);
#pragma omp parallel if (b.g(n) > 0)
  ;
  (void)(b.g(n) > 0);
#pragma acc parallel if (b.g(n) > 0)
  ;
  (void)(a.g(x) > 0);
#pragma omp parallel if (a.g(x) > 0)
  ;
  (void)(a.g(x) > 0);
#pragma acc parallel if (a.g(x) > 0)
  ;
  (void)(b.g(x) > 0);
#pragma omp parallel if (b.g(x) > 0)
  ;
  (void)(b.g(x) > 0);
#pragma acc parallel if (b.g(x) > 0)
  ;
  (void)(d.g(n) > 0);
#pragma omp parallel if (d.g(n) > 0)
  ;
  (void)(d.g(n) > 0);
#pragma acc parallel if (d.g(n) > 0)
  ;
  (void)(a.h(n) > 0);
#pragma omp parallel if (a.h(n) > 0)
  ;
  (void)(a.h(n) > 0);
#pragma acc parallel if (a.h(n) > 0)
  ;
  (void)(b.h(l) > 0);
#pragma omp parallel if (b.h(l) > 0)
  ;
  (void)(b.h(l) > 0);
#pragma acc parallel if (b.h(l) > 0)
  ;
  (void)(a.k(n) > 0);
#pragma omp parallel if (a.k(n) > 0)
  ;
  (void)(a.k(n) > 0);
#pragma acc parallel if (a.k(n) > 0)
  ;
  (void)(b.k(x) > 0);
#pragma omp parallel if (b.k(x) > 0)
  ;
  (void)(b.k(x) > 0);
#pragma acc parallel if (b.k(x) > 0)
  ;
  (void)(a.m(n, n) > 0);
#pragma omp parallel if (a.m(n, n) > 0)
  ;
  (void)(a.m(n, n) > 0);
#pragma acc parallel if (a.m(n, n) > 0)
  ;
  (void)(a.v(n) > 0);
#pragma omp parallel if (a.v(n) > 0)
  ;
  (void)(a.v(n) > 0);
#pragma acc parallel if (a.v(n) > 0)
  ;
  (void)(d.v(n) > 0);
#pragma omp parallel if (d.v(n) > 0)
  ;
  (void)(d.v(n) > 0);
#pragma acc parallel if (d.v(n) > 0)
  ;
  return 0;
}
void A::self(int n) const {
  (void)(f(n) > 0);
#pragma omp parallel if (f(n) > 0)
  ;
  (void)(f(n) > 0);
#pragma acc parallel if (f(n) > 0)
  ;
  (void)(f(0L) > 0);
#pragma omp parallel if (f(0L) > 0)
  ;
  (void)(f(0L) > 0);
#pragma acc parallel if (f(0L) > 0)
  ;
  (void)(g(n) > 0);
#pragma omp parallel if (g(n) > 0)
  ;
  (void)(g(n) > 0);
#pragma acc parallel if (g(n) > 0)
  ;
  (void)(g(1.0) > 0);
#pragma omp parallel if (g(1.0) > 0)
  ;
  (void)(g(1.0) > 0);
#pragma acc parallel if (g(1.0) > 0)
  ;
  (void)(this->f(n) > 0);
#pragma omp parallel if (this->f(n) > 0)
  ;
  (void)(this->f(n) > 0);
#pragma acc parallel if (this->f(n) > 0)
  ;
  (void)(h(2L) > 0);
#pragma omp parallel if (h(2L) > 0)
  ;
  (void)(h(2L) > 0);
#pragma acc parallel if (h(2L) > 0)
  ;
}
} // namespace statics

// Later declarations add default arguments, but those of a block have their own
// ones.
namespace defaults {
int *f(int, int);
int *f(int, int = 0);
long f(long);
namespace M {
int *g(int, int, int);
long g(long);
} // namespace M
namespace M {
int *g(int, int, int = 1);
}
int *M::g(int, int = 2, int);
long h(int, int);
int h(double);
long late(int, int);
int late(double);
struct A {
  int *m(int, int);
  long m(double);
  int *k(int, int) const;
  long k(double) const;
  static int *s(int, int = 3);
  static long s(double);
};
int *A::m(int a, int = 5) { return nullptr; }
namespace N {
struct E {};
int *of(E, int, int);
long of(...);
} // namespace N
namespace N {
int *of(E, int, int = 0);
}
int run(int n, double x, A &a, const A &c, N::E e) {
  (void)(*f(0) > 0);
#pragma omp parallel if (*f(0) > 0)
  ;
  (void)(*f(0) > 0);
#pragma acc parallel if (*f(0) > 0)
  ;
  (void)(*f(n) > 0);
#pragma omp parallel if (*f(n) > 0)
  ;
  (void)(*f(n) > 0);
#pragma acc parallel if (*f(n) > 0)
  ;
  (void)(f(1L) > 0);
#pragma omp parallel if (f(1L) > 0)
  ;
  (void)(f(1L) > 0);
#pragma acc parallel if (f(1L) > 0)
  ;
  (void)(f(0, 1) != nullptr);
#pragma omp parallel if (f(0, 1) != nullptr)
  ;
  (void)(f(0, 1) != nullptr);
#pragma acc parallel if (f(0, 1) != nullptr)
  ;
  (void)(*M::g(n) > 0);
#pragma omp parallel if (*M::g(n) > 0)
  ;
  (void)(*M::g(n) > 0);
#pragma acc parallel if (*M::g(n) > 0)
  ;
  (void)(M::g(1L) > 0);
#pragma omp parallel if (M::g(1L) > 0)
  ;
  (void)(M::g(1L) > 0);
#pragma acc parallel if (M::g(1L) > 0)
  ;
  (void)(M::g(n, n) != nullptr);
#pragma omp parallel if (M::g(n, n) != nullptr)
  ;
  (void)(M::g(n, n) != nullptr);
#pragma acc parallel if (M::g(n, n) != nullptr)
  ;
  (void)(h(n) > 0);
#pragma omp parallel if (h(n) > 0)
  ;
  (void)(h(n) > 0);
#pragma acc parallel if (h(n) > 0)
  ;
  (void)(late(n) > 0);
#pragma omp parallel if (late(n) > 0)
  ;
  (void)(late(n) > 0);
#pragma acc parallel if (late(n) > 0)
  ;
  (void)(*a.m(n) > 0);
#pragma omp parallel if (*a.m(n) > 0)
  ;
  (void)(*a.m(n) > 0);
#pragma acc parallel if (*a.m(n) > 0)
  ;
  (void)(a.m(x) > 0);
#pragma omp parallel if (a.m(x) > 0)
  ;
  (void)(a.m(x) > 0);
#pragma acc parallel if (a.m(x) > 0)
  ;
  (void)(c.k(n) > 0);
#pragma omp parallel if (c.k(n) > 0)
  ;
  (void)(c.k(n) > 0);
#pragma acc parallel if (c.k(n) > 0)
  ;
  (void)(*a.s(n) > 0);
#pragma omp parallel if (*a.s(n) > 0)
  ;
  (void)(*a.s(n) > 0);
#pragma acc parallel if (*a.s(n) > 0)
  ;
  (void)(*of(e, n) > 0);
#pragma omp parallel if (*of(e, n) > 0)
  ;
  (void)(*of(e, n) > 0);
#pragma acc parallel if (*of(e, n) > 0)
  ;
  {
    long h(int, int = 5);
    int h(double);
    (void)(h(n) > 0);
#pragma omp parallel if (h(n) > 0)
    ;
    (void)(h(n) > 0);
#pragma acc parallel if (h(n) > 0)
    ;
    {
      long h(int, int);
      int h(double);
      (void)(h(n) > 0);
#pragma omp parallel if (h(n) > 0)
      ;
      (void)(h(n) > 0);
#pragma acc parallel if (h(n) > 0)
      ;
      (void)(h(n, n) > 0);
#pragma omp parallel if (h(n, n) > 0)
      ;
      (void)(h(n, n) > 0);
#pragma acc parallel if (h(n, n) > 0)
      ;
    }
  }
  {
    using M::g;
    (void)(*g(n) > 0);
#pragma omp parallel if (*g(n) > 0)
    ;
    (void)(*g(n) > 0);
#pragma acc parallel if (*g(n) > 0)
    ;
  }
  return 0;
}
long late(int, int = 1);
int *A::k(int, int = 7) const { return nullptr; }
int more(int n, const A &c) {
  (void)(late(n) > 0);
#pragma omp parallel if (late(n) > 0)
  ;
  (void)(late(n) > 0);
#pragma acc parallel if (late(n) > 0)
  ;
  (void)(*c.k(n) > 0);
#pragma omp parallel if (*c.k(n) > 0)
  ;
  (void)(*c.k(n) > 0);
#pragma acc parallel if (*c.k(n) > 0)
  ;
  return 0;
}
} // namespace defaults

namespace constructors {
template <typename T> struct Num {
  Num(T, int = 0);
  T get();
};
struct Late {
  Late(int, int);
  int v;
};
struct Two {
  Two(int, int = 2);
};
struct Pack {
  template <typename... R> Pack(R...);
};
Late::Late(int a, int = 4) { v = a; }
int a(Num<int>);
long a(const char *);
int b(Late);
long b(const char *);
int c(Two);
long c(const char *);
int d(int, Two = 3);
long d(const char *, int);
int run(int n, double x) {
  (void)(a(n) > 0);
#pragma omp parallel if (a(n) > 0)
  ;
  (void)(a(n) > 0);
#pragma acc parallel if (a(n) > 0)
  ;
  (void)(b(n) > 0);
#pragma omp parallel if (b(n) > 0)
  ;
  (void)(b(n) > 0);
#pragma acc parallel if (b(n) > 0)
  ;
  (void)(c(n) > 0);
#pragma omp parallel if (c(n) > 0)
  ;
  (void)(c(n) > 0);
#pragma acc parallel if (c(n) > 0)
  ;
  (void)(c(x) > 0);
#pragma omp parallel if (c(x) > 0)
  ;
  (void)(c(x) > 0);
#pragma acc parallel if (c(x) > 0)
  ;
  (void)(d(n) > 0);
#pragma omp parallel if (d(n) > 0)
  ;
  (void)(d(n) > 0);
#pragma acc parallel if (d(n) > 0)
  ;
  (void)(d(n, n) > 0);
#pragma omp parallel if (d(n, n) > 0)
  ;
  (void)(d(n, n) > 0);
#pragma acc parallel if (d(n, n) > 0)
  ;
  return 0;
}
} // namespace constructors

// All kinds of parameters
namespace parameters {
struct Base {
  int same(int);
  long same(double);
  virtual int virt(int);
  int virt(double);
  int ref() &;
  long ref() &&;
  long ref() const &;
};
struct Derived : Base {
  using Base::same;
  long same(int);
  int virt(int) override;
  using Base::virt;
};
struct Other {
  operator int() const;
  operator Base() const;
};
struct Hidden : Base {
  long same(long);
};
enum Fixed : unsigned char { one = 1 };
enum Plain { two };
enum class Scoped { three };
int e(int);
long e(unsigned char);
int e2(Plain);
long e2(int);
int e3(Scoped);
long e3(int);
int del(int);
long del(double) = delete;
int ptr(void *);
long ptr(const void *);
int ptr(const char *);
int bp(Base *);
long bp(void *);
int bp(bool);
int dp(Base *);
long dp(Derived *);
int ref(int &);
long ref(const int &);
int ref(int &&);
int arr(const int (&)[3]);
long arr(const int *);
int arr2(const int *);
long arr2(int *);
int fp(int (*)(int));
long fp(long (*)(long));
int sh(short);
int sh(int);
long sh(long);
int bo(bool);
long bo(int);
int nul(int *);
long nul(int);
int np(int *);
long np(const char *);
int st(const char *);
long st(bool);
int st(void *);
int dbl(float);
long dbl(double);
int dbl2(float, double);
long dbl2(double, float);
int dbl2(int, int);
int cv(volatile int &);
long cv(const volatile int &);
int base(Base);
long base(int);
int base2(const Base &);
long base2(...);
int uns(unsigned);
long uns(long long);
int chr(char);
long chr(int);
int chr(signed char);
long chr(unsigned char);
int func(int);
int two_args(int, long);
int two_args(long, long);
Base make();
int &lref();
const int cval();
struct Call {
  int operator()(int);
  long operator()(double) const;
  int operator()(int, int);
};
struct Index {
  int operator[](int);
  long operator[](const char *);
};
int run(int n, double x, Derived d, const Derived c, Hidden h, Base b,
        const Base k, Other o, Fixed f, Plain p, Scoped s, char *str,
        const char *cs, int *q, const int *cq, int list[3], long l, short sx,
        float fl, volatile int vi, const volatile int cvi, bool t, unsigned u,
        char ch, unsigned char uc, Call call, const Call ccall, Index index) {
  int three[3] = {};
  const int cthree[3] = {};
  (void)(d.same(n) > 0);
#pragma omp parallel if (d.same(n) > 0)
  ;
  (void)(d.same(n) > 0);
#pragma acc parallel if (d.same(n) > 0)
  ;
  (void)(d.same(x) > 0);
#pragma omp parallel if (d.same(x) > 0)
  ;
  (void)(d.same(x) > 0);
#pragma acc parallel if (d.same(x) > 0)
  ;
  (void)(h.same(n) > 0);
#pragma omp parallel if (h.same(n) > 0)
  ;
  (void)(h.same(n) > 0);
#pragma acc parallel if (h.same(n) > 0)
  ;
  (void)(d.virt(n) > 0);
#pragma omp parallel if (d.virt(n) > 0)
  ;
  (void)(d.virt(n) > 0);
#pragma acc parallel if (d.virt(n) > 0)
  ;
  (void)(d.virt(x) > 0);
#pragma omp parallel if (d.virt(x) > 0)
  ;
  (void)(d.virt(x) > 0);
#pragma acc parallel if (d.virt(x) > 0)
  ;
  (void)(b.ref() > 0);
#pragma omp parallel if (b.ref() > 0)
  ;
  (void)(b.ref() > 0);
#pragma acc parallel if (b.ref() > 0)
  ;
  (void)(k.ref() > 0);
#pragma omp parallel if (k.ref() > 0)
  ;
  (void)(k.ref() > 0);
#pragma acc parallel if (k.ref() > 0)
  ;
  (void)(make().ref() > 0);
#pragma omp parallel if (make().ref() > 0)
  ;
  (void)(make().ref() > 0);
#pragma acc parallel if (make().ref() > 0)
  ;
  (void)(e(one) > 0);
#pragma omp parallel if (e(one) > 0)
  ;
  (void)(e(one) > 0);
#pragma acc parallel if (e(one) > 0)
  ;
  (void)(e(f) > 0);
#pragma omp parallel if (e(f) > 0)
  ;
  (void)(e(f) > 0);
#pragma acc parallel if (e(f) > 0)
  ;
  (void)(e2(p) > 0);
#pragma omp parallel if (e2(p) > 0)
  ;
  (void)(e2(p) > 0);
#pragma acc parallel if (e2(p) > 0)
  ;
  (void)(e2(two) > 0);
#pragma omp parallel if (e2(two) > 0)
  ;
  (void)(e2(two) > 0);
#pragma acc parallel if (e2(two) > 0)
  ;
  (void)(e3(s) > 0);
#pragma omp parallel if (e3(s) > 0)
  ;
  (void)(e3(s) > 0);
#pragma acc parallel if (e3(s) > 0)
  ;
  (void)(del(n) > 0);
#pragma omp parallel if (del(n) > 0)
  ;
  (void)(del(n) > 0);
#pragma acc parallel if (del(n) > 0)
  ;
  (void)(ptr(q) > 0);
#pragma omp parallel if (ptr(q) > 0)
  ;
  (void)(ptr(q) > 0);
#pragma acc parallel if (ptr(q) > 0)
  ;
  (void)(ptr(cq) > 0);
#pragma omp parallel if (ptr(cq) > 0)
  ;
  (void)(ptr(cq) > 0);
#pragma acc parallel if (ptr(cq) > 0)
  ;
  (void)(ptr(str) > 0);
#pragma omp parallel if (ptr(str) > 0)
  ;
  (void)(ptr(str) > 0);
#pragma acc parallel if (ptr(str) > 0)
  ;
  (void)(bp(&d) > 0);
#pragma omp parallel if (bp(&d) > 0)
  ;
  (void)(bp(&d) > 0);
#pragma acc parallel if (bp(&d) > 0)
  ;
  (void)(bp(q) > 0);
#pragma omp parallel if (bp(q) > 0)
  ;
  (void)(bp(q) > 0);
#pragma acc parallel if (bp(q) > 0)
  ;
  (void)(dp(&d) > 0);
#pragma omp parallel if (dp(&d) > 0)
  ;
  (void)(dp(&d) > 0);
#pragma acc parallel if (dp(&d) > 0)
  ;
  (void)(dp(&b) > 0);
#pragma omp parallel if (dp(&b) > 0)
  ;
  (void)(dp(&b) > 0);
#pragma acc parallel if (dp(&b) > 0)
  ;
  (void)(ref(n) > 0);
#pragma omp parallel if (ref(n) > 0)
  ;
  (void)(ref(n) > 0);
#pragma acc parallel if (ref(n) > 0)
  ;
  (void)(ref(3) > 0);
#pragma omp parallel if (ref(3) > 0)
  ;
  (void)(ref(3) > 0);
#pragma acc parallel if (ref(3) > 0)
  ;
  (void)(ref(lref()) > 0);
#pragma omp parallel if (ref(lref()) > 0)
  ;
  (void)(ref(lref()) > 0);
#pragma acc parallel if (ref(lref()) > 0)
  ;
  (void)(ref(*cq) > 0);
#pragma omp parallel if (ref(*cq) > 0)
  ;
  (void)(ref(*cq) > 0);
#pragma acc parallel if (ref(*cq) > 0)
  ;
  (void)(ref(n + 1) > 0);
#pragma omp parallel if (ref(n + 1) > 0)
  ;
  (void)(ref(n + 1) > 0);
#pragma acc parallel if (ref(n + 1) > 0)
  ;
  (void)(arr2(q) > 0);
#pragma omp parallel if (arr2(q) > 0)
  ;
  (void)(arr2(q) > 0);
#pragma acc parallel if (arr2(q) > 0)
  ;
  (void)(arr2(cq) > 0);
#pragma omp parallel if (arr2(cq) > 0)
  ;
  (void)(arr2(cq) > 0);
#pragma acc parallel if (arr2(cq) > 0)
  ;
  (void)(arr2(three) > 0);
#pragma omp parallel if (arr2(three) > 0)
  ;
  (void)(arr2(three) > 0);
#pragma acc parallel if (arr2(three) > 0)
  ;
  (void)(fp(func) > 0);
#pragma omp parallel if (fp(func) > 0)
  ;
  (void)(fp(func) > 0);
#pragma acc parallel if (fp(func) > 0)
  ;
  (void)(fp(&func) > 0);
#pragma omp parallel if (fp(&func) > 0)
  ;
  (void)(fp(&func) > 0);
#pragma acc parallel if (fp(&func) > 0)
  ;
  (void)(sh(sx) > 0);
#pragma omp parallel if (sh(sx) > 0)
  ;
  (void)(sh(sx) > 0);
#pragma acc parallel if (sh(sx) > 0)
  ;
  (void)(sh(ch) > 0);
#pragma omp parallel if (sh(ch) > 0)
  ;
  (void)(sh(ch) > 0);
#pragma acc parallel if (sh(ch) > 0)
  ;
  (void)(sh(l) > 0);
#pragma omp parallel if (sh(l) > 0)
  ;
  (void)(sh(l) > 0);
#pragma acc parallel if (sh(l) > 0)
  ;
  (void)(sh(t) > 0);
#pragma omp parallel if (sh(t) > 0)
  ;
  (void)(sh(t) > 0);
#pragma acc parallel if (sh(t) > 0)
  ;
  (void)(bo(t) > 0);
#pragma omp parallel if (bo(t) > 0)
  ;
  (void)(bo(t) > 0);
#pragma acc parallel if (bo(t) > 0)
  ;
  (void)(bo(ch) > 0);
#pragma omp parallel if (bo(ch) > 0)
  ;
  (void)(bo(ch) > 0);
#pragma acc parallel if (bo(ch) > 0)
  ;
  (void)(nul(0) > 0);
#pragma omp parallel if (nul(0) > 0)
  ;
  (void)(nul(0) > 0);
#pragma acc parallel if (nul(0) > 0)
  ;
  (void)(nul(q) > 0);
#pragma omp parallel if (nul(q) > 0)
  ;
  (void)(nul(q) > 0);
#pragma acc parallel if (nul(q) > 0)
  ;
  (void)(nul(nullptr) > 0);
#pragma omp parallel if (nul(nullptr) > 0)
  ;
  (void)(nul(nullptr) > 0);
#pragma acc parallel if (nul(nullptr) > 0)
  ;
  (void)(st("x") > 0);
#pragma omp parallel if (st("x") > 0)
  ;
  (void)(st("x") > 0);
#pragma acc parallel if (st("x") > 0)
  ;
  (void)(st(str) > 0);
#pragma omp parallel if (st(str) > 0)
  ;
  (void)(st(str) > 0);
#pragma acc parallel if (st(str) > 0)
  ;
  (void)(st(q) > 0);
#pragma omp parallel if (st(q) > 0)
  ;
  (void)(st(q) > 0);
#pragma acc parallel if (st(q) > 0)
  ;
  (void)(dbl(fl) > 0);
#pragma omp parallel if (dbl(fl) > 0)
  ;
  (void)(dbl(fl) > 0);
#pragma acc parallel if (dbl(fl) > 0)
  ;
  (void)(dbl(x) > 0);
#pragma omp parallel if (dbl(x) > 0)
  ;
  (void)(dbl(x) > 0);
#pragma acc parallel if (dbl(x) > 0)
  ;
  (void)(dbl(2.5f) > 0);
#pragma omp parallel if (dbl(2.5f) > 0)
  ;
  (void)(dbl(2.5f) > 0);
#pragma acc parallel if (dbl(2.5f) > 0)
  ;
  (void)(dbl2(fl, x) > 0);
#pragma omp parallel if (dbl2(fl, x) > 0)
  ;
  (void)(dbl2(fl, x) > 0);
#pragma acc parallel if (dbl2(fl, x) > 0)
  ;
  (void)(dbl2(n, n) > 0);
#pragma omp parallel if (dbl2(n, n) > 0)
  ;
  (void)(dbl2(n, n) > 0);
#pragma acc parallel if (dbl2(n, n) > 0)
  ;
  (void)(cv(vi) > 0);
#pragma omp parallel if (cv(vi) > 0)
  ;
  (void)(cv(vi) > 0);
#pragma acc parallel if (cv(vi) > 0)
  ;
  (void)(cv(cvi) > 0);
#pragma omp parallel if (cv(cvi) > 0)
  ;
  (void)(cv(cvi) > 0);
#pragma acc parallel if (cv(cvi) > 0)
  ;
  (void)(base(b) > 0);
#pragma omp parallel if (base(b) > 0)
  ;
  (void)(base(b) > 0);
#pragma acc parallel if (base(b) > 0)
  ;
  (void)(base(d) > 0);
#pragma omp parallel if (base(d) > 0)
  ;
  (void)(base(d) > 0);
#pragma acc parallel if (base(d) > 0)
  ;
  (void)(base(n) > 0);
#pragma omp parallel if (base(n) > 0)
  ;
  (void)(base(n) > 0);
#pragma acc parallel if (base(n) > 0)
  ;
  (void)(base2(d) > 0);
#pragma omp parallel if (base2(d) > 0)
  ;
  (void)(base2(d) > 0);
#pragma acc parallel if (base2(d) > 0)
  ;
  (void)(base2(n) > 0);
#pragma omp parallel if (base2(n) > 0)
  ;
  (void)(base2(n) > 0);
#pragma acc parallel if (base2(n) > 0)
  ;
  (void)(uns(u) > 0);
#pragma omp parallel if (uns(u) > 0)
  ;
  (void)(uns(u) > 0);
#pragma acc parallel if (uns(u) > 0)
  ;
  (void)(chr(ch) > 0);
#pragma omp parallel if (chr(ch) > 0)
  ;
  (void)(chr(ch) > 0);
#pragma acc parallel if (chr(ch) > 0)
  ;
  (void)(chr(uc) > 0);
#pragma omp parallel if (chr(uc) > 0)
  ;
  (void)(chr(uc) > 0);
#pragma acc parallel if (chr(uc) > 0)
  ;
  (void)(chr('a') > 0);
#pragma omp parallel if (chr('a') > 0)
  ;
  (void)(chr('a') > 0);
#pragma acc parallel if (chr('a') > 0)
  ;
  (void)(chr(n) > 0);
#pragma omp parallel if (chr(n) > 0)
  ;
  (void)(chr(n) > 0);
#pragma acc parallel if (chr(n) > 0)
  ;
  (void)(two_args(n, l) > 0);
#pragma omp parallel if (two_args(n, l) > 0)
  ;
  (void)(two_args(n, l) > 0);
#pragma acc parallel if (two_args(n, l) > 0)
  ;
  (void)(two_args(l, n) > 0);
#pragma omp parallel if (two_args(l, n) > 0)
  ;
  (void)(two_args(l, n) > 0);
#pragma acc parallel if (two_args(l, n) > 0)
  ;
  (void)(ccall(n) > 0);
#pragma omp parallel if (ccall(n) > 0)
  ;
  (void)(ccall(n) > 0);
#pragma acc parallel if (ccall(n) > 0)
  ;
  (void)(call(n, n) > 0);
#pragma omp parallel if (call(n, n) > 0)
  ;
  (void)(call(n, n) > 0);
#pragma acc parallel if (call(n, n) > 0)
  ;
  (void)(index[n] > 0);
#pragma omp parallel if (index[n] > 0)
  ;
  (void)(index[n] > 0);
#pragma acc parallel if (index[n] > 0)
  ;
  (void)(index["x"] > 0);
#pragma omp parallel if (index["x"] > 0)
  ;
  (void)(index["x"] > 0);
#pragma acc parallel if (index["x"] > 0)
  ;
  return 0;
}
} // namespace parameters
