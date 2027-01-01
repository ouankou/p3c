// The analyses for the outliner need the type of a variable: whether it can be
// called, whether its values can be copied, and how it is called.
struct rex_point {
  int rex_x;
  int rex_get() const { return rex_x; }
};

// The class template writes the types of its functions with its own typedefs.
template <typename rex_type> struct rex_list {
  typedef int size_type;
  typedef rex_type value_type;
  typedef rex_type (*function)(rex_type);
  rex_type rex_value;
  size_type rex_size() const { return 3; }
  value_type rex_get() const { return rex_value; }
  static value_type rex_same(value_type rex_other) { return rex_other; }
  function rex_call() { return &rex_same; }
};

static int rex_twice(int rex_value) { return 2 * rex_value; }

template <typename rex_type> static int rex_in_template(rex_type rex_value) {
  int rex_result = 0;
  decltype(rex_value) rex_copy = rex_value;
  decltype(rex_value) rex_copies[2] = {rex_value, 1};
#pragma rose_outline
  {
    rex_type rex_other = rex_copy;
    rex_result += rex_other + rex_copies[1];
  }
  return rex_result;
}

int main() {
  rex_point rex_object = {2};
  decltype(rex_object) rex_same = {3};
  __typeof__(rex_object) rex_third = {4};
  decltype(&rex_twice) rex_function = &rex_twice;
  int rex_result = 0;
#pragma rose_outline
  {
    decltype(&rex_twice) rex_inner = &rex_twice;
    decltype(rex_object) rex_copy = rex_object;
    rex_result = rex_same.rex_get() + rex_third.rex_get() + rex_function(5) +
                 rex_inner(6) + rex_copy.rex_get();
  }
  if (rex_result + rex_in_template(7) != 39)
    return 1;

  rex_list<long> rex_numbers = {2};
#pragma rose_outline
  {
    decltype(rex_numbers.rex_size()) rex_count = rex_numbers.rex_size();
    decltype(rex_numbers.rex_get()) rex_value = rex_numbers.rex_get();
    decltype(rex_numbers.rex_get()) rex_values[2] = {4, 5};
    decltype(rex_numbers.rex_call()) rex_same_number = rex_numbers.rex_call();
    rex_result = rex_count + rex_value + rex_values[1] + rex_same_number(6) +
                 (sizeof(rex_value) == sizeof(long)) +
                 (sizeof(rex_count) == sizeof(int));
  }
  return rex_result == 18 ? 0 : 2;
}
