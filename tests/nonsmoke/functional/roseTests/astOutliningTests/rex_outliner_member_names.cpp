// &type::member and sizeof(type::member) name a member of a class.  They need
// no object, so the outlined code doesn't get the member as a variable.
struct rex_point {
  int rex_x;
  double rex_y;
  static int rex_count;
  int rex_get() { return rex_x; }

  int rex_sizes() {
    int rex_result = 0;
#pragma rose_outline
    {
      rex_result = rex_x + (sizeof(rex_x) == sizeof(int)) +
                   (sizeof(rex_point::rex_y) == sizeof(double)) +
                   (sizeof(this->rex_y) == sizeof(double));
    }
    return rex_result;
  }
};
int rex_point::rex_count = 5;

// Static member function templates
template <typename rex_type> struct rex_functions {
  template <int rex_value> static int rex_constant() { return rex_value; }
  template <int rex_value> static void rex_add(rex_type &rex_sum) {
    rex_sum += rex_value;
  }
  template <typename rex_other> static int rex_size(rex_other);
};
template <typename rex_type>
template <typename rex_other>
int rex_functions<rex_type>::rex_size(rex_other) {
  return sizeof(rex_other);
}

int main() {
  rex_point rex_object = {1, 2.0};
  int rex_result = 0;
#pragma rose_outline
  {
    int *rex_static_member = &rex_point::rex_count;
    int (rex_point::*rex_function)() = &rex_point::rex_get;
    double rex_point::*rex_member = &rex_point::rex_y;
    rex_result = *rex_static_member + (rex_object.*rex_function)() +
                 int(rex_object.*rex_member) +
                 rex_object.*&rex_point::rex_x;
  }
  if (rex_result != 9)
    return 1;

#pragma rose_outline
  {
    rex_result = (sizeof(rex_point::rex_y) == sizeof(double)) +
                 (sizeof(rex_object.rex_x) == sizeof(int)) +
                 (alignof(decltype(rex_point::rex_y)) == alignof(double));
  }
  if (rex_result != 3)
    return 2;

  rex_functions<int> rex_functions_object;
#pragma rose_outline
  {
    int (*rex_pointer)() = &rex_functions<int>::rex_constant<4>;
    rex_result = rex_functions<int>::rex_constant<1>() + rex_pointer() +
                 rex_functions_object.rex_constant<2>() +
                 rex_functions<int>::rex_size('a') +
                 rex_functions<int>::rex_size<char>(1);
    rex_functions<int>::rex_add<10>(rex_result);
    rex_functions_object.rex_add<20>(rex_result);
  }
  if (rex_result != 39)
    return 4;
  return rex_object.rex_sizes() == 4 ? 0 : 3;
}
