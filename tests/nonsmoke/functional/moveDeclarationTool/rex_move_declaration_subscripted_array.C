#include <cstdio>

// Only subscripts use the array, so it moves into the block of its uses.
int rex_subscripted(int n) {
  int rex_moved[4];
  int rex_total = 0;
  if (n > 0) {
    for (int i = 0; i < 4; ++i) {
      rex_moved[i] = i * n;
    }
    rex_total = rex_moved[3];
  }
  return rex_total;
}

// The decayed pointer is read after the block, so the array stays.
int rex_decayed(int n) {
  int rex_kept[4];
  int *rex_view = nullptr;
  if (n > 0) {
    rex_kept[0] = n;
    rex_view = rex_kept;
  }
  return rex_view != nullptr ? rex_view[0] : 0;
}

// An element's address is read after the block, so the array stays.
int rex_element(int n) {
  int rex_held[4];
  int *rex_slot = nullptr;
  if (n > 0) {
    rex_held[1] = n + 1;
    rex_slot = &rex_held[1];
  }
  return rex_slot != nullptr ? *rex_slot : 0;
}

int main() {
  std::printf("%d %d %d\n", rex_subscripted(5), rex_decayed(7), rex_element(9));
  return 0;
}
