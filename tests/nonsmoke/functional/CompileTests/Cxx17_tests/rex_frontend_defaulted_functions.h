// The compiler writes the body of a defaulted function.
struct HeaderClass {
  int value = 1;
  HeaderClass() = default;
  HeaderClass(const HeaderClass &) = default;
  HeaderClass &operator=(const HeaderClass &) = default;
  ~HeaderClass() = default;
};

// A constructor defined outside its class.
struct HeaderOutside {
  int value;
  HeaderOutside();
  HeaderOutside(int);
  HeaderOutside(const HeaderOutside &);
  ~HeaderOutside();
};
inline HeaderOutside::HeaderOutside() : value(2) {}
inline HeaderOutside::HeaderOutside(int a) : value(a) {}
inline HeaderOutside::HeaderOutside(const HeaderOutside &) = default;
inline HeaderOutside::~HeaderOutside() = default;
