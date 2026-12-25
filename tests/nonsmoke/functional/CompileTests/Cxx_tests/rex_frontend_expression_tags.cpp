// Classes that are first declared in an expression belong to the namespace or
// block that encloses it.
int size = sizeof(struct from_sizeof *);
struct from_sizeof {
  int a[5];
};

extern decltype((struct from_decltype *)nullptr) pointer;
struct from_decltype {
  int a;
} object = {7};
decltype((struct from_decltype *)nullptr) pointer = &object;

int bound(int (*q)[sizeof(struct from_bound *)]) { return q != nullptr; }

template <class T> bool is_null(void *p) {
  return (struct from_template *)p == nullptr;
}

struct holder {
  bool is_null(void *p) { return (struct from_member *)p == nullptr; }
};

namespace inner {
int size = sizeof(struct from_sizeof *);
struct from_sizeof {
  char c;
};
from_decltype *cast(void *p) { return (struct from_decltype *)p; }
} // namespace inner

// A declarator declares the class and a variable defines it.
int (*callback)(struct by_callback *);
struct by_callback {
  int a;
} defined = {8};
int function(struct by_function *);
struct by_function {
  int a;
} defined_too = {9};
int function(by_function *p) { return p->a; }

// A variable defines a class with a member class.
struct outer {
  struct unused {
    int a;
  };
  struct inner {
    int a;
  };
  enum kind { none, some };
  inner i;
} with_member_class = {{outer::some}};

int main() {
  auto lambda = [](void *p) { return (struct from_lambda *)p == nullptr; };
  if (!lambda(nullptr) || !is_null<int>(nullptr) || !holder().is_null(nullptr))
    return 1;
  if (static_cast<struct from_static_cast *>(nullptr) != nullptr)
    return 2;
  if (size != sizeof(void *) || sizeof(from_sizeof) != 5 * sizeof(int) ||
      sizeof(inner::from_sizeof) != 1)
    return 3;
  if (pointer->a != 7 || bound(nullptr) || inner::cast(&object)->a != 7)
    return 4;
  if (outer::inner{with_member_class.i}.a != 1)
    return 6;
  return defined.a + function(&defined_too) == 17 ? 0 : 5;
}
