namespace associated {
struct Box {};
struct Number {
  Number(int);
};
template <class Type> struct Base {};
struct Derived : Base<Derived> {};
int operator+(const Derived &, int);
template <class First, class Second> struct Pair {};
struct Left : Base<Pair<Left, struct Right>> {};
struct Right : Left {};
long operator-(const Right &, int);
namespace N {
struct Tag {};
enum Color { red };
int operator+(Tag *, Box);
long operator+(int (*)(Tag), Box);
char operator+(Tag (*)(), Box);
short operator+(int Tag::*, Box);
float operator+(void (Tag::*)(), Box);
double operator+(Tag **, Box);
int operator-(Color *, Box);
unsigned operator*(Base<Tag>, Box);
struct Outer {
  struct Inner {};
  enum Kind { first };
};
int operator/(Outer::Inner, Box);
int operator/(Outer::Kind, Box);
} // namespace N
namespace M {
struct Holder : Base<N::Tag> {};
template <class Type> struct Plain {
  struct Inner {};
};
} // namespace M
int operator*(M::Holder, Number);
int operator*(M::Plain<N::Tag>::Inner, Number);
namespace N {
int operator%(M::Plain<Tag>, Box);
int operator%(Base<Tag> &, long);
template <class Type> struct Shape {};
template <template <class> class Template> struct Uses {};
} // namespace N
template <template <class> class Template> struct Takes {};
namespace N {
int operator+(Takes<Shape>, Box);
}
void types(bool flag, Derived derived, Right right, Box box, N::Tag (&tags)[3],
           N::Tag (&grid)[2][3], int (*takes)(N::Tag), N::Tag (*gives)(),
           int N::Tag::*member, void (N::Tag::*function)(), N::Tag **pointers,
           N::Color (&colors)[2], Base<N::Tag> base, N::Outer::Inner inner,
           N::Outer::Kind kind, M::Holder holder,
           M::Plain<N::Tag>::Inner nested, M::Plain<N::Tag> plain,
           Takes<N::Shape> shapes) {
  (void)(derived + 1);
#pragma omp parallel if(derived + 1)
  ;
  (void)(derived + 1);
#pragma acc parallel if(derived + 1)
  ;
  (void)(right - 1);
#pragma omp parallel if(right - 1)
  ;
  (void)(right - 1);
#pragma acc parallel if(right - 1)
  ;
  (void)(tags + box);
#pragma omp parallel if(tags + box)
  ;
  (void)(tags + box);
#pragma acc parallel if(tags + box)
  ;
  (void)(takes + box);
#pragma omp parallel if(takes + box)
  ;
  (void)(takes + box);
#pragma acc parallel if(takes + box)
  ;
  (void)(gives + box);
#pragma omp parallel if(gives + box)
  ;
  (void)(gives + box);
#pragma acc parallel if(gives + box)
  ;
  (void)(member + box);
#pragma omp parallel if(member + box)
  ;
  (void)(member + box);
#pragma acc parallel if(member + box)
  ;
  (void)(function + box);
#pragma omp parallel if(function + box)
  ;
  (void)(function + box);
#pragma acc parallel if(function + box)
  ;
  (void)(pointers + box);
#pragma omp parallel if(pointers + box)
  ;
  (void)(pointers + box);
#pragma acc parallel if(pointers + box)
  ;
  (void)(colors - box);
#pragma omp parallel if(colors - box)
  ;
  (void)(colors - box);
#pragma acc parallel if(colors - box)
  ;
  (void)(base * box);
#pragma omp parallel if(base * box)
  ;
  (void)(base * box);
#pragma acc parallel if(base * box)
  ;
  (void)(inner / box);
#pragma omp parallel if(inner / box)
  ;
  (void)(inner / box);
#pragma acc parallel if(inner / box)
  ;
  (void)(kind / box);
#pragma omp parallel if(kind / box)
  ;
  (void)(kind / box);
#pragma acc parallel if(kind / box)
  ;
  (void)(holder * 1);
#pragma omp parallel if(holder * 1)
  ;
  (void)(holder * 1);
#pragma acc parallel if(holder * 1)
  ;
  (void)(nested * 1);
#pragma omp parallel if(nested * 1)
  ;
  (void)(nested * 1);
#pragma acc parallel if(nested * 1)
  ;
  (void)(plain % box);
#pragma omp parallel if(plain % box)
  ;
  (void)(plain % box);
#pragma acc parallel if(plain % box)
  ;
  (void)(shapes + box);
#pragma omp parallel if(shapes + box)
  ;
  (void)(shapes + box);
#pragma acc parallel if(shapes + box)
  ;
}
} // namespace associated
namespace friends {
struct Wrapper {
  operator int() const;
};
struct Silent {};
struct Number {
  Number(int);
  Number(Wrapper);
  Number(Silent);
  friend int operator+(Number, Number);
  friend long operator-(Number, Number) { return 0; }
  friend char operator*(Number, Number);
};
char operator*(Number, Number);
struct Sum : Number {
  Sum();
};
struct Outer {
  struct Inner {};
  enum Kind { first };
  struct Other {
    Other(Inner);
    Other(Kind);
  };
  friend char operator+(Other, Other);
  friend Other operator-(Inner, Other);
  friend long operator/(Inner, int);
};
struct Derived : Outer {
  operator Inner() const;
};
template <class Type> struct List {
  friend int operator+(const List &, int) { return 0; }
  friend long operator<<(List &, Type) { return 0; }
};
int operator%(Number, Number);
void names(bool flag, Number number, Wrapper wrapper, Silent silent, Sum sum,
           Outer::Inner inner, Outer::Kind kind, Derived derived,
           List<int> list, List<Number> numbers, Number (&array)[2],
           List<Silent> (*function)(Number)) {
  (void)(number + 1);
#pragma omp parallel if(number + 1)
  ;
  (void)(number + 1);
#pragma acc parallel if(number + 1)
  ;
  (void)(1 + number);
#pragma omp parallel if(1 + number)
  ;
  (void)(1 + number);
#pragma acc parallel if(1 + number)
  ;
  (void)(number - wrapper);
#pragma omp parallel if(number - wrapper)
  ;
  (void)(number - wrapper);
#pragma acc parallel if(number - wrapper)
  ;
  (void)(wrapper - number);
#pragma omp parallel if(wrapper - number)
  ;
  (void)(wrapper - number);
#pragma acc parallel if(wrapper - number)
  ;
  (void)(wrapper - wrapper);
#pragma omp parallel if(wrapper - wrapper)
  ;
  (void)(wrapper - wrapper);
#pragma acc parallel if(wrapper - wrapper)
  ;
  (void)(wrapper + wrapper);
#pragma omp parallel if(wrapper + wrapper)
  ;
  (void)(wrapper + wrapper);
#pragma acc parallel if(wrapper + wrapper)
  ;
  (void)(silent * silent);
#pragma omp parallel if(silent * silent)
  ;
  (void)(silent * silent);
#pragma acc parallel if(silent * silent)
  ;
  (void)(wrapper * number);
#pragma omp parallel if(wrapper * number)
  ;
  (void)(wrapper * number);
#pragma acc parallel if(wrapper * number)
  ;
  (void)(sum + 1);
#pragma omp parallel if(sum + 1)
  ;
  (void)(sum + 1);
#pragma acc parallel if(sum + 1)
  ;
  (void)(sum - sum);
#pragma omp parallel if(sum - sum)
  ;
  (void)(sum - sum);
#pragma acc parallel if(sum - sum)
  ;
  (void)(sum % silent);
#pragma omp parallel if(sum % silent)
  ;
  (void)(sum % silent);
#pragma acc parallel if(sum % silent)
  ;
  (void)(inner + inner);
#pragma omp parallel if(inner + inner)
  ;
  (void)(inner + inner);
#pragma acc parallel if(inner + inner)
  ;
  (void)(kind + inner);
#pragma omp parallel if(kind + inner)
  ;
  (void)(kind + inner);
#pragma acc parallel if(kind + inner)
  ;
  (void)(kind + kind);
#pragma omp parallel if(kind + kind)
  ;
  (void)(kind + kind);
#pragma acc parallel if(kind + kind)
  ;
  (void)(inner - inner);
#pragma omp parallel if(inner - inner)
  ;
  (void)(inner - inner);
#pragma acc parallel if(inner - inner)
  ;
  (void)(derived / 1);
#pragma omp parallel if(derived / 1)
  ;
  (void)(derived / 1);
#pragma acc parallel if(derived / 1)
  ;
  (void)(list + 1);
#pragma omp parallel if(list + 1)
  ;
  (void)(list + 1);
#pragma acc parallel if(list + 1)
  ;
  (void)(list << 1);
#pragma omp parallel if(list << 1)
  ;
  (void)(list << 1);
#pragma acc parallel if(list << 1)
  ;
  (void)(numbers << 1);
#pragma omp parallel if(numbers << 1)
  ;
  (void)(numbers << 1);
#pragma acc parallel if(numbers << 1)
  ;
  (void)(numbers << silent);
#pragma omp parallel if(numbers << silent)
  ;
  (void)(numbers << silent);
#pragma acc parallel if(numbers << silent)
  ;
  (void)(array[0] + silent);
#pragma omp parallel if(array[0] + silent)
  ;
  (void)(array[0] + silent);
#pragma acc parallel if(array[0] + silent)
  ;
}
} // namespace friends
namespace other_types {
struct Box {};
template <class... Types> struct Pack {};
template <class First, class Second = First> struct Two {};
template <class Type, int size> struct Sized {};
namespace N {
struct Tag {};
int operator+(Pack<int, Tag>, Box);
int operator-(Two<Tag>, Box);
int operator*(Sized<Tag[2], 3>, Box);
int operator+(Tag (&)[2][3], Box);
inline namespace V2 {
struct Inside {};
long operator-(Tag, Box);
}
int operator+(Inside, Box);
}
struct Hides {
  friend int operator+(Hides, Box);
  friend int operator-(Hides, Box);
  int test(bool flag, Box box);
};
int operator+(Box, Box);
struct Far : Hides {
  int operator-(int) const;
};
typedef N::Tag Alias;
using Function = void(Alias);
char operator*(Function *, Far);
namespace N {
char operator/(Function *, Box);
}
int Hides::test(bool flag, Box box) {
  struct Local : Hides {} local;
  (void)(local + box);
#pragma omp parallel if(local + box)
  ;
  (void)(local + box);
#pragma acc parallel if(local + box)
  ;
  (void)(*this + box);
#pragma omp parallel if(*this + box)
  ;
  (void)(*this + box);
#pragma acc parallel if(*this + box)
  ;
  return 0;
}
void types(bool flag, Pack<int, N::Tag> pack, Two<N::Tag> two,
          Sized<N::Tag[2], 3> sized, N::Tag tag, N::Inside inside, Far far,
          Function *function, Box box, const Far *pointer, Hides &hides,
          Two<Two<N::Tag>> nested) {
  (void)(pack + box);
#pragma omp parallel if(pack + box)
  ;
  (void)(pack + box);
#pragma acc parallel if(pack + box)
  ;
  (void)(two - box);
#pragma omp parallel if(two - box)
  ;
  (void)(two - box);
#pragma acc parallel if(two - box)
  ;
  (void)(sized * box);
#pragma omp parallel if(sized * box)
  ;
  (void)(sized * box);
#pragma acc parallel if(sized * box)
  ;
  (void)(tag - box);
#pragma omp parallel if(tag - box)
  ;
  (void)(tag - box);
#pragma acc parallel if(tag - box)
  ;
  (void)(inside + box);
#pragma omp parallel if(inside + box)
  ;
  (void)(inside + box);
#pragma acc parallel if(inside + box)
  ;
  (void)(far + box);
#pragma omp parallel if(far + box)
  ;
  (void)(far + box);
#pragma acc parallel if(far + box)
  ;
  (void)(far - 1);
#pragma omp parallel if(far - 1)
  ;
  (void)(far - 1);
#pragma acc parallel if(far - 1)
  ;
  (void)(function / box);
#pragma omp parallel if(function / box)
  ;
  (void)(function / box);
#pragma acc parallel if(function / box)
  ;
  (void)(function * far);
#pragma omp parallel if(function * far)
  ;
  (void)(function * far);
#pragma acc parallel if(function * far)
  ;
  (void)(box + box);
#pragma omp parallel if(box + box)
  ;
  (void)(box + box);
#pragma acc parallel if(box + box)
  ;
  (void)(*pointer - 2);
#pragma omp parallel if(*pointer - 2)
  ;
  (void)(*pointer - 2);
#pragma acc parallel if(*pointer - 2)
  ;
  (void)(*pointer + box);
#pragma omp parallel if(*pointer + box)
  ;
  (void)(*pointer + box);
#pragma acc parallel if(*pointer + box)
  ;
  (void)(hides - box);
#pragma omp parallel if(hides - box)
  ;
  (void)(hides - box);
#pragma acc parallel if(hides - box)
  ;
}
} // namespace other_types
