struct Base {};
struct Derived : Base {};
enum Shade { dark, light };
using Predicate = int (*)(long);
using Function = double(int);
extern Function scale;
extern Predicate matches;

void conditionalExpressions(bool flag, int *pointer, const int *constant,
                            volatile int *changing, void *address, Base *base,
                            const Derived *derived, short small, Shade shade) {
  int array[4];
  int *const fixed = array;
  (void)(flag ? pointer : 0);
#pragma omp parallel if(flag ? pointer : 0)
  ;
  (void)(flag ? pointer : 0);
#pragma acc parallel if(flag ? pointer : 0)
  ;
  (void)(flag ? 0 : constant);
#pragma omp parallel if(flag ? 0 : constant)
  ;
  (void)(flag ? 0 : constant);
#pragma acc parallel if(flag ? 0 : constant)
  ;
  (void)(flag ? pointer : constant);
#pragma omp parallel if(flag ? pointer : constant)
  ;
  (void)(flag ? pointer : constant);
#pragma acc parallel if(flag ? pointer : constant)
  ;
  (void)(flag ? changing : constant);
#pragma omp parallel if(flag ? changing : constant)
  ;
  (void)(flag ? changing : constant);
#pragma acc parallel if(flag ? changing : constant)
  ;
  (void)(flag ? address : constant);
#pragma omp parallel if(flag ? address : constant)
  ;
  (void)(flag ? address : constant);
#pragma acc parallel if(flag ? address : constant)
  ;
  (void)(flag ? array : pointer);
#pragma omp parallel if(flag ? array : pointer)
  ;
  (void)(flag ? array : pointer);
#pragma acc parallel if(flag ? array : pointer)
  ;
  (void)(flag ? fixed : pointer);
#pragma omp parallel if(flag ? fixed : pointer)
  ;
  (void)(flag ? fixed : pointer);
#pragma acc parallel if(flag ? fixed : pointer)
  ;
  (void)(flag ? array : 0);
#pragma omp parallel if(flag ? array : 0)
  ;
  (void)(flag ? array : 0);
#pragma acc parallel if(flag ? array : 0)
  ;
  (void)(flag ? base : derived);
#pragma omp parallel if(flag ? base : derived)
  ;
  (void)(flag ? base : derived);
#pragma acc parallel if(flag ? base : derived)
  ;
  (void)(flag ? derived : base);
#pragma omp parallel if(flag ? derived : base)
  ;
  (void)(flag ? derived : base);
#pragma acc parallel if(flag ? derived : base)
  ;
  (void)(flag ? matches : 0);
#pragma omp parallel if(flag ? matches : 0)
  ;
  (void)(flag ? matches : 0);
#pragma acc parallel if(flag ? matches : 0)
  ;
  (void)(flag ? shade : light);
#pragma omp parallel if(flag ? shade : light)
  ;
  (void)(flag ? shade : light);
#pragma acc parallel if(flag ? shade : light)
  ;
  (void)(flag ? small : small);
#pragma omp parallel if(flag ? small : small)
  ;
  (void)(flag ? small : small);
#pragma acc parallel if(flag ? small : small)
  ;
  (void)(flag ? small : 1);
#pragma omp parallel if(flag ? small : 1)
  ;
  (void)(flag ? small : 1);
#pragma acc parallel if(flag ? small : 1)
  ;
  (void)(flag ? 1 : scale(small));
#pragma omp parallel if(flag ? 1 : scale(small))
  ;
  (void)(flag ? 1 : scale(small));
#pragma acc parallel if(flag ? 1 : scale(small))
  ;
}

void calls(Predicate predicate, Predicate *table, int number) {
  Predicate &reference = predicate;
  (void)(predicate(number));
#pragma omp parallel if(predicate(number))
  ;
  (void)(predicate(number));
#pragma acc parallel if(predicate(number))
  ;
  (void)(reference(number));
#pragma omp parallel if(reference(number))
  ;
  (void)(reference(number));
#pragma acc parallel if(reference(number))
  ;
  (void)(matches(1));
#pragma omp parallel if(matches(1))
  ;
  (void)(matches(1));
#pragma acc parallel if(matches(1))
  ;
  (void)(scale(number));
#pragma omp parallel if(scale(number))
  ;
  (void)(scale(number));
#pragma acc parallel if(scale(number))
  ;
  (void)(table[number](2));
#pragma omp parallel if(table[number](2))
  ;
  (void)(table[number](2));
#pragma acc parallel if(table[number](2))
  ;
  (void)((*predicate)(3));
#pragma omp parallel if((*predicate)(3))
  ;
  (void)((*predicate)(3));
#pragma acc parallel if((*predicate)(3))
  ;
}

