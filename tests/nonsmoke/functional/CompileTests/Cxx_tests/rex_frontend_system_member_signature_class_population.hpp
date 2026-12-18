#ifndef REX_FRONTEND_SYSTEM_MEMBER_SIGNATURE_CLASS_POPULATION_HPP
#define REX_FRONTEND_SYSTEM_MEMBER_SIGNATURE_CLASS_POPULATION_HPP

#pragma GCC system_header

struct RexSystemTree {
  template <class X> int find(const X &) const { return 0; }
};

// Like libstdc++'s heterogeneous std::map::equal_range, the member template's
// own declaration names a field of its class.
template <class K> class RexSystemMap {
  RexSystemTree tree;

public:
  template <class X> auto find(const X &x) const -> decltype(tree.find(x)) {
    return tree.find(x);
  }
};

#endif
