/* A struct or enum first declared in a variable's declarator belongs to the
   variable, at file scope and in a function. */
extern int (*rex_dto_callback)(struct rex_dto_state *, enum rex_dto_mode *);
static int (*rex_dto_table[2])(const struct rex_dto_entry *);

int main(void) {
  static int (*rex_dto_local)(struct rex_dto_inner *);
  int (*rex_dto_other)(struct rex_dto_outer *, enum rex_dto_kind *) = 0;
  return rex_dto_local != 0 || rex_dto_other != 0 || rex_dto_table[0] != 0;
}
