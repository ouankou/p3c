// A deduced return type names a type that the function's body declares.
auto enumerator() {
  enum kind { a, b };
  return b;
}

auto scoped() {
  enum class kind : char { a, b };
  return kind::b;
}

auto variable() {
  enum kind { a, b } x = b;
  return x;
}

auto unnamed_variable() {
  enum { a, b } x = b;
  return x;
}

auto unnamed_enumerator() {
  enum { a, b };
  return b;
}

auto opaque() {
  enum kind : char;
  enum kind : char { a, b };
  return b;
}

auto unnamed_enum_typedef() {
  typedef enum { a, b } name;
  name x = b;
  return x;
}

auto enum_typedef() {
  typedef enum kind { a, b } name;
  name x = b;
  return x;
}

auto enum_alias() {
  using name = enum kind { a, b };
  name x = b;
  return x;
}

auto unnamed_class_typedef() {
  typedef struct {
    int a;
  } name;
  name x = {1};
  return x;
}

auto class_alias() {
  using name = struct record {
    int a;
  };
  name x = {1};
  return x;
}

auto member_enum() {
  struct record {
    enum kind { a, b };
  };
  return record::b;
}

auto closure() {
  enum kind { a, b };
  enum kind x = b;
  auto l = [=] { return x; };
  return l;
}

struct member {
  auto value() {
    enum kind { a, b };
    return b;
  }
  static auto class_value() {
    struct record {
      int a;
    };
    return record{1};
  }
};

template <class T> auto pattern() {
  enum kind { a, b };
  return b;
}

template <class T> struct member_pattern {
  template <class U> auto value(U) {
    enum class kind : T { a, b };
    return kind::b;
  }
};

auto lambda = [] {
  enum kind { a, b };
  return b;
};

int main() {
  int sum = enumerator() + (int)scoped() + variable() + unnamed_variable() +
            unnamed_enumerator() + opaque() + unnamed_enum_typedef() +
            enum_typedef() + enum_alias() + unnamed_class_typedef().a +
            class_alias().a + member_enum() + closure()() + member().value() +
            member::class_value().a + pattern<int>() +
            (int)member_pattern<int>().value(1) + lambda();
  return sum - 18;
}
