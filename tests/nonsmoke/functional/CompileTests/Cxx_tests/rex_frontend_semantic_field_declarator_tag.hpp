#ifndef REX_FRONTEND_SEMANTIC_FIELD_DECLARATOR_TAG_HPP
#define REX_FRONTEND_SEMANTIC_FIELD_DECLARATOR_TAG_HPP

// Each field's declarator is the first declaration of a tag, as the
// gl_readdir member of glob.h's glob_t first declares struct dirent.  The
// class is a header class the translation unit uses but does not print.
struct rex_sfdt_holder {
  int (*rex_sfdt_status)(const char *, struct rex_sfdt_status_info *);
  struct rex_sfdt_entry *(*rex_sfdt_read)(void *);
  struct rex_sfdt_direct *rex_sfdt_pointer;
};

#endif