int ready();
void functionNames(bool flag) {
  (void)(ready && flag);
#pragma omp parallel if(ready && flag)
  ;
  (void)(ready && flag);
#pragma acc parallel if(ready && flag)
  ;
  (void)(!ready);
#pragma omp parallel if(!ready)
  ;
  (void)(!ready);
#pragma acc parallel if(!ready)
  ;
  (void)(flag ? ready : 0);
#pragma omp parallel if(flag ? ready : 0)
  ;
  (void)(flag ? ready : 0);
#pragma acc parallel if(flag ? ready : 0)
  ;
  (void)((*ready)());
#pragma omp parallel if((*ready)())
  ;
  (void)((*ready)());
#pragma acc parallel if((*ready)())
  ;
  (void)(+ready);
#pragma omp parallel if(+ready)
  ;
  (void)(+ready);
#pragma acc parallel if(+ready)
  ;
}

void subscripts(int *pointer, int number) {
  const double array[4] = {0, 1, 2, 3};
  (void)(array[number]);
#pragma omp parallel if(array[number])
  ;
  (void)(array[number]);
#pragma acc parallel if(array[number])
  ;
  (void)(number[array]);
#pragma omp parallel if(number[array])
  ;
  (void)(number[array]);
#pragma acc parallel if(number[array])
  ;
  (void)(number[pointer] + 1);
#pragma omp parallel if(number[pointer] + 1)
  ;
  (void)(number[pointer] + 1);
#pragma acc parallel if(number[pointer] + 1)
  ;
  (void)(+pointer);
#pragma omp parallel if(+pointer)
  ;
  (void)(+pointer);
#pragma acc parallel if(+pointer)
  ;
  (void)(+array);
#pragma omp parallel if(+array)
  ;
  (void)(+array);
#pragma acc parallel if(+array)
  ;
}

enum class Level : short { low, high };
void scopedEnumerations(const Level level, bool flag) {
  (void)(level == Level::low);
#pragma omp parallel if(level == Level::low)
  ;
  (void)(level == Level::low);
#pragma acc parallel if(level == Level::low)
  ;
  (void)((flag ? level : Level::high) != level);
#pragma omp parallel if((flag ? level : Level::high) != level)
  ;
  (void)((flag ? level : Level::high) != level);
#pragma acc parallel if((flag ? level : Level::high) != level)
  ;
  (void)(flag ? Level::low : level);
#pragma omp parallel if(flag ? Level::low : level)
  ;
  (void)(flag ? Level::low : level);
#pragma acc parallel if(flag ? Level::low : level)
  ;
}

struct Functor {
  double operator()(int) const;
};
struct Inherited : Functor {};
void functionObjects(const Functor &functor, Inherited inherited, int number) {
  auto lambda = [](long value) { return value; };
  (void)(functor(number));
#pragma omp parallel if(functor(number))
  ;
  (void)(functor(number));
#pragma acc parallel if(functor(number))
  ;
  (void)(inherited(1) > 0);
#pragma omp parallel if(inherited(1) > 0)
  ;
  (void)(inherited(1) > 0);
#pragma acc parallel if(inherited(1) > 0)
  ;
  (void)(lambda(number));
#pragma omp parallel if(lambda(number))
  ;
  (void)(lambda(number));
#pragma acc parallel if(lambda(number))
  ;
}

