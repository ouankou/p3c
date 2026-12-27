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

// The block uses a function that is declared outside of it, with an
// assembler name and an attribute.
int rex_call_by_assembler_name(void) {
  int rex_result = 0;
  {
    int rex_other_name(int rex_base) __asm__("_Z10rex_answeri")
        __attribute__((pure));
#pragma rose_outline
    {
      rex_result = rex_other_name(50);
    }
  }
  return rex_result;
}

int main(void) {
  return rex_call() == 42 && rex_call_by_assembler_name() == 52 ? 0 : 1;
}
