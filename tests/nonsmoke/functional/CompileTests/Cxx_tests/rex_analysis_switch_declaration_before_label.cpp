// A switch body can declare a variable before its first case label.
// Control flow never reaches that declaration, but every label after it can
// use the variable.

int rex_switch(int c) {
  switch (c) {
    int x;
  case 1:
    x = 2;
    return x;
  case 2:
    x = 3;
    return x + 1;
  }
  return 0;
}

int main() { return rex_switch(1) == 2 ? 0 : 1; }