typedef int Numbers[3];
struct Part {
  struct {
    int deep;
  } inner;
  int value, list[2];
  Numbers numbers;
  volatile int changing;
  mutable int hidden;
  int &reference;
  static int shared;
};
void members(Part &part, const Part &constant, const volatile Part *both,
             volatile Part parts[2]) {
  (void)(&part.value);
#pragma omp parallel if(&part.value)
  ;
  (void)(&part.value);
#pragma acc parallel if(&part.value)
  ;
  (void)(&constant.value);
#pragma omp parallel if(&constant.value)
  ;
  (void)(&constant.value);
#pragma acc parallel if(&constant.value)
  ;
  (void)(&constant.inner.deep);
#pragma omp parallel if(&constant.inner.deep)
  ;
  (void)(&constant.inner.deep);
#pragma acc parallel if(&constant.inner.deep)
  ;
  (void)(&constant.list);
#pragma omp parallel if(&constant.list)
  ;
  (void)(&constant.list);
#pragma acc parallel if(&constant.list)
  ;
  (void)(&constant.list[1]);
#pragma omp parallel if(&constant.list[1])
  ;
  (void)(&constant.list[1]);
#pragma acc parallel if(&constant.list[1])
  ;
  (void)(&constant.numbers);
#pragma omp parallel if(&constant.numbers)
  ;
  (void)(&constant.numbers);
#pragma acc parallel if(&constant.numbers)
  ;
  (void)(&constant.changing);
#pragma omp parallel if(&constant.changing)
  ;
  (void)(&constant.changing);
#pragma acc parallel if(&constant.changing)
  ;
  (void)(&constant.hidden);
#pragma omp parallel if(&constant.hidden)
  ;
  (void)(&constant.hidden);
#pragma acc parallel if(&constant.hidden)
  ;
  (void)(&constant.reference);
#pragma omp parallel if(&constant.reference)
  ;
  (void)(&constant.reference);
#pragma acc parallel if(&constant.reference)
  ;
  (void)(&constant.shared);
#pragma omp parallel if(&constant.shared)
  ;
  (void)(&constant.shared);
#pragma acc parallel if(&constant.shared)
  ;
  (void)(&both->value);
#pragma omp parallel if(&both->value)
  ;
  (void)(&both->value);
#pragma acc parallel if(&both->value)
  ;
  (void)(&both->list[1]);
#pragma omp parallel if(&both->list[1])
  ;
  (void)(&both->list[1]);
#pragma acc parallel if(&both->list[1])
  ;
  (void)(&parts[1].value);
#pragma omp parallel if(&parts[1].value)
  ;
  (void)(&parts[1].value);
#pragma acc parallel if(&parts[1].value)
  ;
}

struct Flag {
  explicit operator bool() const;
};
struct Named : Flag {};
struct Handle {
  operator int *() const;
};
void conditions(Flag flag, const Named &named, Handle handle, bool other,
                int *pointer) {
  (void)(!flag);
#pragma omp parallel if(!flag)
  ;
  (void)(!flag);
#pragma acc parallel if(!flag)
  ;
  (void)(!named);
#pragma omp parallel if(!named)
  ;
  (void)(!named);
#pragma acc parallel if(!named)
  ;
  (void)(!handle);
#pragma omp parallel if(!handle)
  ;
  (void)(!handle);
#pragma acc parallel if(!handle)
  ;
  (void)(flag && other);
#pragma omp parallel if(flag && other)
  ;
  (void)(flag && other);
#pragma acc parallel if(flag && other)
  ;
  (void)(other || named);
#pragma omp parallel if(other || named)
  ;
  (void)(other || named);
#pragma acc parallel if(other || named)
  ;
  (void)(handle && flag);
#pragma omp parallel if(handle && flag)
  ;
  (void)(handle && flag);
#pragma acc parallel if(handle && flag)
  ;
  (void)(flag ? 1 : 2L);
#pragma omp parallel if(flag ? 1 : 2L)
  ;
  (void)(flag ? 1 : 2L);
#pragma acc parallel if(flag ? 1 : 2L)
  ;
  (void)(named ? pointer : 0);
#pragma omp parallel if(named ? pointer : 0)
  ;
  (void)(named ? pointer : 0);
#pragma acc parallel if(named ? pointer : 0)
  ;
  (void)(handle ? other : other);
#pragma omp parallel if(handle ? other : other)
  ;
  (void)(handle ? other : other);
#pragma acc parallel if(handle ? other : other)
  ;
}

