// Instances of templates for lambdas and unnamed classes, all declared in the
// region. Only names such as decltype(variable) lead to them and their members.

template <typename T> struct rex_box {
  typedef T rex_type;
  typedef int rex_number;
  struct rex_inner {
    int rex_z;
  };
  enum class rex_kind { rex_five = 5 };
  static int rex_count;
  static int rex_twice(int rex_n) { return 2 * rex_n; }
  T rex_item;
};
template <typename T> int rex_box<T>::rex_count = 9;

template <typename T, typename Compare> struct rex_least {
  T rex_value;
  Compare rex_compare;
  void rex_add(T rex_new) {
    if (rex_compare(rex_new, rex_value))
      rex_value = rex_new;
  }
};

// The names of ordinary classes get the qualifiers that the new place needs.
namespace rex_space {
struct rex_plain {
  enum class rex_kind { rex_six = 6 };
  int rex_item;
};
template <typename T> struct rex_bag {
  enum class rex_kind { rex_seven = 7 };
  T rex_item;
};

int rex_members(int rex_sum) {
#pragma rose_outline
  {
    rex_bag<rex_plain> rex_b = {{3}};
    rex_sum += rex_b.rex_item.rex_item + (int)rex_plain::rex_kind::rex_six +
               (int)rex_bag<rex_plain>::rex_kind::rex_seven;
  }
  return rex_sum;
}
} // namespace rex_space

int rex_lambda(int rex_sum) {
#pragma rose_outline
  {
    auto rex_f = [](int rex_n) { return 2 * rex_n; };
    rex_box<decltype(rex_f)> rex_v = {rex_f};
    typedef decltype(rex_v)::rex_type rex_same;
    rex_same rex_g = rex_f;
    auto rex_h = (decltype(rex_v)::rex_type)rex_f;
    auto *rex_new = new decltype(rex_v)::rex_inner{6};
    rex_sum += rex_v.rex_item(1) + rex_g(4) + rex_h(5) + rex_new->rex_z;
    rex_sum += decltype(rex_v)::rex_inner{8}.rex_z;
    rex_sum += static_cast<decltype(rex_v)::rex_number>(4.5);
    rex_sum += (int)decltype(rex_v)::rex_kind::rex_five;
    rex_sum += decltype(rex_v)::rex_count + decltype(rex_v)::rex_twice(5);
    delete rex_new;
  }
  return rex_sum;
}

int rex_argument(int rex_sum) {
#pragma rose_outline
  {
    auto rex_more = [](int rex_a, int rex_b) { return rex_a > rex_b; };
    rex_least<int, decltype(rex_more)> rex_most = {1, rex_more};
    rex_most.rex_add(7);
    rex_most.rex_add(5);
    rex_sum += rex_most.rex_value;
  }
  return rex_sum;
}

int rex_class(int rex_sum) {
#pragma rose_outline
  {
    struct {
      int rex_x;
    } rex_s = {4};
    rex_box<decltype(rex_s)> rex_v = {rex_s};
    struct rex_derived : rex_box<decltype(rex_s)>::rex_inner {
      decltype(rex_v)::rex_number rex_get() const { return rex_z + 1; }
    } rex_d;
    rex_d.rex_z = 2;
    rex_sum += rex_v.rex_item.rex_x + rex_d.rex_get();
  }
  return rex_sum;
}

int main() {
  if (rex_space::rex_members(1) != 17)
    return 1;
  if (rex_lambda(1) != 63)
    return 2;
  if (rex_argument(1) != 8)
    return 3;
  if (rex_class(1) != 8)
    return 4;
  return 0;
}
