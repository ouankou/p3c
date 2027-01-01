// The first header only changes in its #include line.

#include "rex_specializations.h"

int main() {
  const int sum = rex::pick<char, true>::get() + rex::pick<char, false>::get() +
                  rex::pick<char, false, 5>::get() + rex::twice<'a'> +
                  rex::twice<4>;
  return sum == 47 && rex_changed() == 2 ? 0 : 1;
}
