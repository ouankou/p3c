#ifndef OPENMP_VARIANT_FUNCTIONS_H
#define OPENMP_VARIANT_FUNCTIONS_H

#include <vector>

class SgPragmaDeclaration;
class SgSourceFile;

// "#pragma omp begin declare variant" and its end
struct VariantRegion {
  SgPragmaDeclaration *begin;
  SgPragmaDeclaration *end;
};

// The functions that a C program defines in these regions are variants of the
// functions with the same names. The frontend doesn't know the regions: for it,
// the first definition of a name is the function. Makes the names refer to the
// functions outside of the regions, and stops the compiler if a function has
// several definitions there.
void separateVariants(SgSourceFile *file,
                      const std::vector<VariantRegion> &regions);

#endif
