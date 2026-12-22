// The outlined block declares a function at block scope, the function's
// first declaration.  The declaration moves into the outlined function; the
// function's definition stays at namespace scope.
int rex_call(void) {
  int rex_result = 0;
#pragma rose_outline
  {
    int rex_answer(int rex_base);
    rex_result = rex_answer(40);
  }
  return rex_result;
}

int rex_answer(int rex_base) { return rex_base + 2; }

int main(void) { return rex_call() == 42 ? 0 : 1; }
