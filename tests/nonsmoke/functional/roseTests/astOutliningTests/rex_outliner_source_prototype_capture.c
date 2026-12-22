/* The outlined statement captures a parameter whose function-pointer type
   spells its prototype, with a named parameter, in source.  The outliner
   must build its pointer or reference to that type as a new source layer:
   an interned type cannot own the written prototype. */
int (*rex_saved)(int rex_value) = 0;

void rex_store(int (*rex_callback)(int rex_value)) {
#pragma rose_outline
  if (rex_callback != 0)
    rex_saved = rex_callback;
}

int rex_twice(int rex_value) { return 2 * rex_value; }

int main(void) {
  rex_store(rex_twice);
  return rex_saved(21) == 42 ? 0 : 1;
}
