// Included by rex_unparser_lambda_token_frontier.C: the same forms in a header.
inline int h_keep() {
  auto keep = [](int   h_kept) { return h_kept; }; // header unchanged marker
  return keep(1);
}

inline int h_change() {
  int   h_before = 1;
  // header before marker
  auto change = [h_before] {
    int h_rename_me = h_before;
    return h_rename_me;
  };
  return   change();
}
