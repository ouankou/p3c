#include "astQuery.h"

#ifndef OMP_LOWERING_H
#define OMP_LOWERING_H

#include "ASTtools.hh"
#include "ompSupport.h"

#include <functional>

namespace SageInterface {
struct CanonicalLoopHeader;
}
namespace Outliner {
struct OutlinedLocalTypeTemplatePlan;
}

namespace OmpSupport {
extern bool enable_accelerator;

typedef std::map<const SgVariableSymbol *, SgVariableSymbol *>
    VariableSymbolMap_t;

//! The top level interface to translate OpenMP directives
void lower_omp(SgSourceFile *);

//! Makes the OpenMP regions independent of the preprocessor.
void separateFromPreprocessor(SgSourceFile *);

//! Gives the loops of the directives the tests of canonical loops.
void normalizeAssociatedLoops(SgSourceFile *);

//! Takes the attributes of a loop, such as those of `#pragma unroll`, away. The
//! result is null if the loop has none.
SgAttributedStatement *takeLoopAttributes(SgForStatement *loop);
void returnLoopAttributes(SgForStatement *loop,
                          SgAttributedStatement *attributes);

//! Whether the lowering can use vectors for the loops of a simd construct. The
//! innermost index has to be an integer that counts up by one.
bool canUseVectors(SgOmpClauseBodyStatement *simd);

//! Gives the indices of a simd construct, which the program can use after the
//! loop, a lastprivate clause.
void returnIndices(SgOmpClauseBodyStatement *simd);

//! Writes the header of a loop over iterators with built-in operators.
void useBuiltInOperators(SgForStatement *loop);

//! Lets the loops of a directive count elements if their indices are pointers,
//! iterators or values whose type depends on a template parameter.
void numberPointerLoops(SgOmpBodyStatement *directive,
                        const std::vector<SgForStatement *> &loops);

//! Whether a directive applies to the loops below it, which can also come from
//! a directive inside it.
bool hasAssociatedLoops(const SgNode *directive);

size_t countAssociatedLoops(SgOmpBodyStatement *directive);

//! Writes the range-based loops of the directives as loops over iterators.
void replaceRangeLoops(SgSourceFile *);

//! Rewrites the loops of the tile directives, and those of the unroll
//! directives that are inside a directive which needs their loop.
void transformAssociatedLoops(SgSourceFile *);

//! Reports a construct that can't be lowered, and stops.
[[noreturn]] void failUnsupportedClause(SgStatement *directive,
                                        const char *unsupported);

//! Moves the types and prototypes that a function declares, and that a region
//! to be outlined needs, to the scope around the function.
void hoistLocalDeclarations(SgSourceFile *);

//! Gives the bounds of the variable-length arrays in functions that have
//! regions to be outlined variables of their own.
void nameArrayBounds(SgSourceFile *);

//! The unnamed class or enumeration that a type is, or that it points to,
//! refers to or has as elements.  Null if there is none.
SgDeclarationStatement *getUnnamedType(SgType *type);

//! Gives names to the unnamed types of the global variables that OpenMP's
//! outlined functions use, or that another file of a C++ program declares.
void nameVariableTypes(SgSourceFile *file, bool has_other_file);

//! Replaces the members of a class that the clauses of a directive in a member
//! function name with references.
void nameClauseMembers(SgSourceFile *);

//! Is this one of the types that OpenMP calls scalar, apart from pointers?
bool isScalarOrEnum(SgType *type);

//! Does a variable keep the value of its initializer?
bool isConstant(SgInitializedName *variable);

//! The variable of a part of an array, and the subscripts from the first
//! dimension on.
SgVarRefExp *findArrayPart(SgExpression *part,
                           std::vector<SgPntrArrRefExp *> &subscripts);

//! Replaces a variable in the data environments of the tasks below a node.
void replaceTaskVariable(SgNode *root, SgInitializedName *variable,
                         SgInitializedName *replacement);

//! Whether the lowering moves the region of a directive to another function.
bool isOutlinedRegion(SgStatement *directive);

void analyze_omp(SgSourceFile *);

//! Return true when an OpenMP statement is a syntax-only construct selector
//! owned by a MATCH/WHEN clause rather than an executable AST statement.
bool isOmpContextSelectorMetadataDirective(const SgNode *);

//! Return the exact source-language identifier for one LLVM OpenMP runtime
//! entry point, which is the ABI spelling itself. Non-__kmpc names are
//! contract violations.
std::string getKmpcRuntimeFunctionName(const std::string &abiName);

//! Insert #include "xxx.h", the interface of a runtime library to the compiler

void insertAcceleratorInit(SgSourceFile *);

//! Translate omp parallel
void transOmpParallel(SgNode *node);

//! Translate omp sections
void transOmpSections(SgNode *node);

//! Translate omp task
void transOmpTask(SgNode *node);
void retireConsumedOmpDirective(SgStatement *directive);

//! Put the body of a directive in its place.
void replaceOmpDirectiveWithBody(SgOmpBodyStatement *target,
                                 const char *contract);

//! Replace the metadirectives with the variants that the program can choose.
void replaceMetadirectives(SgSourceFile *);

//! Remove the directives that only tell the compiler something, and show the
//! messages of the error directives that are meant for it.
void lowerUtilityDirectives(SgSourceFile *file);

//! Let the running program show the message of an error directive.
void transOmpError(SgOmpErrorStatement *directive);

//! Put a block in the place of a directive.  The directive stays in the block
//! while the caller fills it, since clauses look up names from there.
SgBasicBlock *replaceByBlock(SgStatement *directive);

//! Replace a directive with its region, in which the variables of the clauses
//! are copies. A variable can tell whether the region has the last iteration of
//! a loop.
SgBasicBlock *replaceByRegion(SgOmpClauseBodyStatement *directive,
                              SgVariableDeclaration *is_last = nullptr);

//! Detach the body of a directive.
SgStatement *takeBody(SgOmpClauseBodyStatement *directive);

//! Create a directive for the region of another one, at its source position.
void initializeDirective(SgOmpClauseBodyStatement *directive, SgStatement *body,
                         const SgOmpClauseBodyStatement *source);

//! Create tasks for the iterations of a taskloop construct.
void createLoopTasks(SgOmpTaskloopStatement *taskloop);

//! The type of a comparison
SgType *exactLogicalResultType();

//! The bounds of a loop as the LLVM OpenMP runtime takes them: signed, with an
//! inclusive upper bound
struct KmpcLoopBounds {
  SgExpression *lower = nullptr;
  SgExpression *upper = nullptr;
};
KmpcLoopBounds
buildKmpcLoopBounds(const SageInterface::CanonicalLoopHeader &header);

//! The value that a loop adds to its index. An unsigned stride would make the
//! arithmetic with it unsigned, so convert it to the signed type.
SgExpression *buildSignedStride(SgExpression *stride, bool increasing,
                                SgType *signed_type);

//! Address the elements of arrays with variable bounds in a target region
//! through one dimension.
void flattenVariableArrays(SgOmpClauseBodyStatement *target);

//! Record the source line of a directive for the runtime. Copies of the
//! directive have no source position, but keep the record.
void preserveSourceContext(SgOmpExecStatement *directive);

//! Wait for the tasks that a directive depends on.  The directive itself then
//! runs at once, also if it has a nowait clause.
void waitForDependences(SgStatement *directive);

//! An atomic compare construct asks whether its object and another value have
//! the same representation: 0.0 and -0.0 differ, and a NaN is equal to itself.
void compareRepresentations(SgStatement *body);

//! Return the operand of the implicit conversions around an expression.
SgExpression *withoutConversions(SgExpression *expression);

//! Builds an array type again for the element type that `change` returns.  The
//! qualifiers of an array are those of its elements.  Any other type is changed
//! itself.
SgType *changeElementType(SgType *type,
                          const std::function<SgType *(SgType *)> &change);

using ASTtools::separateDeclarations;

//! Return the group that shares the storage class of a variable, if any.
//! Functions keep their own, so a group that has one is separated first:
//!   static int counter, helper(void);
SgDeclarationGroupStatement *
getVariableGroup(SgVariableDeclaration *declaration);

//! Turn the definition of a global variable into a declaration.
void declareExternally(SgVariableDeclaration *declaration);

//! The same for a static member, too, which its class declares.
void removeDefinition(SgVariableDeclaration *declaration);

//! Can only one file use a variable or a function under its name?
bool hasInternalLinkage(SgVariableDeclaration *declaration);
bool hasInternalLinkage(SgFunctionDeclaration *function);
//! Is a function static, apart from members of classes?  The first declaration
//! can say that for its definition.
bool isStaticFunction(SgFunctionDeclaration *function);
//! Is a function inline?  In C++, the first declaration can say that for the
//! others.
bool isInlineFunction(SgFunctionDeclaration *function);
//! Does a declaration belong to an unnamed namespace, by its place or its type?
bool isInUnnamedNamespace(SgNode *node);

//! Turn the explicit instantiations that a copy of a C++ source file defines
//! into declarations, and for a device the static functions, too.  Kernels
//! can't call functions of the program, and what they call can be missing in
//! the copy.  Copies of constructor functions become ordinary functions in C,
//! too.
void declareFunctionsExternally(SgSourceFile *file, bool is_device);

//! Make the constants of a C++ source file that other files can use, and whose
//! values constant expressions can need, inline.  A copy of the file can then
//! define them, too, and compilers keep one object.
void defineConstantsInline(SgSourceFile *file);

//! Turn the global variables that a copy of the source file defines into
//! declarations, unless each file has its own.
void declareVariablesExternally(SgSourceFile *file, bool is_device);

//! Keep a copy of the source file from creating instances of variable templates
//! and static members whose initializers call functions.
void declareInstancesExternally(SgSourceFile *file);

//! Return whether a node belongs to a declaration that the file doesn't show.
//! It shows the function of a lambda as a part of the lambda.
bool hasAuxiliaryOwner(const SgNode *node);

//! Give the unnamed namespaces of a C++ source file a name, so that copies of
//! the file can use the same members.
void nameUnnamedNamespaces(SgSourceFile *file);

//! Let a source file and a copy of it for the host, which defines some
//! outlined functions, use the same static variables and functions.  The map
//! leads from the declarations of the copy to those of the source file.
void shareStatics(SgSourceFile *source, SgSourceFile *outlined,
                  const std::vector<SgFunctionDeclaration *> &functions,
                  const std::map<SgNode *, SgNode *> &originals,
                  bool is_hidden);

//! Lower an atomic construct of a target region.
void lowerKernelAtomic(SgOmpAtomicStatement *directive);

//! Return whether lowerKernelAtomic can lower a construct.
bool isSupportedKernelAtomic(SgOmpAtomicStatement *directive);

//! Return whether a variable of a construct is firstprivate and lastprivate.
bool copiesInAndOut(SgOmpClauseBodyStatement *target);

//! Return whether a directive in a loop or in sections can cancel them.
bool canBeCanceled(SgStatement *construct);

//! Let the threads leave a parallel region that is canceled. Return whether
//! that can happen.
bool cancelRegion(SgOmpParallelStatement *region);

//! Let a task end if its taskgroup is canceled.
void cancelTask(SgOmpTaskStatement *task);

//! Let the threads leave the code of a loop or of sections, which is in a
//! block. The runtime hands out the chunks of a loop, if there are any.
void cancelWorksharing(SgStatement *code, SgWhileStmt *chunks,
                       SgBasicBlock *block);

//! Build the barrier at the end of a loop or of sections that can be canceled.
SgStatement *buildEndOfCancellation(SgOmpClauseBodyStatement *construct,
                                    SgScopeStatement *scope);

//! The loops that a loop directive is about, the outer ones first
std::vector<SgForStatement *>
getAffectedForLoops(SgOmpClauseBodyStatement *directive);

//! Lower the ordered clause with a parameter of a loop, and the ordered
//! directives that belong to it.  Tell whether there are any.
bool lowerDoacross(SgOmpForStatement *target);

//! Return what the lowering can't do with a cancellation, or null.
const char *unsupportedCancellation(SgOmpExecStatement *directive);

//! The constructs that a directive consists of, the outer ones first
enum LeafConstruct : unsigned {
  kTarget = 1,
  kTeams = 2,
  kDistribute = 4,
  kParallel = 8,
  kFor = 16,
  kMasked = 32,
  kTaskloop = 64,
  kSimd = 128,
  kLoop = 256
};

//! The constructs of a directive, or 0 for one that is never combined
unsigned leafConstructs(const SgNode *directive);

//! Create the directive that consists of these constructs. The result is null
//! if OpenMP has none.
SgOmpClauseBodyStatement *buildDirective(unsigned constructs);

//! Give the clauses of a directive to those that take its place, the outer ones
//! first. It can be one of them.
void separateClauses(SgOmpClauseBodyStatement *source,
                     const std::vector<SgOmpClauseBodyStatement *> &parts);

//! Replace loop constructs with the ones that they stand for, and combined
//! directives with the same ones without simd.
void chooseConstructs(SgSourceFile *file);

//! Replace the combined directives for the host with one directive for each
//! construct. Only `distribute parallel for` stays together.
void separateConstructs(SgSourceFile *file);

//! Let the threads of a team share a part of the loop that the team got.
void shareAmongThreads(SgOmpDistributeParallelForStatement *distribute,
                       SgForStatement *part);

//! Copy the variables to the device and back if no clause does so.
void mapVariables(SgOmpClauseBodyStatement *target,
                  const SgInitializedNamePtrList &variables);

//! Translate omp for loops
void transOmpLoop(SgNode *node, bool has_dependences = false);

//! Typed allowlists for the structural path from an OpenMP directive's exact
//! body edge to its associated loop.  Worksharing and SIMD constructs permit
//! only transparent singleton basic blocks.  Loop transformations additionally
//! permit nested, supported loop-transformation directives; semantic OpenMP
//! regions and attributed statements are never transparent wrappers.
enum class AssociatedLoopPathContract {
  Worksharing,
  LoopTransformation,
  Simd,
  Target
};

//! Return the one exact loop owned by `directive` through `expected_root`.
//! Every structural edge must be unique and parent-consistent, and every
//! wrapper must be admitted by `path_contract`.  Malformed, ambiguous,
//! cyclic, attributed, or semantically different wrapper paths are hard
//! errors.
SgStatement *requireExactAssociatedLoop(
    SgOmpBodyStatement *directive, SgStatement *expected_root,
    AssociatedLoopPathContract path_contract, const char *contract);
SgForStatement *requireExactAssociatedForLoop(
    SgOmpBodyStatement *directive, SgStatement *expected_root,
    AssociatedLoopPathContract path_contract, const char *contract);

//! Evaluate a language-valid, target-ABI integral constant and require it to be
//! in [1, maximum].  Unsupported, malformed, volatile, cyclic, or undefined
//! constant expressions are hard errors; no textual parsing or fallback value
//! is permitted.
unsigned long long requireExactPositiveIntegralConstant(
    SgExpression *expression, unsigned long long maximum, const char *contract);

//! Require `expression` to be one language-valid target-ABI integral constant
//! expression.  This is a proof-only API: every runtime expression is a hard
//! contract violation.
void requireExactIntegralConstantExpression(SgExpression *expression,
                                            const char *contract);

//! Translate omp barrier
void transOmpBarrier(SgNode *node);

//! Translate omp flush
void transOmpFlush(SgNode *node);

//! Translate omp taskwait
void transOmpTaskwait(SgNode *node);
void transOmpTaskgroup(SgNode *node);
void transOmpTaskloop(SgNode *node);

//! Translate the ordered directive (not the ordered clause)
void transOmpOrdered(SgNode *node);
//! Translate omp atomic
void transOmpAtomic(SgNode *node);
//! Translate omp critical
void transOmpCritical(SgNode *node);
//! Translate omp master
void transOmpMaster(SgNode *node);

//! Translate omp scope
void transOmpScope(SgNode *node);
//! Translate omp single
void transOmpSingle(SgNode *node);
//! Check whether a SgNode is inside omp target
bool isInOmpTargetRegion(SgStatement *node);

//! Translate omp simd
void transOmpSimd(SgNode *node);

//! Translate omp unroll
void transOmpUnroll(SgNode *node);

//! Analysis helpers
void createOmpStatementTree(const std::vector<SgNode *> &directives);
SgStatement *getOmpParent(SgStatement *node);
void setOmpRelationship(SgStatement *parent, SgStatement *child);

//! A helper function to generate implicit or explicit task for either omp
//! parallel or omp task
// It calls the ROSE AST outliner internally.
SgFunctionDeclaration *generateOutlinedTask(
    SgNode *node, std::string &wrapper_name, ASTtools::VarSymSet_t &syms,
    ASTtools::VarSymSet_t &pdSyms3,
    Outliner::OutlinedLocalTypeTemplatePlan &local_type_template_plan,
    bool insert_runtime_ids = true);

//! Translate OpenMP variables associated with an OpenMP pragma, such as
//! private, firstprivate, lastprivate, reduction, etc. bb1 is the translation
//! generated code block in which the variable handling statements will be
//! inserted. last_iter is the variable that the runtime sets in the thread that
//! runs the last iteration, needed for lastprivate. withinAcceleratorModel
//! means if we only translate private() variables, used to support accelerator
//! model
ROSE_DLL_API void transOmpVariables(SgStatement *ompStmt, SgBasicBlock *bb1,
                                    SgVariableDeclaration *last_iter = NULL,
                                    bool withinAcceleratorModel = false);

//! The value of a variable that a clause names. An outlined function may reach
//! it through a pointer.
SgExpression *buildClauseVariableValue(SgVariableSymbol *symbol);

//! Collect all variables from OpenMP clauses associated with an omp statement:
//! private, reduction, etc
ROSE_DLL_API SgInitializedNamePtrList
collectAllClauseVariables(SgStatement *clause_stmt);

//! Collect variables from a particular type of OpenMP clauses associated with
//! an omp statement: private, reduction, etc
ROSE_DLL_API SgInitializedNamePtrList
collectClauseVariables(SgStatement *clause_stmt, const VariantT &vt);

//! Collect variables from given types of OpenMP clauses associated with an omp
//! statement: private, reduction, etc
ROSE_DLL_API SgInitializedNamePtrList
collectClauseVariables(SgStatement *clause_stmt, const VariantVector &vvt);

//! Collect expression from given types of OpenMP clauses associated with an omp
//! statement: private, reduction, etc
ROSE_DLL_API SgExpression *getClauseExpression(SgStatement *clause_stmt,
                                               const VariantVector &vvt);

//! Return whether a variable is shared in a construct that has no enclosing one
//! and no clause for it.
bool isSharedByDefaultInOrphanedConstruct(const SgInitializedName *init_var);

//! Check if a variable is in a variable list of a given clause type
ROSE_DLL_API bool isInClauseVariableList(SgInitializedName *var,
                                         SgOmpClauseBodyStatement *clause_stmt,
                                         const VariantT &vt);

//! Check if a variable is in variable lists of given clause types
ROSE_DLL_API bool isInClauseVariableList(SgInitializedName *var,
                                         SgOmpClauseBodyStatement *clause_stmt,
                                         const VariantVector &vvt);

//! Replace references to oldVar within root with references to newVar, return
//! the number of references replaced.
ROSE_DLL_API int replaceVariableReferences(SgNode *root,
                                           SgVariableSymbol *oldVar,
                                           SgVariableSymbol *newVar);

//! Replace variable references within root based on a map from old symbols to
//! new symbols
ROSE_DLL_API int replaceVariableReferences(SgNode *root,
                                           VariableSymbolMap_t varRemap);
//! Replace all variable references in a set by pointers to the variable
int replaceVariablesWithPointerDereference(SgNode *root,
                                           std::set<SgVariableSymbol *> &vars);

//! Add a variable into a non-reduction clause of an OpenMP statement, create
//! the clause transparently if it does not exist
ROSE_DLL_API void addClauseVariable(SgInitializedName *var,
                                    SgOmpClauseBodyStatement *clause_stmt,
                                    const VariantT &vt);

//! Build a non-reduction variable clause for a given OpenMP directive. It
//! directly returns the clause if the clause already exists
ROSE_DLL_API SgOmpVariablesClause *
buildOmpVariableClause(SgOmpClauseBodyStatement *clause_stmt,
                       const VariantT &vt);

//! Remove one or more clauses of type vt
ROSE_DLL_API int removeClause(SgStatement *clause_stmt, const VariantT &vt);

//! Check if an OpenMP statement has a clause of type vt
ROSE_DLL_API bool hasClause(SgStatement *clause_stmt, const VariantT &vt);

//! Get OpenMP clauses from an eligible OpenMP statement
ROSE_DLL_API Rose_STL_Container<SgOmpClause *>
getClause(SgStatement *clause_stmt, const VariantT &vt);

//! The value of a type that a reduction operator starts from: it changes no
//! other value.
ROSE_DLL_API SgExpression *
createInitialValueExp(SgOmpClause::omp_reduction_identifier_enum r_operator,
                      SgType *type, SgNode *context);

//! Patch up private variables for omp for of entire file. The reason is that
//! loop indices should be private by default and this function will make this
//! explicit
ROSE_DLL_API void patchUpPrivateVariables(SgFile *);

//! Patch up private variables for omp for. The reason is that loop indices
//! should be private by default and this function will make this explicit
ROSE_DLL_API void patchUpPrivateVariables(SgStatement *omp_loop);

//! Collect threadprivate variables within the current project, return a set to
//! avoid duplicated elements. No input parameters are needed since it finds
//! match from memory pools
std::set<SgInitializedName *> collectThreadprivateVariables();

//! Check if a variable is a threadprivate variable. It will search for all
//! threadprivate directives to find the answer.
ROSE_DLL_API bool isThreadprivate(SgSymbol *var);

//! Return the data sharing attribute type of a variable, specified as a symbol
//! and an anchor node (Must be the inner most node associated with the variable
//! reference, e.g. a SgVarRefExp, SgVariableDeclaration, etc) Possible returned
//! values include: e_shared, e_private,  e_firstprivate,  e_lastprivate,
//! e_reduction, e_threadprivate, e_copyin, and e_copyprivate.
ROSE_DLL_API omp_construct_enum getDataSharingAttribute(SgSymbol *var,
                                                        SgNode *anchor_node);

//! Return the OpenMP data sharing attribute type of a variable reference
ROSE_DLL_API omp_construct_enum getDataSharingAttribute(SgVarRefExp *varRef);

//! Check if a variable access is a shared access , assuming it is already
//! within an OpenMP region.
ROSE_DLL_API bool isSharedAccess(SgVarRefExp *varRef);

ROSE_DLL_API void
markImplicitTargetMapVariable(SgOmpClauseBodyStatement *target,
                              SgInitializedName *var);
ROSE_DLL_API bool
isImplicitTargetMapVariable(const SgOmpClauseBodyStatement *target,
                            const SgSymbol *sym);
ROSE_DLL_API void clearImplicitTargetMapVariables();
void transOmpCollapse(SgStatement *node);

// Return whether a region can change a variable.  The index of a loop doesn't
// count because every thread has its own one.
bool mayChange(SgStatement *region, SgInitializedName *variable);
} // end namespace OmpSupport

#endif // OMP_LOWERING_H
