// The type between the parentheses of a compound literal keeps the names and
// keywords that the source writes, whatever kind of type it is.
struct rex_x {
  int v;
};
void rex_x(int);
namespace N {
struct S {
  int v;
};
template <class T> struct B {
  T v;
};
typedef S T;
} // namespace N

void use() {
  (void)(struct rex_x){4};
  (void)(const struct rex_x *[2]){0, 0};
  (void)(N::S){1};
  (void)(struct N::S){1};
  (void)(const N::S){1};
  (void)(const N::S *[2]){0, 0};
  (void)(N::S[2]){1, 2};
  (void)(N::S[]){1, 2};
  (void)(N::T){1};
  (void)(N::B<struct rex_x *>){0};
  (void)(N::B<N::S> *[1]){0};
  (void)(int N::S::*[1]){0};
  (void)(N::S * (*[1])(N::S *)){0};
  (void)(decltype(N::S{1})){1};
}
