#ifndef OPENMP_DATA_ENVIRONMENT_H
#define OPENMP_DATA_ENVIRONMENT_H

class SgSourceFile;

// Stops the compiler if a "copyprivate" clause has a variable that isn't
// private in the parallel region.
void validateCopyprivateClauses(SgSourceFile *file);

// Adds the clauses for the variables that tasks use without naming them.
void completeTaskDataEnvironments(SgSourceFile *file);

#endif
