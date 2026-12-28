// Declarations keep their semicolons when the statement behind them changes.
#include "rex_unparser_declaration_semicolons.h"

#define DECLARE(x) int x
#define ASSERT(x) static_assert(x, "")
#define USE(x) using x
#define NAMES names

namespace names {
int first, second, third;
template <class T> struct base {
  typedef T type;
  T value;
  T get() const { return value; }
};
} // namespace names

DECLARE(from_macro);

int a_rename_me;
ASSERT(true);

int b_rename_me;
USE(names::first);

int c_rename_me;
using names::second, names::third;

int d_rename_me;
namespace alias = names;

int e_rename_me;
static_assert(sizeof(int) >= 2, "size");

int f_rename_me;
using namespace NAMES;

int g_rename_me;

struct derived : public names::base<int> {
  using names::base<int>::value;
  int h_rename_me;
  using names::base<int>::type, names::base<int>::get;
  int i_rename_me;
  static_assert(true, "");
  int j_rename_me;
};

template <class T> struct dependent : public names::base<T> {
  using names::base<T>::value;
  int k_rename_me;
  using typename names::base<T>::type;
  int l_rename_me;
};

int main() {
  using names::first;
  int m_rename_me = 0;
  namespace local = names;
  int n_rename_me = 0;
  using namespace names;
  int o_rename_me = 0;
  ASSERT(true);
  int p_rename_me = 0;
  return m_rename_me + n_rename_me + o_rename_me + p_rename_me;
}
