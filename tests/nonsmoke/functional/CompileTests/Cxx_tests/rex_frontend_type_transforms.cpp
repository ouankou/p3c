// The builtin transformations of types keep the type that the source names.

enum small : unsigned char { low = 1 };
typedef small alias;

struct traits {
  enum kind : short { first = 2 };
  typedef kind type;
};

template <class T> struct under {
  typedef __underlying_type(T) type;
  __underlying_type(T) value;
};

template <class T> struct member {
  typedef __underlying_type(typename T::type) type;
  type get(__underlying_type(typename T::kind) value) { return value; }
};

template <class T> using direct = __underlying_type(T);

__underlying_type(alias) global = 3;
const __underlying_type(traits::type) fixed = 4;

__underlying_type(small) convert(small value) {
  return static_cast<__underlying_type(small)>(value);
}

int main() {
  under<alias> one = {5};
  member<traits>::type two = member<traits>().get(6);
  direct<traits::kind> three = 7;
  return sizeof(under<small>::type) - 1 + sizeof(two) - 2 + sizeof(three) - 2 +
         one.value - 5 + two - 6 + three - 7 + global - 3 + fixed - 4 +
         convert(low) - 1;
}
