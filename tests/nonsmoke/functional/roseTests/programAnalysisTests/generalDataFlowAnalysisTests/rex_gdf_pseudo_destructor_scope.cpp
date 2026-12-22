// A pseudo-destructor call that spells its scope, p.T::~T(), has a scope
// operator as its callee.  Constant propagation passes through it.
typedef int *rex_gdf_pointer;

int rex_gdf_pseudo_destructor_scope(int input) {
  int value = input;
  rex_gdf_pointer pointer = &value;
  pointer.rex_gdf_pointer::~rex_gdf_pointer();
  return *pointer;
}
