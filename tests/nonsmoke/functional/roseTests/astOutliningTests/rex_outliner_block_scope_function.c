/* The outlined block declares a function at block scope, the function's
   first declaration.  The declaration moves into the outlined function; the
   function's definition stays at file scope. */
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

/* The block uses a function that is declared outside of it, with an
   assembler name and an attribute. */
int rex_call_by_assembler_name(void) {
  int rex_result = 0;
  {
    int rex_other_name(int rex_base) __asm__("rex_answer")
        __attribute__((pure));
#pragma rose_outline
    {
      rex_result = rex_other_name(50);
    }
  }
  return rex_result;
}

/* The outlined function gets the addresses of variables that a register could
   hold. */
int rex_registers(register int rex_first) {
  register int rex_second = 2, rex_third = 3;
#pragma rose_outline
  {
    rex_first += rex_second * rex_third;
    rex_second = 0;
  }
  return rex_first + rex_second;
}

/* A variable that names its register can share the declaration. */
int rex_named_register(void) {
#ifdef __x86_64__
  register int rex_fixed __asm__("r12") = 4, rex_value = 1;
#else
  register int rex_fixed = 4, rex_value = 1;
#endif
#pragma rose_outline
  {
    rex_value += 2;
  }
  return rex_fixed + rex_value;
}

int main(void) {
  return rex_call() == 42 && rex_call_by_assembler_name() == 52 &&
                 rex_registers(1) == 7 && rex_named_register() == 7
             ? 0
             : 1;
}
