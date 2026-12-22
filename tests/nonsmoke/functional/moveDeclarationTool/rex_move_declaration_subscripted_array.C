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

// An element carries its value into the next iteration, so the array stays
// outside the loop.
int rex_carried_element(int n) {
  int rex_carried[1];
  int rex_sum = 0;
  for (int i = 0; i < n; ++i) {
    rex_carried[0] = i == 0 ? 7 : rex_carried[0] + 1;
    rex_sum += rex_carried[0];
  }
  return rex_sum;
}

// A scalar that carries its value into the next iteration stays as well.
int rex_carried_scalar(int n) {
  int rex_count;
  int rex_sum = 0;
  for (int i = 0; i < n; ++i) {
    rex_count = i == 0 ? 7 : rex_count + 1;
    rex_sum += rex_count;
  }
  return rex_sum;
}

static void rex_throw(int i) {
  if (i >= 0) {
    throw i;
  }
}

// Only a handler uses the element, and a throw from the try block enters that
// handler again on the next iteration, so the array stays outside the loop.
int rex_carried_handler(int n) {
  int rex_caught[1];
  int rex_sum = 0;
  for (int i = 0; i < n; ++i) {
    try {
      rex_throw(i);
    } catch (int) {
      rex_caught[0] = i == 0 ? 7 : rex_caught[0] + 1;
      rex_sum += rex_caught[0];
    }
  }
  return rex_sum;
}

// Each iteration writes the scalar before reading it, so it moves into the
// loop body.
int rex_fresh_scalar(int n) {
  int rex_fresh;
  int rex_sum = 0;
  for (int i = 0; i < n; ++i) {
    rex_fresh = i * 2;
    rex_sum += rex_fresh;
  }
  return rex_sum;
}

int main() {
  std::printf("%d %d %d\n", rex_subscripted(5), rex_decayed(7), rex_element(9));
  std::printf("%d %d %d %d\n", rex_carried_element(3), rex_carried_scalar(3),
              rex_carried_handler(3), rex_fresh_scalar(3));
  return 0;
}
