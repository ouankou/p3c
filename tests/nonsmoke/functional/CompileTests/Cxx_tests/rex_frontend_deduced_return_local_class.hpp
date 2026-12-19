#ifndef REX_FRONTEND_DEDUCED_RETURN_LOCAL_CLASS_HPP
#define REX_FRONTEND_DEDUCED_RETURN_LOCAL_CLASS_HPP

inline auto make_header_local() {
  struct HeaderLocal {
    int value;
    HeaderLocal(int v) : value(v) {}
  };
  return HeaderLocal(2);
}

#endif
