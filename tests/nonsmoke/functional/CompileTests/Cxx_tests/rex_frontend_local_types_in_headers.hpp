// Variables with names of local and member types.  Their complete types and the
// written ones differ.
#pragma once

template <typename T, int N> struct row {
  T values[N];
};

template <typename T> struct base {
  typedef T inherited;
};

struct parent : base<int> {
  int use_later_types(int index) {
    const later list[] = {1, 2, 3};
    later more[] = {1, 2, 3}, *element = more;
    constexpr later zero = 0;
    return list[index] + more[index] + *element + zero;
  }
  int use_inherited_type(int index) {
    static const inherited list[] = {4, 5, 6};
    constexpr inherited zero = 0;
    return list[index] + zero;
  }
  typedef int later;
  typedef row<later, 2> pair;
  int use_instantiations(int index) {
    const pair pairs[] = {{{1, 2}}, {{3, 4}}};
    const row<int, 2> rows[] = {{{1, 2}}, {{3, 4}}};
    const row<int, 2> again[] = {{{1, 2}}, {{3, 4}}};
    row<later, 3> other[] = {{{1, 2, 3}}, {{3, 4, 5}}};
    constexpr row<int, 2> constant = {{1, 2}}, constants[] = {constant};
    return pairs[index].values[0] + rows[index].values[1] +
           again[index].values[1] + other[index].values[2] +
           constants[0].values[1] - 2;
  }
};

struct child : parent {
  static const later table[];
  int use_types_of_parent(int index) {
    const later list[] = {7, 8, 9};
    const pair pairs[] = {{{1, 2}}, {{3, 4}}};
    const inherited more[] = {7, 8, 9};
    return list[index] + pairs[index].values[0] + more[index] + table[index];
  }
};

template <typename T> struct dependent {
  T use_local_types(int index) {
    typedef T local;
    const local list[] = {1, 2, 3};
    local more[] = {1, 2, 3};
    constexpr local zero = 0;
    return list[index] + more[index] + zero;
  }
};

namespace names {
typedef int element;
enum kind { zero, one };
inline int use_types(int index) {
  typedef int local;
  const local list[] = {1, 2};
  static const element more[][2] = {{1, 2}, {3, 4}};
  const element *const pointers[] = {list, more[0]};
  return list[index] + more[index][0] + *pointers[index];
}
} // namespace names

inline int use_other_names(int index) {
  using namespace names;
  const element list[] = {1, 2};
  const kind kinds[] = {zero, one};
  const names::element more[] = {1, 2};
  enum choice { yes, no } choices[] = {yes, no};
  struct tag {
    int member;
  } tags[] = {{1}, {2}};
  return list[index] + kinds[index] + more[index] + choices[index] +
         tags[index].member;
}
