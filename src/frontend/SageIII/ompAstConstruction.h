#ifndef _OMP_AST_CONSTRUCTION
#define _OMP_AST_CONSTRUCTION

#include "Cxx_Grammar.h"

namespace OmpSupport {

// Replaces the OpenMP and OpenACC pragmas of a file by statements and lowers
// them, as far as the options ask for it. The file can become another one.
void processOpenMP(SgSourceFile *&file);

} // namespace OmpSupport

#endif
