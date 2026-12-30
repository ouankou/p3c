// Every explicit instantiation has to stay where it is written.  The program
// calls the instantiated entities by their symbols, which exist only if the
// directives do.
namespace shapes {
template <class T> T twice(T value) { return value + value; }
template <class T> auto next(T value) -> decltype(value + 1) {
  return value + 1;
}
template <class T, int N = 2> int length(const T (&)[N], int = 3) { return N; }
template <class T, class... Rest> int count(T, Rest... rest) {
  return sizeof...(rest);
}
template <class T> int apply(int (*function)(T), T value) noexcept {
  return function(value);
}
template <class T> T limit = T(7);

template <class T> struct box {
  T value;
  explicit box(T value) : value(value) {}
  ~box() {}
  T get() const { return value; }
  T &operator*() { return value; }
  operator T() const { return value; }
  template <class U> U add(U other) { return other + U(value); }
  static T total;
  static int plain(T) { return 5; }
  struct part {
    T piece() { return T(4); }
    template <class U> U scaled(U factor) { return factor * U(3); }
  };
  T outside(int) const;
};
template <class T> T box<T>::total = T(6);
template <class T> T box<T>::outside(int count) const { return value * count; }
template <class T> struct box<T *> {
  int get() const { return 11; }
  struct part {
    int piece() { return 12; }
  };
};
inline namespace current {
template <class T> T half(T value) { return value / 2; }
} // namespace current

// In the namespace of the templates
template int twice<int>(int);
template int length(const int (&)[4], int);
template long limit<long>;
template struct box<short>;
template int half<int>(int);
} // namespace shapes

// The forms of functions
template long shapes::twice(long);
template auto shapes::next<int>(int value) -> decltype(value + 1);
template int shapes::count<int, char, long>(int, char, long);
template int shapes::apply<int>(int (*)(int), int) noexcept;
template float shapes::current::half<float>(float);

// Members
template shapes::box<int>::box(int);
template shapes::box<int>::~box();
template int shapes::box<int>::get() const;
template int &shapes::box<int>::operator*();
template shapes::box<int>::operator int() const;
template long shapes::box<int>::add<long>(long);
template int shapes::box<int>::total;
template int shapes::box<int>::plain(int);
template int shapes::box<int>::outside(int) const;
template struct shapes::box<long>::part;
template int shapes::box<int>::part::piece();
template char shapes::box<int>::part::scaled(char);
template int shapes::box<char *>::get() const;
template int shapes::box<char *>::part::piece();

// A linkage block, and macros that write all or a part of a directive
extern "C++" {
template unsigned shapes::twice<unsigned>(unsigned);
template struct shapes::box<unsigned>;
}
#define INSTANTIATE(T)                                                         \
  template T shapes::twice<T>(T);                                              \
  template T shapes::box<T>::get() const;                                      \
  template T shapes::box<T>::total;                                            \
  template T shapes::limit<T>;                                                 \
  template struct shapes::box<T>::part;
#define BOX(T) shapes::box<T>
INSTANTIATE(float)
INSTANTIATE(double)
template struct BOX(char);
template int BOX(char **)::get() const;

// A declaration and the definition for it
extern template char shapes::twice<char>(char);
extern template struct shapes::box<bool>;
template char shapes::twice<char>(char);
template struct shapes::box<bool>;

// Variable templates: a qualified name, a use in front of the directive, and
// both directives around a use
template <class T> T early = T(13);
template <class T> T late = T(14);
template short shapes::limit<short>;
int used_early = early<int>;
template int early<int>;
extern template int late<int>;
extern template int late<int>;
int used_late = late<int>;
template int late<int>;

// The program defines what these declare.
extern template short shapes::twice<short>(short);
extern template long long shapes::box<long long>::outside(int) const;

// The symbols of the instantiations.  Members take the object as the first
// parameter.
#define SYMBOL(result, name, parameters, symbol)                               \
  extern "C" result name parameters __asm__(symbol);
#define VARIABLE(type, name, symbol) extern "C" type name __asm__(symbol);

SYMBOL(short, own_twice, (short), "_ZN6shapes5twiceIsEET_S1_")
SYMBOL(long long, own_outside, (const void *, int),
       "_ZNK6shapes3boxIxE7outsideEi")
short own_twice(short value) { return value * 3; }
long long own_outside(const void *, int) { return 33; }

SYMBOL(int, twice_int, (int), "_ZN6shapes5twiceIiEET_S1_")
SYMBOL(int, length_int, (const int *, int),
       "_ZN6shapes6lengthIiLi4EEEiRAT0__KT_i")
VARIABLE(long, limit_long, "_ZN6shapes5limitIlEE")
SYMBOL(short, short_get, (const short *), "_ZNK6shapes3boxIsE3getEv")
VARIABLE(short, short_total, "_ZN6shapes3boxIsE5totalE")
SYMBOL(int, half_int, (int), "_ZN6shapes7current4halfIiEET_S2_")