void choices(bool flag, const int constant, int number, volatile int changing,
             int *pointer, int *const fixed, Flag object, const Flag &named) {
  (void)(&(flag ? constant : number));
#pragma omp parallel if(&(flag ? constant : number))
  ;
  (void)(&(flag ? constant : number));
#pragma acc parallel if(&(flag ? constant : number))
  ;
  (void)(&(flag ? number : changing));
#pragma omp parallel if(&(flag ? number : changing))
  ;
  (void)(&(flag ? number : changing));
#pragma acc parallel if(&(flag ? number : changing))
  ;
  (void)(flag ? constant : changing);
#pragma omp parallel if(flag ? constant : changing)
  ;
  (void)(flag ? constant : changing);
#pragma acc parallel if(flag ? constant : changing)
  ;
  (void)(&(flag ? fixed : pointer));
#pragma omp parallel if(&(flag ? fixed : pointer))
  ;
  (void)(&(flag ? fixed : pointer));
#pragma acc parallel if(&(flag ? fixed : pointer))
  ;
  (void)(&(flag ? object : named));
#pragma omp parallel if(&(flag ? object : named))
  ;
  (void)(&(flag ? object : named));
#pragma acc parallel if(&(flag ? object : named))
  ;
  (void)(flag ? constant : 2);
#pragma omp parallel if(flag ? constant : 2)
  ;
  (void)(flag ? constant : 2);
#pragma acc parallel if(flag ? constant : 2)
  ;
  (void)(flag ? fixed : pointer + 1);
#pragma omp parallel if(flag ? fixed : pointer + 1)
  ;
  (void)(flag ? fixed : pointer + 1);
#pragma acc parallel if(flag ? fixed : pointer + 1)
  ;
}

void null_pointers(decltype(nullptr) null, bool flag, int *pointer) {
  (void)(!null);
#pragma omp parallel if(!null)
  ;
  (void)(!null);
#pragma acc parallel if(!null)
  ;
  (void)(null && flag);
#pragma omp parallel if(null && flag)
  ;
  (void)(null && flag);
#pragma acc parallel if(null && flag)
  ;
  (void)(null ? 1 : 2);
#pragma omp parallel if(null ? 1 : 2)
  ;
  (void)(null ? 1 : 2);
#pragma acc parallel if(null ? 1 : 2)
  ;
  (void)(pointer == null);
#pragma omp parallel if(pointer == null)
  ;
  (void)(pointer == null);
#pragma acc parallel if(pointer == null)
  ;
  (void)(flag ? pointer : null);
#pragma omp parallel if(flag ? pointer : null)
  ;
  (void)(flag ? pointer : null);
#pragma acc parallel if(flag ? pointer : null)
  ;
}

struct Shape {
  int size;
  const long fixed;
  static int count;
  union {
    int one, two;
  };
  int area(int) const;
  static int all(int);
};
struct Square : Shape {
  int side;
};
int Shape::*choose(int);
void memberPointers(bool flag, int Shape::*size, int Square::*side,
                    int (Shape::*area)(int) const) {
  (void)(&Shape::size);
#pragma omp parallel if(&Shape::size)
  ;
  (void)(&Shape::size);
#pragma acc parallel if(&Shape::size)
  ;
  (void)(&Shape::fixed);
#pragma omp parallel if(&Shape::fixed)
  ;
  (void)(&Shape::fixed);
#pragma acc parallel if(&Shape::fixed)
  ;
  (void)(&Shape::count);
#pragma omp parallel if(&Shape::count)
  ;
  (void)(&Shape::count);
#pragma acc parallel if(&Shape::count)
  ;
  (void)(&Shape::area);
#pragma omp parallel if(&Shape::area)
  ;
  (void)(&Shape::area);
#pragma acc parallel if(&Shape::area)
  ;
  (void)(&Shape::all);
#pragma omp parallel if(&Shape::all)
  ;
  (void)(&Shape::all);
#pragma acc parallel if(&Shape::all)
  ;
  (void)(&Square::side);
#pragma omp parallel if(&Square::side)
  ;
  (void)(&Square::side);
#pragma acc parallel if(&Square::side)
  ;
  (void)(&Shape::one);
#pragma omp parallel if(&Shape::one)
  ;
  (void)(&Shape::one);
#pragma acc parallel if(&Shape::one)
  ;
  (void)(!size);
#pragma omp parallel if(!size)
  ;
  (void)(!size);
#pragma acc parallel if(!size)
  ;
  (void)(area && flag);
#pragma omp parallel if(area && flag)
  ;
  (void)(area && flag);
#pragma acc parallel if(area && flag)
  ;
  (void)(side ? 1 : 2);
#pragma omp parallel if(side ? 1 : 2)
  ;
  (void)(side ? 1 : 2);
#pragma acc parallel if(side ? 1 : 2)
  ;
  (void)(size == &Shape::size);
#pragma omp parallel if(size == &Shape::size)
  ;
  (void)(size == &Shape::size);
#pragma acc parallel if(size == &Shape::size)
  ;
  (void)(side != &Shape::size);
#pragma omp parallel if(side != &Shape::size)
  ;
  (void)(side != &Shape::size);
#pragma acc parallel if(side != &Shape::size)
  ;
  (void)(&Shape::area == area);
#pragma omp parallel if(&Shape::area == area)
  ;
  (void)(&Shape::area == area);
#pragma acc parallel if(&Shape::area == area)
  ;
  (void)(area == 0);
#pragma omp parallel if(area == 0)
  ;
  (void)(area == 0);
#pragma acc parallel if(area == 0)
  ;
  (void)(flag ? size : 0);
#pragma omp parallel if(flag ? size : 0)
  ;
  (void)(flag ? size : 0);
#pragma acc parallel if(flag ? size : 0)
  ;
  (void)(flag ? &Shape::size : size);
#pragma omp parallel if(flag ? &Shape::size : size)
  ;
  (void)(flag ? &Shape::size : size);
#pragma acc parallel if(flag ? &Shape::size : size)
  ;
  (void)(flag ? size : side);
#pragma omp parallel if(flag ? size : side)
  ;
  (void)(flag ? size : side);
#pragma acc parallel if(flag ? size : side)
  ;
  (void)(flag ? side : &Shape::size);
#pragma omp parallel if(flag ? side : &Shape::size)
  ;
  (void)(flag ? side : &Shape::size);
#pragma acc parallel if(flag ? side : &Shape::size)
  ;
  (void)(flag ? area : &Shape::area);
#pragma omp parallel if(flag ? area : &Shape::area)
  ;
  (void)(flag ? area : &Shape::area);
#pragma acc parallel if(flag ? area : &Shape::area)
  ;
  (void)(&(flag ? size : size));
#pragma omp parallel if(&(flag ? size : size))
  ;
  (void)(&(flag ? size : size));
#pragma acc parallel if(&(flag ? size : size))
  ;
  (void)(choose(1));
#pragma omp parallel if(choose(1))
  ;
  (void)(choose(1));
#pragma acc parallel if(choose(1))
  ;
}

