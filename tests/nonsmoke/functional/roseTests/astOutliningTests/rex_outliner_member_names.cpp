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
  return rex_object.rex_sizes() == 4 ? 0 : 3;
}
