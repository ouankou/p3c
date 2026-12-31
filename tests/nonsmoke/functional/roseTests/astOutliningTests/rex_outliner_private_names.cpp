// Regions in member functions with and without names that only the class can
// use. An outlined function is a friend of the class if it needs such a name.
// Then the function can only be declared in front of the class.

template <typename T> struct rex_box {
  T rex_item;
};

// The region uses nothing private, but the types of its variables come from the
// class or stand behind it.
struct rex_plain {
  struct rex_value {
    int rex_number;
  };
  int rex_nested();
  int rex_later();

private:
  struct rex_hidden {
    int rex_number;
  };
  int rex_unused = 1;

public:
  static rex_hidden rex_make() { return rex_hidden{5}; }
  static int rex_take(rex_hidden rex_from) { return rex_from.rex_number; }
};

enum rex_kind { rex_one = 1, rex_four = 4 };

int rex_plain::rex_nested() {
  rex_value rex_v{4};
#pragma rose_outline
  {
    rex_v.rex_number += rex_make().rex_number;
    rex_v.rex_number += rex_take(rex_make());
  }
  return rex_v.rex_number;
}

int rex_plain::rex_later() {
  rex_kind rex_k = rex_one;
#pragma rose_outline
  {
    rex_k = rex_four;
  }
  return rex_k;
}

// Code outside of the class can't use its base.
struct rex_base {
  int rex_number = 5;
  int rex_get() const { return rex_number; }
};

int rex_number_of(const rex_base *rex_from) { return rex_from->rex_number; }

class rex_derived : rex_base {
public:
  int rex_sum(int rex_v) {
#pragma rose_outline
    {
      rex_v += rex_number + rex_get() + rex_number_of(this);
    }
    return rex_v;
  }
};

// Private types as arguments of templates
template <typename T> int rex_numbers_in() { return sizeof(T) / sizeof(int); }

template <typename T> struct rex_numbers {
  static const int rex_count = sizeof(T) / sizeof(int);
};

class rex_arguments {
  struct rex_five {
    int rex_numbers[5];
  };

public:
  int rex_sum(int rex_v) {
#pragma rose_outline
    {
      rex_box<rex_five> rex_b = {{{1, 2, 3, 4, 5}}};
      rex_v += rex_b.rex_item.rex_numbers[4];
      rex_v += rex_numbers_in<rex_five>();
      rex_v += rex_numbers<rex_five>::rex_count;
    }
    return rex_v;
  }
};

int main() {
  if (rex_plain().rex_nested() != 14)
    return 1;
  if (rex_plain().rex_later() != 4)
    return 2;
  if (rex_derived().rex_sum(4) != 19)
    return 3;
  if (rex_arguments().rex_sum(4) != 19)
    return 4;
  return 0;
}