struct Lengths {
  long operator()(const char (&)[2]) const;
  short operator()(const char (&)[3]) const;
  char operator()(const char (&)[4]) const;
};
void strings(Lengths lengths) {
  (void)("\n");
#pragma omp parallel if("\n")
  ;
  (void)("\n");
#pragma acc parallel if("\n")
  ;
  (void)("\"");
#pragma omp parallel if("\"")
  ;
  (void)("\"");
#pragma acc parallel if("\"")
  ;
  (void)("\\");
#pragma omp parallel if("\\")
  ;
  (void)("\\");
#pragma acc parallel if("\\")
  ;
  (void)("a\tb");
#pragma omp parallel if("a\tb")
  ;
  (void)("a\tb");
#pragma acc parallel if("a\tb")
  ;
  (void)("\101\60");
#pragma omp parallel if("\101\60")
  ;
  (void)("\101\60");
#pragma acc parallel if("\101\60")
  ;
  (void)("\x41\x4a");
#pragma omp parallel if("\x41\x4a")
  ;
  (void)("\x41\x4a");
#pragma acc parallel if("\x41\x4a")
  ;
  (void)("\u00e9");
#pragma omp parallel if("\u00e9")
  ;
  (void)("\u00e9");
#pragma acc parallel if("\u00e9")
  ;
  (void)("\u20ac");
#pragma omp parallel if("\u20ac")
  ;
  (void)("\u20ac");
#pragma acc parallel if("\u20ac")
  ;
  (void)("\0");
#pragma omp parallel if("\0")
  ;
  (void)("\0");
#pragma acc parallel if("\0")
  ;
  (void)(lengths("\n"));
#pragma omp parallel if(lengths("\n"))
  ;
  (void)(lengths("\n"));
#pragma acc parallel if(lengths("\n"))
  ;
  (void)(lengths("\\\""));
#pragma omp parallel if(lengths("\\\""))
  ;
  (void)(lengths("\\\""));
#pragma acc parallel if(lengths("\\\""))
  ;
  (void)(lengths("\1234"));
#pragma omp parallel if(lengths("\1234"))
  ;
  (void)(lengths("\1234"));
#pragma acc parallel if(lengths("\1234"))
  ;
  (void)(lengths("\u00e9"));
#pragma omp parallel if(lengths("\u00e9"))
  ;
  (void)(lengths("\u00e9"));
#pragma acc parallel if(lengths("\u00e9"))
  ;
}
