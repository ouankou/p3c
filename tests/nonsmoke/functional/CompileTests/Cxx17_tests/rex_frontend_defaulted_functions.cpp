#include "rex_frontend_defaulted_functions.h"

struct Outside {
  int value = 3;
  Outside();
  Outside(const Outside &);
};
Outside::Outside() = default;
Outside::Outside(const Outside &) = default;

template <class T> struct Template {
  T value = 4;
  Template() = default;
  Template(const Template &) = default;
  Template(Template &&) = default;
};

struct Virtual {
  virtual ~Virtual() = default;
};
struct Nested : Virtual {
  HeaderClass member;
  Nested() = default;
  int local() const {
    struct Local {
      int value = 5;
      Local() = default;
    };
    return Local().value + member.value;
  }
};

int main() {
  HeaderClass header, header_copy(header);
  header = header_copy;
  HeaderOutside outside, number(6), outside_copy(outside);
  if (header.value + number.value + outside_copy.value != 9)
    return 1;
  Outside source, source_copy(source);
  Template<int> instance, instance_copy(instance);
  Nested nested;
  auto in_lambda = [] {
    HeaderClass local;
    return local.value;
  };
  return source_copy.value + instance_copy.value + nested.local() +
             in_lambda() !=
         14;
}