SYMBOL(long, twice_long, (long), "_ZN6shapes5twiceIlEET_S1_")
SYMBOL(int, next_int, (int), "_ZN6shapes4nextIiEEDTplfp_Li1EET_")
SYMBOL(int, count_int, (int, char, long), "_ZN6shapes5countIiJclEEEiT_DpT0_")
SYMBOL(int, apply_int, (int (*)(int), int), "_ZN6shapes5applyIiEEiPFiT_ES1_")
SYMBOL(float, half_float, (float), "_ZN6shapes7current4halfIfEET_S2_")

SYMBOL(void, int_construct, (int *, int), "_ZN6shapes3boxIiEC1Ei")
SYMBOL(void, int_destroy, (int *), "_ZN6shapes3boxIiED1Ev")
SYMBOL(int, int_get, (const int *), "_ZNK6shapes3boxIiE3getEv")
SYMBOL(int *, int_value, (int *), "_ZN6shapes3boxIiEdeEv")
SYMBOL(int, int_convert, (const int *), "_ZNK6shapes3boxIiEcviEv")
SYMBOL(long, int_add, (int *, long), "_ZN6shapes3boxIiE3addIlEET_S3_")
VARIABLE(int, int_total, "_ZN6shapes3boxIiE5totalE")
SYMBOL(int, int_plain, (int), "_ZN6shapes3boxIiE5plainEi")
SYMBOL(int, int_outside, (const int *, int), "_ZNK6shapes3boxIiE7outsideEi")
SYMBOL(long, long_piece, (void *), "_ZN6shapes3boxIlE4part5pieceEv")
SYMBOL(int, int_piece, (void *), "_ZN6shapes3boxIiE4part5pieceEv")
SYMBOL(char, int_scaled, (void *, char),
       "_ZN6shapes3boxIiE4part6scaledIcEET_S4_")
SYMBOL(int, pointer_get, (const void *), "_ZNK6shapes3boxIPcE3getEv")
SYMBOL(int, pointer_piece, (void *), "_ZN6shapes3boxIPcE4part5pieceEv")

SYMBOL(unsigned, twice_unsigned, (unsigned), "_ZN6shapes5twiceIjEET_S1_")
SYMBOL(unsigned, unsigned_get, (const unsigned *), "_ZNK6shapes3boxIjE3getEv")
SYMBOL(float, twice_float, (float), "_ZN6shapes5twiceIfEET_S1_")
SYMBOL(double, twice_double, (double), "_ZN6shapes5twiceIdEET_S1_")
SYMBOL(double, double_get, (const double *), "_ZNK6shapes3boxIdE3getEv")
VARIABLE(double, double_total, "_ZN6shapes3boxIdE5totalE")
VARIABLE(double, limit_double, "_ZN6shapes5limitIdEE")
VARIABLE(short, limit_short, "_ZN6shapes5limitIsEE")
VARIABLE(int, early_int, "_Z5earlyIiE")
VARIABLE(int, late_int, "_Z4lateIiE")
SYMBOL(double, double_piece, (void *), "_ZN6shapes3boxIdE4part5pieceEv")
SYMBOL(char, char_get, (const char *), "_ZNK6shapes3boxIcE3getEv")
SYMBOL(int, double_pointer_get, (const void *), "_ZNK6shapes3boxIPPcE3getEv")
SYMBOL(char, twice_char, (char), "_ZN6shapes5twiceIcEET_S1_")
SYMBOL(bool, bool_get, (const bool *), "_ZNK6shapes3boxIbE3getEv")

int main() {
  int numbers[4] = {1, 2, 3, 4};
  short small = 8;
  unsigned positive = 9;
  double real = 2.5;
  char letter = 10;
  bool truth = true;
  if (twice_int(2) != 4 || length_int(numbers, 0) != 4 || limit_long != 7 ||
      short_get(&small) != 8 || short_total != 6 || half_int(8) != 4)
    return 1;
  if (twice_long(3) != 6 || next_int(4) != 5 || count_int(1, 2, 3) != 2 ||
      apply_int(twice_int, 5) != 10 || half_float(5) != 2.5f)
    return 2;

  int object;
  int_construct(&object, 20);
  if (int_get(&object) != 20 || *int_value(&object) != 20 ||
      int_convert(&object) != 20 || int_add(&object, 2) != 22 ||
      int_total != 6 || int_plain(0) != 5 || int_outside(&object, 2) != 40)
    return 3;
  int_destroy(&object);
  if (long_piece(&object) != 4 || int_piece(&object) != 4 ||
      int_scaled(&object, 2) != 6 || pointer_get(&object) != 11 ||
      pointer_piece(&object) != 12)
    return 4;

  if (twice_unsigned(5) != 10 || unsigned_get(&positive) != 9 ||
      twice_float(1.5f) != 3 || twice_double(real) != 5 ||
      double_get(&real) != 2.5 || double_total != 6 || limit_double != 7 ||
      double_piece(&object) != 4 || char_get(&letter) != 10 ||
      double_pointer_get(&object) != 11 || twice_char(4) != 8 ||
      !bool_get(&truth))
    return 5;
  if (limit_short != 7 || early_int != 13 || used_early != 13 ||
      late_int != 14 || used_late != 14)
    return 7;
  if (shapes::twice<short>(2) != 6 ||
      shapes::box<long long>(1).outside(2) != 33)
    return 6;
  return 0;
}
