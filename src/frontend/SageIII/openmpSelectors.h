#ifndef OPENMP_SELECTORS_H
#define OPENMP_SELECTORS_H

#include "openmpClauses.h"

// The context selector of a "when" or "match" clause
SgOmpContextSelectorSetPtrList
buildOpenMPSelectorSets(const RoupOmpSelector &tree,
                        const OpenMPClauses &clauses);

#endif
