// Conversions of the operands of built-in operators and of arguments
namespace conversions {
struct Base {
  int value;
  void run();
};
struct Derived : Base {
  int more;
};
struct Last : Derived {};
enum class Level { low, high };

struct Count {
  operator int() const;
};
struct Small {
  operator unsigned char() const;
  explicit operator bool() const;
};
struct More : Count {
  operator int();
};
struct Address {
  operator const Base *() const;
};
struct Alias {
  operator Derived &() const;
};
struct Text {
  Text(const char *);
  Text(int);
  int length;
};
struct Exactly {
  operator Level() const;
};

struct Pointers {
  int operator()(int *) const;
  long operator()(int Derived::*) const;
  short operator()(void (Derived::*)()) const;
};
struct Members {
  int operator()(int Derived::*) const;
  long operator()(int Last::*) const;
  short operator()(const int Derived::*) const;
};
struct Nested {
  int operator()(int *const *) const;
  long operator()(const int *const *) const;
  short operator()(const void *) const;
};
struct Functions {
  int operator()(void (*)()) const;
  long operator()(void (*)() noexcept) const;
  short operator()(void (*)(int)) const;
};
struct Throwing {
  int operator()(void (*)()) const;
  long operator()(void (Derived::*)()) const;
  short operator()(void (Derived::*)() const) const;
};
struct Objects {
  int operator()(Base &) const;
  long operator()(const Base &) const;
};

struct Counter {
  operator int &();
};
struct Both {
  operator int &();
  operator double() const;
};
struct Position {
  operator int *&();
};
struct Assigned {
  int operator=(int);
  int length;
};
struct Exposing : Assigned {
  using Assigned::operator=;
};
struct Added : Assigned {
  using Assigned::operator=;
  char operator=(const Added &);
};

Base makeBase();
Derived makeDerived();

void conditionals(bool flag, Base base, Derived derived, const Base &fixed,
                  const Derived &constant, Last last, Count count, Small small,
                  Address address, Alias alias, Text text, int number,
                  double factor, const char *name, Objects objects) {
  (void)((flag ? derived : base).value);
#pragma omp parallel if((flag ? derived : base).value)
  ;
  (void)((flag ? derived : base).value);
#pragma acc parallel if((flag ? derived : base).value)
  ;
  (void)((flag ? base : derived).value);
#pragma omp parallel if((flag ? base : derived).value)
  ;
  (void)((flag ? base : derived).value);
#pragma acc parallel if((flag ? base : derived).value)
  ;
  (void)((flag ? derived : fixed).value);
#pragma omp parallel if((flag ? derived : fixed).value)
  ;
  (void)((flag ? derived : fixed).value);
#pragma acc parallel if((flag ? derived : fixed).value)
  ;
  (void)((flag ? fixed : last).value);
#pragma omp parallel if((flag ? fixed : last).value)
  ;
  (void)((flag ? fixed : last).value);
#pragma acc parallel if((flag ? fixed : last).value)
  ;
  (void)(&(flag ? derived : base));
#pragma omp parallel if(&(flag ? derived : base))
  ;
  (void)(&(flag ? derived : base));
#pragma acc parallel if(&(flag ? derived : base))
  ;
  (void)(&(flag ? fixed : derived));
#pragma omp parallel if(&(flag ? fixed : derived))
  ;
  (void)(&(flag ? fixed : derived));
#pragma acc parallel if(&(flag ? fixed : derived))
  ;
  (void)((flag ? makeDerived() : base).value);
#pragma omp parallel if((flag ? makeDerived() : base).value)
  ;
  (void)((flag ? makeDerived() : base).value);
#pragma acc parallel if((flag ? makeDerived() : base).value)
  ;
  (void)((flag ? makeBase() : base).value);
#pragma omp parallel if((flag ? makeBase() : base).value)
  ;
  (void)((flag ? makeBase() : base).value);
#pragma acc parallel if((flag ? makeBase() : base).value)
  ;
  (void)((flag ? base : makeDerived()).value);
#pragma omp parallel if((flag ? base : makeDerived()).value)
  ;
  (void)((flag ? base : makeDerived()).value);
#pragma acc parallel if((flag ? base : makeDerived()).value)
  ;
  (void)(objects(flag ? derived : base));
#pragma omp parallel if(objects(flag ? derived : base))
  ;
  (void)(objects(flag ? derived : base));
#pragma acc parallel if(objects(flag ? derived : base))
  ;
  (void)(objects(flag ? last : fixed));
#pragma omp parallel if(objects(flag ? last : fixed))
  ;
  (void)(objects(flag ? last : fixed));
#pragma acc parallel if(objects(flag ? last : fixed))
  ;
  (void)(flag ? count : 1);
#pragma omp parallel if(flag ? count : 1)
  ;
  (void)(flag ? count : 1);
#pragma acc parallel if(flag ? count : 1)
  ;
  (void)(flag ? factor : count);
#pragma omp parallel if(flag ? factor : count)
  ;
  (void)(flag ? factor : count);
#pragma acc parallel if(flag ? factor : count)
  ;
  (void)(flag ? count : count);
#pragma omp parallel if(flag ? count : count)
  ;
  (void)(flag ? count : count);
#pragma acc parallel if(flag ? count : count)
  ;
  (void)(flag ? count : small);
#pragma omp parallel if(flag ? count : small)
  ;
  (void)(flag ? count : small);
#pragma acc parallel if(flag ? count : small)
  ;
  (void)(flag ? address : &base);
#pragma omp parallel if(flag ? address : &base)
  ;
  (void)(flag ? address : &base);
#pragma acc parallel if(flag ? address : &base)
  ;
  (void)(flag ? &derived : address);
#pragma omp parallel if(flag ? &derived : address)
  ;
  (void)(flag ? &derived : address);
#pragma acc parallel if(flag ? &derived : address)
  ;
  (void)((flag ? alias : derived).more);
#pragma omp parallel if((flag ? alias : derived).more)
  ;
  (void)((flag ? alias : derived).more);
#pragma acc parallel if((flag ? alias : derived).more)
  ;
  (void)((flag ? text : 1).length);
#pragma omp parallel if((flag ? text : 1).length)
  ;
  (void)((flag ? text : 1).length);
#pragma acc parallel if((flag ? text : 1).length)
  ;
  (void)((flag ? name : text).length);
#pragma omp parallel if((flag ? name : text).length)
  ;
  (void)((flag ? name : text).length);
#pragma acc parallel if((flag ? name : text).length)
  ;
  (void)((flag ? "text" : text).length);
#pragma omp parallel if((flag ? "text" : text).length)
  ;
  (void)((flag ? "text" : text).length);
#pragma acc parallel if((flag ? "text" : text).length)
  ;
}

void operands(Count count, const Small &small, More more, Address address,
              Exactly exactly, int number, float fraction, long *values,
              Level level) {
  (void)(count + 1);
#pragma omp parallel if(count + 1)
  ;
  (void)(count + 1);
#pragma acc parallel if(count + 1)
  ;
  (void)(count * fraction);
#pragma omp parallel if(count * fraction)
  ;
  (void)(count * fraction);
#pragma acc parallel if(count * fraction)
  ;
  (void)(small + small);
#pragma omp parallel if(small + small)
  ;
  (void)(small + small);
#pragma acc parallel if(small + small)
  ;
  (void)(-small);
#pragma omp parallel if(-small)
  ;
  (void)(-small);
#pragma acc parallel if(-small)
  ;
  (void)(+count);
#pragma omp parallel if(+count)
  ;
  (void)(+count);
#pragma acc parallel if(+count)
  ;
  (void)(~small);
#pragma omp parallel if(~small)
  ;
  (void)(~small);
#pragma acc parallel if(~small)
  ;
  (void)(!small);
#pragma omp parallel if(!small)
  ;
  (void)(!small);
#pragma acc parallel if(!small)
  ;
  (void)(small << count);
#pragma omp parallel if(small << count)
  ;
  (void)(small << count);
#pragma acc parallel if(small << count)
  ;
  (void)(number % count);
#pragma omp parallel if(number % count)
  ;
  (void)(number % count);
#pragma acc parallel if(number % count)
  ;
  (void)(more - number);
#pragma omp parallel if(more - number)
  ;
  (void)(more - number);
#pragma acc parallel if(more - number)
  ;
  (void)(count == 1);
#pragma omp parallel if(count == 1)
  ;
  (void)(count == 1);
#pragma acc parallel if(count == 1)
  ;
  (void)(count < small);
#pragma omp parallel if(count < small)
  ;
  (void)(count < small);
#pragma acc parallel if(count < small)
  ;
  (void)(address == 0);
#pragma omp parallel if(address == 0)
  ;
  (void)(address == 0);
#pragma acc parallel if(address == 0)
  ;
  (void)(*address);
#pragma omp parallel if(*address)
  ;
  (void)(*address);
#pragma acc parallel if(*address)
  ;
  (void)(address + 1);
#pragma omp parallel if(address + 1)
  ;
  (void)(address + 1);
#pragma acc parallel if(address + 1)
  ;
  (void)(address[1].value);
#pragma omp parallel if(address[1].value)
  ;
  (void)(address[1].value);
#pragma acc parallel if(address[1].value)
  ;
  (void)(values[count]);
#pragma omp parallel if(values[count])
  ;
  (void)(values[count]);
#pragma acc parallel if(values[count])
  ;
  (void)(values + count);
#pragma omp parallel if(values + count)
  ;
  (void)(values + count);
#pragma acc parallel if(values + count)
  ;
  (void)(*(values + small));
#pragma omp parallel if(*(values + small))
  ;
  (void)(*(values + small));
#pragma acc parallel if(*(values + small))
  ;
  (void)(exactly == level);
#pragma omp parallel if(exactly == level)
  ;
  (void)(exactly == level);
#pragma acc parallel if(exactly == level)
  ;
  (void)(number += count);
#pragma omp parallel if(number += count)
  ;
  (void)(number += count);
#pragma acc parallel if(number += count)
  ;
  (void)(count && small);
#pragma omp parallel if(count && small)
  ;
  (void)(count && small);
#pragma acc parallel if(count && small)
  ;
}

void arguments(Pointers pointers, Members members, Nested nested,
               int Base::*member, int Derived::*other, const int Base::*fixed,
               void (Base::*function)(), int **addresses,
               const int **constants, int *const *stable, Functions functions,
               Throwing throwing, void (*plain)(), void (*quiet)() noexcept,
               void (*counted)(int), void (Base::*still)() noexcept,
               void (Base::*fixed_function)() const) {
  (void)(pointers(&*addresses[0]));
#pragma omp parallel if(pointers(&*addresses[0]))
  ;
  (void)(pointers(&*addresses[0]));
#pragma acc parallel if(pointers(&*addresses[0]))
  ;
  (void)(pointers(member));
#pragma omp parallel if(pointers(member))
  ;
  (void)(pointers(member));
#pragma acc parallel if(pointers(member))
  ;
  (void)(pointers(function));
#pragma omp parallel if(pointers(function))
  ;
  (void)(pointers(function));
#pragma acc parallel if(pointers(function))
  ;
  (void)(members(member));
#pragma omp parallel if(members(member))
  ;
  (void)(members(member));
#pragma acc parallel if(members(member))
  ;
  (void)(members(other));
#pragma omp parallel if(members(other))
  ;
  (void)(members(other));
#pragma acc parallel if(members(other))
  ;
  (void)(members(fixed));
#pragma omp parallel if(members(fixed))
  ;
  (void)(members(fixed));
#pragma acc parallel if(members(fixed))
  ;
  (void)(nested(addresses));
#pragma omp parallel if(nested(addresses))
  ;
  (void)(nested(addresses));
#pragma acc parallel if(nested(addresses))
  ;
  (void)(nested(constants));
#pragma omp parallel if(nested(constants))
  ;
  (void)(nested(constants));
#pragma acc parallel if(nested(constants))
  ;
  (void)(nested(stable));
#pragma omp parallel if(nested(stable))
  ;
  (void)(nested(stable));
#pragma acc parallel if(nested(stable))
  ;
  (void)(functions(plain));
#pragma omp parallel if(functions(plain))
  ;
  (void)(functions(plain));
#pragma acc parallel if(functions(plain))
  ;
  (void)(functions(quiet));
#pragma omp parallel if(functions(quiet))
  ;
  (void)(functions(quiet));
#pragma acc parallel if(functions(quiet))
  ;
  (void)(functions(counted));
#pragma omp parallel if(functions(counted))
  ;
  (void)(functions(counted));
#pragma acc parallel if(functions(counted))
  ;
  (void)(throwing(quiet));
#pragma omp parallel if(throwing(quiet))
  ;
  (void)(throwing(quiet));
#pragma acc parallel if(throwing(quiet))
  ;
  (void)(throwing(function));
#pragma omp parallel if(throwing(function))
  ;
  (void)(throwing(function));
#pragma acc parallel if(throwing(function))
  ;
  (void)(throwing(still));
#pragma omp parallel if(throwing(still))
  ;
  (void)(throwing(still));
#pragma acc parallel if(throwing(still))
  ;
  (void)(throwing(fixed_function));
#pragma omp parallel if(throwing(fixed_function))
  ;
  (void)(throwing(fixed_function));
#pragma acc parallel if(throwing(fixed_function))
  ;
}

void changes(Counter counter, Both both, Position position, int number) {
  (void)(++counter);
#pragma omp parallel if(++counter)
  ;
  (void)(++counter);
#pragma acc parallel if(++counter)
  ;
  (void)(counter++);
#pragma omp parallel if(counter++)
  ;
  (void)(counter++);
#pragma acc parallel if(counter++)
  ;
  (void)(--counter);
#pragma omp parallel if(--counter)
  ;
  (void)(--counter);
#pragma acc parallel if(--counter)
  ;
  (void)(&++counter);
#pragma omp parallel if(&++counter)
  ;
  (void)(&++counter);
#pragma acc parallel if(&++counter)
  ;
  (void)(counter += 1);
#pragma omp parallel if(counter += 1)
  ;
  (void)(counter += 1);
#pragma acc parallel if(counter += 1)
  ;
  (void)(counter *= 2);
#pragma omp parallel if(counter *= 2)
  ;
  (void)(counter *= 2);
#pragma acc parallel if(counter *= 2)
  ;
  (void)(counter <<= 1);
#pragma omp parallel if(counter <<= 1)
  ;
  (void)(counter <<= 1);
#pragma acc parallel if(counter <<= 1)
  ;
  (void)(number += counter);
#pragma omp parallel if(number += counter)
  ;
  (void)(number += counter);
#pragma acc parallel if(number += counter)
  ;
  (void)(++both);
#pragma omp parallel if(++both)
  ;
  (void)(++both);
#pragma acc parallel if(++both)
  ;
  (void)(both += 1);
#pragma omp parallel if(both += 1)
  ;
  (void)(both += 1);
#pragma acc parallel if(both += 1)
  ;
  (void)(++position);
#pragma omp parallel if(++position)
  ;
  (void)(++position);
#pragma acc parallel if(++position)
  ;
  (void)(*position++);
#pragma omp parallel if(*position++)
  ;
  (void)(*position++);
#pragma acc parallel if(*position++)
  ;
  (void)(position += number);
#pragma omp parallel if(position += number)
  ;
  (void)(position += number);
#pragma acc parallel if(position += number)
  ;
}

void assignments(Exposing exposing, Exposing second, Added added) {
  (void)(exposing = 1);
#pragma omp parallel if(exposing = 1)
  ;
  (void)(exposing = 1);
#pragma acc parallel if(exposing = 1)
  ;
  (void)((exposing = 1) > 0);
#pragma omp parallel if((exposing = 1) > 0)
  ;
  (void)((exposing = 1) > 0);
#pragma acc parallel if((exposing = 1) > 0)
  ;
  (void)((exposing = second).length);
#pragma omp parallel if((exposing = second).length)
  ;
  (void)((exposing = second).length);
#pragma acc parallel if((exposing = second).length)
  ;
  (void)(added = 1);
#pragma omp parallel if(added = 1)
  ;
  (void)(added = 1);
#pragma acc parallel if(added = 1)
  ;
  (void)(added = added);
#pragma omp parallel if(added = added)
  ;
  (void)(added = added);
#pragma acc parallel if(added = added)
  ;
}

struct Zero {
  int operator()(int *) const;
};
struct Nothing {
  int operator()(int Base::*) const;
};
void zeros(Zero zero, Nothing nothing) {
  (void)(zero(0));
#pragma omp parallel if(zero(0))
  ;
  (void)(zero(0));
#pragma acc parallel if(zero(0))
  ;
  (void)(zero(0L));
#pragma omp parallel if(zero(0L))
  ;
  (void)(zero(0L));
#pragma acc parallel if(zero(0L))
  ;
  (void)(zero(0U));
#pragma omp parallel if(zero(0U))
  ;
  (void)(zero(0U));
#pragma acc parallel if(zero(0U))
  ;
  (void)(zero(0ull));
#pragma omp parallel if(zero(0ull))
  ;
  (void)(zero(0ull));
#pragma acc parallel if(zero(0ull))
  ;
  (void)(zero(0x0));
#pragma omp parallel if(zero(0x0))
  ;
  (void)(zero(0x0));
#pragma acc parallel if(zero(0x0))
  ;
  (void)(nothing(0UL));
#pragma omp parallel if(nothing(0UL))
  ;
  (void)(nothing(0UL));
#pragma acc parallel if(nothing(0UL))
  ;
}

struct Callback {
  using Function = int (*)(int);
  operator Function() const;
};
struct Reference {
  using Function = double (&)(double);
  operator Function();
};
struct Several {
  using Integer = int (*)(int);
  using Real = double (*)(double);
  using Pair = long (*)(int, int);
  using Any = char (*)(const char *, ...);
  operator Integer() const;
  operator Real() const;
  operator Pair() const;
  operator Any();
};
struct Callable {
  using Function = int (*)(double);
  operator Function() const;
  char operator()(int number) const;
};
struct Inherited : Callback {
  short operator()(int first, int second);
};

void surrogates(Callback callback, Reference reference, Several several,
                const Several &unchanged, Callable both,
                Inherited inherited, short small, float real, bool flag,
                const char *text) {
  (void)(callback(1));
#pragma omp parallel if(callback(1))
  ;
  (void)(callback(1));
#pragma acc parallel if(callback(1))
  ;
  (void)(callback(flag) + small);
#pragma omp parallel if(callback(flag) + small)
  ;
  (void)(callback(flag) + small);
#pragma acc parallel if(callback(flag) + small)
  ;
  (void)(reference(2));
#pragma omp parallel if(reference(2))
  ;
  (void)(reference(2));
#pragma acc parallel if(reference(2))
  ;
  (void)(several(small));
#pragma omp parallel if(several(small))
  ;
  (void)(several(small));
#pragma acc parallel if(several(small))
  ;
  (void)(several(real));
#pragma omp parallel if(several(real))
  ;
  (void)(several(real));
#pragma acc parallel if(several(real))
  ;
  (void)(several(1, 2));
#pragma omp parallel if(several(1, 2))
  ;
  (void)(several(1, 2));
#pragma acc parallel if(several(1, 2))
  ;
  (void)(unchanged(3, small));
#pragma omp parallel if(unchanged(3, small))
  ;
  (void)(unchanged(3, small));
#pragma acc parallel if(unchanged(3, small))
  ;
  (void)(several(text, 1, real));
#pragma omp parallel if(several(text, 1, real))
  ;
  (void)(several(text, 1, real));
#pragma acc parallel if(several(text, 1, real))
  ;
  (void)(several(text));
#pragma omp parallel if(several(text))
  ;
  (void)(several(text));
#pragma acc parallel if(several(text))
  ;
  (void)(both(1));
#pragma omp parallel if(both(1))
  ;
  (void)(both(1));
#pragma acc parallel if(both(1))
  ;
  (void)(inherited(1));
#pragma omp parallel if(inherited(1))
  ;
  (void)(inherited(1));
#pragma acc parallel if(inherited(1))
  ;
  (void)(inherited(1, 2));
#pragma omp parallel if(inherited(1, 2))
  ;
  (void)(inherited(1, 2));
#pragma acc parallel if(inherited(1, 2))
  ;
  (void)((callback)(4));
#pragma omp parallel if((callback)(4))
  ;
  (void)((callback)(4));
#pragma acc parallel if((callback)(4))
  ;
}

namespace function_references {
void plain();
void silent() noexcept;
int number(int);
using Plain = void (&)();
using Moved = void (&&)();
using Pointer = void (*)();
Moved moved();
struct ToFunction {
  using Function = void (&)();
  operator Function() const;
};

struct References {
  int operator()(void (&)()) const;
  long operator()(void (&&)()) const;
};
struct Reversed {
  int operator()(void (&&)()) const;
  long operator()(void (&)()) const;
  char operator()(int (&&)(int)) const;
};
struct ConstantPointer {
  int operator()(void (*const &)()) const;
  long operator()(void (*&&)()) const;
};
struct OnlyMoved {
  int operator()(void (&&)()) const;
  long operator()(...) const;
};
struct Exceptions {
  int operator()(void (&)() noexcept) const;
  long operator()(void (&)()) const;
};
struct ExceptionPointers {
  int operator()(void (*)() noexcept) const;
  long operator()(void (*)()) const;
};
struct Mixed {
  int operator()(void (&&)(), int) const;
  long operator()(void (&)(), int) const;
  char operator()(void (&)(), long) const;
};

void functions(References references, Reversed reversed, ConstantPointer constant,
               OnlyMoved only, Exceptions exceptions, ExceptionPointers pointers,
               Mixed mixed, Plain reference, Moved other, Pointer pointer, ToFunction converted) {
  (void)(references(plain));
#pragma omp parallel if(references(plain))
  ;
  (void)(references(plain));
#pragma acc parallel if(references(plain))
  ;
  (void)(references(silent));
#pragma omp parallel if(references(silent))
  ;
  (void)(references(silent));
#pragma acc parallel if(references(silent))
  ;
  (void)(references(reference));
#pragma omp parallel if(references(reference))
  ;
  (void)(references(reference));
#pragma acc parallel if(references(reference))
  ;
  (void)(references(other));
#pragma omp parallel if(references(other))
  ;
  (void)(references(other));
#pragma acc parallel if(references(other))
  ;
  (void)(references(moved()));
#pragma omp parallel if(references(moved()))
  ;
  (void)(references(moved()));
#pragma acc parallel if(references(moved()))
  ;
  (void)(references(*pointer));
#pragma omp parallel if(references(*pointer))
  ;
  (void)(references(*pointer));
#pragma acc parallel if(references(*pointer))
  ;
  (void)(references(converted));
#pragma omp parallel if(references(converted))
  ;
  (void)(references(converted));
#pragma acc parallel if(references(converted))
  ;
  (void)(reversed(plain));
#pragma omp parallel if(reversed(plain))
  ;
  (void)(reversed(plain));
#pragma acc parallel if(reversed(plain))
  ;
  (void)(reversed(number));
#pragma omp parallel if(reversed(number))
  ;
  (void)(reversed(number));
#pragma acc parallel if(reversed(number))
  ;
  (void)(reversed(moved()));
#pragma omp parallel if(reversed(moved()))
  ;
  (void)(reversed(moved()));
#pragma acc parallel if(reversed(moved()))
  ;
  (void)(constant(plain));
#pragma omp parallel if(constant(plain))
  ;
  (void)(constant(plain));
#pragma acc parallel if(constant(plain))
  ;
  (void)(constant(pointer));
#pragma omp parallel if(constant(pointer))
  ;
  (void)(constant(pointer));
#pragma acc parallel if(constant(pointer))
  ;
  (void)(only(plain));
#pragma omp parallel if(only(plain))
  ;
  (void)(only(plain));
#pragma acc parallel if(only(plain))
  ;
  (void)(only(silent));
#pragma omp parallel if(only(silent))
  ;
  (void)(only(silent));
#pragma acc parallel if(only(silent))
  ;
  (void)(exceptions(plain));
#pragma omp parallel if(exceptions(plain))
  ;
  (void)(exceptions(plain));
#pragma acc parallel if(exceptions(plain))
  ;
  (void)(pointers(plain));
#pragma omp parallel if(pointers(plain))
  ;
  (void)(pointers(plain));
#pragma acc parallel if(pointers(plain))
  ;
  (void)(pointers(silent));
#pragma omp parallel if(pointers(silent))
  ;
  (void)(pointers(silent));
#pragma acc parallel if(pointers(silent))
  ;
  (void)(pointers(pointer));
#pragma omp parallel if(pointers(pointer))
  ;
  (void)(pointers(pointer));
#pragma acc parallel if(pointers(pointer))
  ;
  (void)(mixed(plain, 1));
#pragma omp parallel if(mixed(plain, 1))
  ;
  (void)(mixed(plain, 1));
#pragma acc parallel if(mixed(plain, 1))
  ;
  (void)(mixed(plain, 1L));
#pragma omp parallel if(mixed(plain, 1L))
  ;
  (void)(mixed(plain, 1L));
#pragma acc parallel if(mixed(plain, 1L))
  ;
}
} // namespace function_references

namespace references {
struct Stream {
  Stream &operator<<(Stream &(*manipulator)(Stream &));
  int operator<<(bool) const;
  double operator<<(const void *) const;
  explicit operator bool() const;
};
Stream &flush(Stream &);
Stream &quiet(Stream &) noexcept;
void unrelated();
struct Log {
  operator Stream &() const;
};
int operator>>(Stream &, Stream &(&)(Stream &));
long operator>>(Stream &, Stream &(&&)(Stream &));
char operator>>(Stream &, int);
struct Arrays {
  int operator()(int (&)[3]) const;
  long operator()(const int (&)[3]) const;
  char operator()(int (&&)[3]) const;
  short operator()(int (&)[4]) const;
};
struct Rows {
  int operator()(const int *) const;
  long operator()(int (&)[3]) const;
};
struct Matrix {
  int operator()(int (*)[3]) const;
  long operator()(const void *) const;
};
struct Table {
  using Row = int (&)[3];
  operator Row() const;
};
using Moved = int (&&)[3];
Moved moved();
struct Tag {};
struct Special : Tag {};
struct Hierarchy {
  int operator()(Tag &) const;
  long operator()(Tag &&) const;
  char operator()(const Special &) const;
};
struct Pointers {
  int operator()(int *const &) const;
  long operator()(int *&&) const;
  char operator()(const int *const &) const;
};
Special special();
const Special &fixed();

void streams(Stream stream, const Stream unchanged, Log log, int count,
             Arrays arrays, Rows rows, Matrix matrix, Table table,
             Hierarchy hierarchy, Special object, Tag tag, Pointers pointers,
             int *pointer, const int *constant, int (&row)[3],
             const int (&constants)[3], int (&four)[4]) {
  (void)(stream << flush);
#pragma omp parallel if(stream << flush)
  ;
  (void)(stream << flush);
#pragma acc parallel if(stream << flush)
  ;
  (void)(stream << quiet);
#pragma omp parallel if(stream << quiet)
  ;
  (void)(stream << quiet);
#pragma acc parallel if(stream << quiet)
  ;
  (void)(stream << unrelated);
#pragma omp parallel if(stream << unrelated)
  ;
  (void)(stream << unrelated);
#pragma acc parallel if(stream << unrelated)
  ;
  (void)(unchanged << flush);
#pragma omp parallel if(unchanged << flush)
  ;
  (void)(unchanged << flush);
#pragma acc parallel if(unchanged << flush)
  ;
  (void)((stream << flush) << count);
#pragma omp parallel if((stream << flush) << count)
  ;
  (void)((stream << flush) << count);
#pragma acc parallel if((stream << flush) << count)
  ;
  (void)(stream << flush << quiet);
#pragma omp parallel if(stream << flush << quiet)
  ;
  (void)(stream << flush << quiet);
#pragma acc parallel if(stream << flush << quiet)
  ;
  (void)(stream >> flush);
#pragma omp parallel if(stream >> flush)
  ;
  (void)(stream >> flush);
#pragma acc parallel if(stream >> flush)
  ;
  (void)(stream >> quiet);
#pragma omp parallel if(stream >> quiet)
  ;
  (void)(stream >> quiet);
#pragma acc parallel if(stream >> quiet)
  ;
  (void)(stream >> count);
#pragma omp parallel if(stream >> count)
  ;
  (void)(stream >> count);
#pragma acc parallel if(stream >> count)
  ;
  (void)(arrays(row));
#pragma omp parallel if(arrays(row))
  ;
  (void)(arrays(row));
#pragma acc parallel if(arrays(row))
  ;
  (void)(arrays(constants));
#pragma omp parallel if(arrays(constants))
  ;
  (void)(arrays(constants));
#pragma acc parallel if(arrays(constants))
  ;
  (void)(arrays(four));
#pragma omp parallel if(arrays(four))
  ;
  (void)(arrays(four));
#pragma acc parallel if(arrays(four))
  ;
  (void)(arrays(moved()));
#pragma omp parallel if(arrays(moved()))
  ;
  (void)(arrays(moved()));
#pragma acc parallel if(arrays(moved()))
  ;
  (void)(arrays(table));
#pragma omp parallel if(arrays(table))
  ;
  (void)(arrays(table));
#pragma acc parallel if(arrays(table))
  ;
  (void)(rows(row));
#pragma omp parallel if(rows(row))
  ;
  (void)(rows(row));
#pragma acc parallel if(rows(row))
  ;
  (void)(rows(constants));
#pragma omp parallel if(rows(constants))
  ;
  (void)(rows(constants));
#pragma acc parallel if(rows(constants))
  ;
  (void)(rows(four));
#pragma omp parallel if(rows(four))
  ;
  (void)(rows(four));
#pragma acc parallel if(rows(four))
  ;
  (void)(matrix(&row));
#pragma omp parallel if(matrix(&row))
  ;
  (void)(matrix(&row));
#pragma acc parallel if(matrix(&row))
  ;
  (void)(matrix(row));
#pragma omp parallel if(matrix(row))
  ;
  (void)(matrix(row));
#pragma acc parallel if(matrix(row))
  ;
  (void)(hierarchy(object));
#pragma omp parallel if(hierarchy(object))
  ;
  (void)(hierarchy(object));
#pragma acc parallel if(hierarchy(object))
  ;
  (void)(hierarchy(tag));
#pragma omp parallel if(hierarchy(tag))
  ;
  (void)(hierarchy(tag));
#pragma acc parallel if(hierarchy(tag))
  ;
  (void)(hierarchy(special()));
#pragma omp parallel if(hierarchy(special()))
  ;
  (void)(hierarchy(special()));
#pragma acc parallel if(hierarchy(special()))
  ;
  (void)(hierarchy(fixed()));
#pragma omp parallel if(hierarchy(fixed()))
  ;
  (void)(hierarchy(fixed()));
#pragma acc parallel if(hierarchy(fixed()))
  ;
  (void)(pointers(pointer));
#pragma omp parallel if(pointers(pointer))
  ;
  (void)(pointers(pointer));
#pragma acc parallel if(pointers(pointer))
  ;
  (void)(pointers(&count));
#pragma omp parallel if(pointers(&count))
  ;
  (void)(pointers(&count));
#pragma acc parallel if(pointers(&count))
  ;
  (void)(pointers(constant));
#pragma omp parallel if(pointers(constant))
  ;
  (void)(pointers(constant));
#pragma acc parallel if(pointers(constant))
  ;
  (void)(pointers(row));
#pragma omp parallel if(pointers(row))
  ;
  (void)(pointers(row));
#pragma acc parallel if(pointers(row))
  ;
}
} // namespace references
} // namespace conversions
