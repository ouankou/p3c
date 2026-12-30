#include <compare>
namespace rewritten {
struct Count {
  bool operator==(int) const;
  int operator<=>(int) const;
};
struct Same {
  bool operator==(const Same &) const;
};
// These are functions of the older rules, and "==" doesn't stand for others.
struct Old {
  bool operator==(int) const;
  bool operator!=(int) const;
};
struct Mixed {
  bool operator==(int) const;
  long operator!=(double) const;
  bool operator==(const Mixed &) const;
  int operator!=(const Mixed &) const;
};
struct Changing {
  bool operator==(const Changing &);
  int operator<=>(const Changing &);
};
struct Point {
  int x, y;
  auto operator<=>(const Point &) const = default;
};
struct Place {
  int x;
  bool operator==(const Place &) const = default;
};
struct Base {
  bool operator==(const Base &) const;
  int operator<=>(const Base &) const;
};
struct Derived : Base {};
struct Hiding : Base {
  int operator<(const Hiding &) const;
  bool operator==(const Hiding &) const;
};
struct Number {
  Number(int);
  friend bool operator==(const Number &, const Number &);
  friend int operator<=>(const Number &, const Number &);
};
struct Friends {
  friend bool operator==(const Friends &, int);
  friend int operator!=(const Friends &, int);
};
struct Convertible {
  operator int() const;
};
struct Both {
  operator int() const;
  bool operator==(long) const;
};
struct Later {
  bool operator==(Same) const;
};
struct Earlier {
  bool operator==(Later) const;
  long operator==(Same) const;
};
struct Curious;
template <class Type> struct Equality {
  bool operator==(const Type &) const;
};
struct Curious : Equality<Curious> {};
struct Qualified {
  bool operator==(int) const;
  bool operator==(long) const;
  int operator!=(int) &;
};
// Each order of the operands is better for one of them.
struct Order : Base {
  long operator>(Base) const;
  int operator<=>(Base) const;
  bool operator==(const Base &) const;
};
// "x < y" is "(x <=> y) < 0", which can call another function.
struct Position {
  int *operator<(int) const;
  int &operator>(int) const;
  friend long operator<=(int, const Position &);
  friend short operator<=(const Position &, int);
};
struct Placed {
  Position operator<=>(int) const;
  const Position &operator<=>(const Placed &) const;
};
enum Level { bottom };
char *operator<(Level, int);
struct Leveled {
  Level operator<=>(int) const;
};
struct Categories {
  std::strong_ordering operator<=>(int) const;
  std::weak_ordering operator<=>(int *) const;
  std::partial_ordering operator<=>(double) const;
};
struct LeftValue {
  bool operator==(int) &;
  bool operator==(long) const &;
};
namespace N {
struct Tag {};
bool operator==(Tag, int);
int operator<=>(Tag, int);
bool operator==(int, struct Other);
struct Other {};
enum Color { red };
enum class Kind { first };
bool operator==(Color, Tag *);
bool operator==(Kind, int);
int operator<=>(Kind, int);
bool operator==(Kind, Kind);
struct Seen {};
bool operator==(Seen, int);
int operator!=(Seen, int);
struct Swapped {};
bool operator==(Swapped, int);
int operator!=(int, Swapped);
} // namespace N
namespace M {
// The function belongs to another namespace.
long operator!=(N::Tag, long);
struct Split {};
bool operator==(Split, int);
} // namespace M
int operator!=(M::Split, int);
void types(bool flag, Count count, Same same, const Same constant, Old old,
           Mixed mixed, Changing changing, Point point, Place place, Base base,
           Derived derived, Hiding hiding, Number number, Friends friends,
           Convertible convertible, Both both, Later later, Earlier earlier,
           Curious curious, Qualified qualified, Order order, Placed placed,
           Leveled leveled, Categories categories, std::strong_ordering strong,
           std::partial_ordering partial, const std::weak_ordering &weak,
           LeftValue left, N::Tag tag, N::Other other, N::Color color,
           N::Kind kind, N::Seen seen, N::Swapped swapped, M::Split split,
           long number_of, double real, int *pointer) {
  // Of a header, the AST has only the functions that the program calls. The
  // comparisons with != below don't count.
  (void)(partial == 0);
  (void)(strong == weak);
  (void)(count == 1);
#pragma omp parallel if (count == 1)
  ;
  (void)(count == 1);
#pragma acc parallel if (count == 1)
  ;
  (void)(count != 1);
#pragma omp parallel if (count != 1)
  ;
  (void)(count != 1);
#pragma acc parallel if (count != 1)
  ;
  (void)(1 == count);
#pragma omp parallel if (1 == count)
  ;
  (void)(1 == count);
#pragma acc parallel if (1 == count)
  ;
  (void)(1 != count);
#pragma omp parallel if (1 != count)
  ;
  (void)(1 != count);
#pragma acc parallel if (1 != count)
  ;
  (void)(count < 1);
#pragma omp parallel if (count < 1)
  ;
  (void)(count < 1);
#pragma acc parallel if (count < 1)
  ;
  (void)(count >= number_of);
#pragma omp parallel if (count >= number_of)
  ;
  (void)(count >= number_of);
#pragma acc parallel if (count >= number_of)
  ;
  (void)(1 < count);
#pragma omp parallel if (1 < count)
  ;
  (void)(1 < count);
#pragma acc parallel if (1 < count)
  ;
  (void)(real <= count);
#pragma omp parallel if (real <= count)
  ;
  (void)(real <= count);
#pragma acc parallel if (real <= count)
  ;
  (void)(same == constant);
#pragma omp parallel if (same == constant)
  ;
  (void)(same == constant);
#pragma acc parallel if (same == constant)
  ;
  (void)(same != constant);
#pragma omp parallel if (same != constant)
  ;
  (void)(same != constant);
#pragma acc parallel if (same != constant)
  ;
  (void)(constant != same);
#pragma omp parallel if (constant != same)
  ;
  (void)(constant != same);
#pragma acc parallel if (constant != same)
  ;
  (void)(old == 1);
#pragma omp parallel if (old == 1)
  ;
  (void)(old == 1);
#pragma acc parallel if (old == 1)
  ;
  (void)(old != 1);
#pragma omp parallel if (old != 1)
  ;
  (void)(old != 1);
#pragma acc parallel if (old != 1)
  ;
  (void)(mixed != 1);
#pragma omp parallel if (mixed != 1)
  ;
  (void)(mixed != 1);
#pragma acc parallel if (mixed != 1)
  ;
  (void)(mixed != real);
#pragma omp parallel if (mixed != real)
  ;
  (void)(mixed != real);
#pragma acc parallel if (mixed != real)
  ;
  (void)(mixed != mixed);
#pragma omp parallel if (mixed != mixed)
  ;
  (void)(mixed != mixed);
#pragma acc parallel if (mixed != mixed)
  ;
  (void)(1 == mixed);
#pragma omp parallel if (1 == mixed)
  ;
  (void)(1 == mixed);
#pragma acc parallel if (1 == mixed)
  ;
  (void)(1 != mixed);
#pragma omp parallel if (1 != mixed)
  ;
  (void)(1 != mixed);
#pragma acc parallel if (1 != mixed)
  ;
  (void)(changing == changing);
#pragma omp parallel if (changing == changing)
  ;
  (void)(changing == changing);
#pragma acc parallel if (changing == changing)
  ;
  (void)(changing != changing);
#pragma omp parallel if (changing != changing)
  ;
  (void)(changing != changing);
#pragma acc parallel if (changing != changing)
  ;
  (void)(changing < changing);
#pragma omp parallel if (changing < changing)
  ;
  (void)(changing < changing);
#pragma acc parallel if (changing < changing)
  ;
  (void)(point == point);
#pragma omp parallel if (point == point)
  ;
  (void)(point == point);
#pragma acc parallel if (point == point)
  ;
  (void)(point != point);
#pragma omp parallel if (point != point)
  ;
  (void)(point != point);
#pragma acc parallel if (point != point)
  ;
  (void)(point < point);
#pragma omp parallel if (point < point)
  ;
  (void)(point < point);
#pragma acc parallel if (point < point)
  ;
  (void)(point >= point);
#pragma omp parallel if (point >= point)
  ;
  (void)(point >= point);
#pragma acc parallel if (point >= point)
  ;
  (void)(place == place);
#pragma omp parallel if (place == place)
  ;
  (void)(place == place);
#pragma acc parallel if (place == place)
  ;
  (void)(place != place);
#pragma omp parallel if (place != place)
  ;
  (void)(place != place);
#pragma acc parallel if (place != place)
  ;
  (void)(base == derived);
#pragma omp parallel if (base == derived)
  ;
  (void)(base == derived);
#pragma acc parallel if (base == derived)
  ;
  (void)(derived == base);
#pragma omp parallel if (derived == base)
  ;
  (void)(derived == base);
#pragma acc parallel if (derived == base)
  ;
  (void)(derived != derived);
#pragma omp parallel if (derived != derived)
  ;
  (void)(derived != derived);
#pragma acc parallel if (derived != derived)
  ;
  (void)(derived < derived);
#pragma omp parallel if (derived < derived)
  ;
  (void)(derived < derived);
#pragma acc parallel if (derived < derived)
  ;
  (void)(derived < base);
#pragma omp parallel if (derived < base)
  ;
  (void)(derived < base);
#pragma acc parallel if (derived < base)
  ;
  (void)(base > derived);
#pragma omp parallel if (base > derived)
  ;
  (void)(base > derived);
#pragma acc parallel if (base > derived)
  ;
  (void)(hiding < hiding);
#pragma omp parallel if (hiding < hiding)
  ;
  (void)(hiding < hiding);
#pragma acc parallel if (hiding < hiding)
  ;
  (void)(hiding > hiding);
#pragma omp parallel if (hiding > hiding)
  ;
  (void)(hiding > hiding);
#pragma acc parallel if (hiding > hiding)
  ;
  (void)(hiding == hiding);
#pragma omp parallel if (hiding == hiding)
  ;
  (void)(hiding == hiding);
#pragma acc parallel if (hiding == hiding)
  ;
  (void)(hiding != hiding);
#pragma omp parallel if (hiding != hiding)
  ;
  (void)(hiding != hiding);
#pragma acc parallel if (hiding != hiding)
  ;
  (void)(hiding != base);
#pragma omp parallel if (hiding != base)
  ;
  (void)(hiding != base);
#pragma acc parallel if (hiding != base)
  ;
  (void)(number == 1);
#pragma omp parallel if (number == 1)
  ;
  (void)(number == 1);
#pragma acc parallel if (number == 1)
  ;
  (void)(1 == number);
#pragma omp parallel if (1 == number)
  ;
  (void)(1 == number);
#pragma acc parallel if (1 == number)
  ;
  (void)(1 != number);
#pragma omp parallel if (1 != number)
  ;
  (void)(1 != number);
#pragma acc parallel if (1 != number)
  ;
  (void)(2 < number);
#pragma omp parallel if (2 < number)
  ;
  (void)(2 < number);
#pragma acc parallel if (2 < number)
  ;
  (void)(number > 3);
#pragma omp parallel if (number > 3)
  ;
  (void)(number > 3);
#pragma acc parallel if (number > 3)
  ;
  (void)(friends == 1);
#pragma omp parallel if (friends == 1)
  ;
  (void)(friends == 1);
#pragma acc parallel if (friends == 1)
  ;
  (void)(friends != 1);
#pragma omp parallel if (friends != 1)
  ;
  (void)(friends != 1);
#pragma acc parallel if (friends != 1)
  ;
  (void)(1 == friends);
#pragma omp parallel if (1 == friends)
  ;
  (void)(1 == friends);
#pragma acc parallel if (1 == friends)
  ;
  (void)(1 != friends);
#pragma omp parallel if (1 != friends)
  ;
  (void)(1 != friends);
#pragma acc parallel if (1 != friends)
  ;
  (void)(convertible == 1);
#pragma omp parallel if (convertible == 1)
  ;
  (void)(convertible == 1);
#pragma acc parallel if (convertible == 1)
  ;
  (void)(convertible != count);
#pragma omp parallel if (convertible != count)
  ;
  (void)(convertible != count);
#pragma acc parallel if (convertible != count)
  ;
  (void)(convertible < count);
#pragma omp parallel if (convertible < count)
  ;
  (void)(convertible < count);
#pragma acc parallel if (convertible < count)
  ;
  (void)(count > convertible);
#pragma omp parallel if (count > convertible)
  ;
  (void)(count > convertible);
#pragma acc parallel if (count > convertible)
  ;
  (void)(both != 1l);
#pragma omp parallel if (both != 1l)
  ;
  (void)(both != 1l);
#pragma acc parallel if (both != 1l)
  ;
  (void)(later == same);
#pragma omp parallel if (later == same)
  ;
  (void)(later == same);
#pragma acc parallel if (later == same)
  ;
  (void)(same == later);
#pragma omp parallel if (same == later)
  ;
  (void)(same == later);
#pragma acc parallel if (same == later)
  ;
  (void)(same != later);
#pragma omp parallel if (same != later)
  ;
  (void)(same != later);
#pragma acc parallel if (same != later)
  ;
  (void)(later != earlier);
#pragma omp parallel if (later != earlier)
  ;
  (void)(later != earlier);
#pragma acc parallel if (later != earlier)
  ;
  (void)(earlier != later);
#pragma omp parallel if (earlier != later)
  ;
  (void)(earlier != later);
#pragma acc parallel if (earlier != later)
  ;
  (void)(curious == curious);
#pragma omp parallel if (curious == curious)
  ;
  (void)(curious == curious);
#pragma acc parallel if (curious == curious)
  ;
  (void)(curious != curious);
#pragma omp parallel if (curious != curious)
  ;
  (void)(curious != curious);
#pragma acc parallel if (curious != curious)
  ;
  (void)(qualified == 1);
#pragma omp parallel if (qualified == 1)
  ;
  (void)(qualified == 1);
#pragma acc parallel if (qualified == 1)
  ;
  (void)(qualified != 1);
#pragma omp parallel if (qualified != 1)
  ;
  (void)(qualified != 1);
#pragma acc parallel if (qualified != 1)
  ;
  (void)(1 != qualified);
#pragma omp parallel if (1 != qualified)
  ;
  (void)(1 != qualified);
#pragma acc parallel if (1 != qualified)
  ;
  (void)(1l != qualified);
#pragma omp parallel if (1l != qualified)
  ;
  (void)(1l != qualified);
#pragma acc parallel if (1l != qualified)
  ;
  (void)(order > order);
#pragma omp parallel if (order > order)
  ;
  (void)(order > order);
#pragma acc parallel if (order > order)
  ;
  (void)(order < order);
#pragma omp parallel if (order < order)
  ;
  (void)(order < order);
#pragma acc parallel if (order < order)
  ;
  (void)(order > base);
#pragma omp parallel if (order > base)
  ;
  (void)(order > base);
#pragma acc parallel if (order > base)
  ;
  (void)(order != base);
#pragma omp parallel if (order != base)
  ;
  (void)(order != base);
#pragma acc parallel if (order != base)
  ;
  (void)(order != order);
#pragma omp parallel if (order != order)
  ;
  (void)(order != order);
#pragma acc parallel if (order != order)
  ;
  (void)(base != order);
#pragma omp parallel if (base != order)
  ;
  (void)(base != order);
#pragma acc parallel if (base != order)
  ;
  (void)(placed < 1);
#pragma omp parallel if (placed < 1)
  ;
  (void)(placed < 1);
#pragma acc parallel if (placed < 1)
  ;
  (void)(*(placed < 1));
#pragma omp parallel if (*(placed < 1))
  ;
  (void)(*(placed < 1));
#pragma acc parallel if (*(placed < 1))
  ;
  (void)(placed > 1);
#pragma omp parallel if (placed > 1)
  ;
  (void)(placed > 1);
#pragma acc parallel if (placed > 1)
  ;
  (void)(&(placed > 1));
#pragma omp parallel if (&(placed > 1))
  ;
  (void)(&(placed > 1));
#pragma acc parallel if (&(placed > 1))
  ;
  (void)(placed <= 1);
#pragma omp parallel if (placed <= 1)
  ;
  (void)(placed <= 1);
#pragma acc parallel if (placed <= 1)
  ;
  (void)(1 <= placed);
#pragma omp parallel if (1 <= placed)
  ;
  (void)(1 <= placed);
#pragma acc parallel if (1 <= placed)
  ;
  (void)(placed < placed);
#pragma omp parallel if (placed < placed)
  ;
  (void)(placed < placed);
#pragma acc parallel if (placed < placed)
  ;
  (void)(leveled < 1);
#pragma omp parallel if (leveled < 1)
  ;
  (void)(leveled < 1);
#pragma acc parallel if (leveled < 1)
  ;
  (void)(categories < 1);
#pragma omp parallel if (categories < 1)
  ;
  (void)(categories < 1);
#pragma acc parallel if (categories < 1)
  ;
  (void)(1 < categories);
#pragma omp parallel if (1 < categories)
  ;
  (void)(1 < categories);
#pragma acc parallel if (1 < categories)
  ;
  (void)(categories >= pointer);
#pragma omp parallel if (categories >= pointer)
  ;
  (void)(categories >= pointer);
#pragma acc parallel if (categories >= pointer)
  ;
  (void)(real > categories);
#pragma omp parallel if (real > categories)
  ;
  (void)(real > categories);
#pragma acc parallel if (real > categories)
  ;
  (void)(strong == 0);
#pragma omp parallel if (strong == 0)
  ;
  (void)(strong == 0);
#pragma acc parallel if (strong == 0)
  ;
  (void)(strong < 0);
#pragma omp parallel if (strong < 0)
  ;
  (void)(strong < 0);
#pragma acc parallel if (strong < 0)
  ;
  (void)(0 < strong);
#pragma omp parallel if (0 < strong)
  ;
  (void)(0 < strong);
#pragma acc parallel if (0 < strong)
  ;
  (void)(strong != 0);
#pragma omp parallel if (strong != 0)
  ;
  (void)(strong != 0);
#pragma acc parallel if (strong != 0)
  ;
  (void)(0 >= partial);
#pragma omp parallel if (0 >= partial)
  ;
  (void)(0 >= partial);
#pragma acc parallel if (0 >= partial)
  ;
  (void)(partial != 0);
#pragma omp parallel if (partial != 0)
  ;
  (void)(partial != 0);
#pragma acc parallel if (partial != 0)
  ;
  (void)(weak > 0);
#pragma omp parallel if (weak > 0)
  ;
  (void)(weak > 0);
#pragma acc parallel if (weak > 0)
  ;
  (void)(weak == weak);
#pragma omp parallel if (weak == weak)
  ;
  (void)(weak == weak);
#pragma acc parallel if (weak == weak)
  ;
  (void)(strong == partial);
#pragma omp parallel if (strong == partial)
  ;
  (void)(strong == partial);
#pragma acc parallel if (strong == partial)
  ;
  (void)(strong != weak);
#pragma omp parallel if (strong != weak)
  ;
  (void)(strong != weak);
#pragma acc parallel if (strong != weak)
  ;
  (void)(left == 1);
#pragma omp parallel if (left == 1)
  ;
  (void)(left == 1);
#pragma acc parallel if (left == 1)
  ;
  (void)(left != 1);
#pragma omp parallel if (left != 1)
  ;
  (void)(left != 1);
#pragma acc parallel if (left != 1)
  ;
  (void)(1 == left);
#pragma omp parallel if (1 == left)
  ;
  (void)(1 == left);
#pragma acc parallel if (1 == left)
  ;
  (void)(tag == 1);
#pragma omp parallel if (tag == 1)
  ;
  (void)(tag == 1);
#pragma acc parallel if (tag == 1)
  ;
  (void)(tag != 1);
#pragma omp parallel if (tag != 1)
  ;
  (void)(tag != 1);
#pragma acc parallel if (tag != 1)
  ;
  (void)(1 != tag);
#pragma omp parallel if (1 != tag)
  ;
  (void)(1 != tag);
#pragma acc parallel if (1 != tag)
  ;
  (void)(tag < 1);
#pragma omp parallel if (tag < 1)
  ;
  (void)(tag < 1);
#pragma acc parallel if (tag < 1)
  ;
  (void)(1 < tag);
#pragma omp parallel if (1 < tag)
  ;
  (void)(1 < tag);
#pragma acc parallel if (1 < tag)
  ;
  (void)(1 == other);
#pragma omp parallel if (1 == other)
  ;
  (void)(1 == other);
#pragma acc parallel if (1 == other)
  ;
  (void)(other == 1);
#pragma omp parallel if (other == 1)
  ;
  (void)(other == 1);
#pragma acc parallel if (other == 1)
  ;
  (void)(other != 1);
#pragma omp parallel if (other != 1)
  ;
  (void)(other != 1);
#pragma acc parallel if (other != 1)
  ;
  (void)(color == &tag);
#pragma omp parallel if (color == &tag)
  ;
  (void)(color == &tag);
#pragma acc parallel if (color == &tag)
  ;
  (void)(&tag == color);
#pragma omp parallel if (&tag == color)
  ;
  (void)(&tag == color);
#pragma acc parallel if (&tag == color)
  ;
  (void)(&tag != color);
#pragma omp parallel if (&tag != color)
  ;
  (void)(&tag != color);
#pragma acc parallel if (&tag != color)
  ;
  (void)(color == color);
#pragma omp parallel if (color == color)
  ;
  (void)(color == color);
#pragma acc parallel if (color == color)
  ;
  (void)(color != color);
#pragma omp parallel if (color != color)
  ;
  (void)(color != color);
#pragma acc parallel if (color != color)
  ;
  (void)(color < color);
#pragma omp parallel if (color < color)
  ;
  (void)(color < color);
#pragma acc parallel if (color < color)
  ;
  (void)(kind == 1);
#pragma omp parallel if (kind == 1)
  ;
  (void)(kind == 1);
#pragma acc parallel if (kind == 1)
  ;
  (void)(1 != kind);
#pragma omp parallel if (1 != kind)
  ;
  (void)(1 != kind);
#pragma acc parallel if (1 != kind)
  ;
  (void)(kind < 1);
#pragma omp parallel if (kind < 1)
  ;
  (void)(kind < 1);
#pragma acc parallel if (kind < 1)
  ;
  (void)(1 >= kind);
#pragma omp parallel if (1 >= kind)
  ;
  (void)(1 >= kind);
#pragma acc parallel if (1 >= kind)
  ;
  (void)(kind != kind);
#pragma omp parallel if (kind != kind)
  ;
  (void)(kind != kind);
#pragma acc parallel if (kind != kind)
  ;
  (void)(kind < kind);
#pragma omp parallel if (kind < kind)
  ;
  (void)(kind < kind);
#pragma acc parallel if (kind < kind)
  ;
  (void)(seen == 1);
#pragma omp parallel if (seen == 1)
  ;
  (void)(seen == 1);
#pragma acc parallel if (seen == 1)
  ;
  (void)(seen != 1);
#pragma omp parallel if (seen != 1)
  ;
  (void)(seen != 1);
#pragma acc parallel if (seen != 1)
  ;
  (void)(swapped == 1);
#pragma omp parallel if (swapped == 1)
  ;
  (void)(swapped == 1);
#pragma acc parallel if (swapped == 1)
  ;
  (void)(swapped != 1);
#pragma omp parallel if (swapped != 1)
  ;
  (void)(swapped != 1);
#pragma acc parallel if (swapped != 1)
  ;
  (void)(1 != swapped);
#pragma omp parallel if (1 != swapped)
  ;
  (void)(1 != swapped);
#pragma acc parallel if (1 != swapped)
  ;
  (void)(1 == swapped);
#pragma omp parallel if (1 == swapped)
  ;
  (void)(1 == swapped);
#pragma acc parallel if (1 == swapped)
  ;
  (void)(split == 1);
#pragma omp parallel if (split == 1)
  ;
  (void)(split == 1);
#pragma acc parallel if (split == 1)
  ;
  (void)(split != 1);
#pragma omp parallel if (split != 1)
  ;
  (void)(split != 1);
#pragma acc parallel if (split != 1)
  ;
  (void)(1 == split);
#pragma omp parallel if (1 == split)
  ;
  (void)(1 == split);
#pragma acc parallel if (1 == split)
  ;
  (void)(1 != split);
#pragma omp parallel if (1 != split)
  ;
  (void)(1 != split);
#pragma acc parallel if (1 != split)
  ;
  (void)((count != 1) + 1);
#pragma omp parallel if ((count != 1) + 1)
  ;
  (void)((count != 1) + 1);
#pragma acc parallel if ((count != 1) + 1)
  ;
  (void)(flag ? count != 1 : 1 == count);
#pragma omp parallel if (flag ? count != 1 : 1 == count)
  ;
  (void)(flag ? count != 1 : 1 == count);
#pragma acc parallel if (flag ? count != 1 : 1 == count)
  ;
}
} // namespace rewritten
