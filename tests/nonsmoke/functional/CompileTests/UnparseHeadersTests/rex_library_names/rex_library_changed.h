static int library_rewrite_assignment;
inline int rex_changed_value() {
  library_rewrite_assignment = 1;
  return library_rewrite_assignment;
}
