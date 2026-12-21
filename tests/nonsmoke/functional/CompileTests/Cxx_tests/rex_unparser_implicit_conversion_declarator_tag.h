// The field's parameter declares `struct rex_tag` in its declarator.  The
// class is not written in the main file, so its declarator tag has no
// written use site there.
struct rex_holder {
  int (*callback)(const char *, struct rex_tag *);
};
