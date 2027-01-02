/**
 *  \file Outliner.hh
 *
 *  \brief An outlining implementation.
 *
 *  \author Chunhua Liao <liaoch@llnl.gov>, Richard Vuduc <richie@llnl.gov>
 *
 *  This implementation is based largely on the code by Liao for the
 *  ROSE OpenMP_Translator project. Vuduc extended the code to handle
 *  additional cases and use an alternative calling convention for
 *  functions.
 *
 *  \todo Outline: arbitrary lists of statements taken from a single
 *  SgBasicBlock.
 */

#if !defined(INC_LIAOUTLINER_HH)
#define INC_LIAOUTLINER_HH

#include "ASTtools.hh"

#include "VarSym.hh"

#include "sageInterface.h"

#include <cstddef>

#include <cstdlib>

#include <map>

#include <set>

#include <string>

#include <vector>
//! \name Forward declarations to relevant Sage classes.
//@{
class SgProject;
class SgFunctionDeclaration;
class SgStatement;
class SgPragmaDeclaration;
//@}

namespace Outliner {
// Exact source capture identities and their published formal parameters.
// Names are output spelling; consumers must use these bindings for semantics.
using OutlinedFunctionParameterBindings =
    std::map<const SgVariableSymbol *, SgInitializedName *>;

//! How many dereferences lead from a variable to the value of the captured
//! variable that it stands for in an outlined function; 0 for other variables.
ROSE_DLL_API std::size_t capturedValueDepth(const SgInitializedName *variable);

//! Whether the outliner made a variable to reach a captured object, or the
//! object of a member function.  Such a pointer never changes.
bool isCapturePointer(const SgInitializedName *variable);

//! Note the variable that replaces the this pointer in outlined functions.
void addThisPointer(const SgInitializedName *variable);

//! Note a constant variable that is a bound of variable-length arrays.  An
//! outlined function has the value under the same name, for its own types.
void addArrayBound(const SgInitializedName *variable);
bool isArrayBound(const SgInitializedName *variable);

//! Whether a type has such a bound.  Signatures and structures can't use it.
bool namesArrayBound(SgType *type);

//! Add the bounds in the types of captured variables to these variables.
void addArrayBounds(const SgStatement *region, ASTtools::VarSymSet_t &symbols);

//! Remove the preprocessor's conditionals that have lines in regions, and their
//! inactive code.  The regions keep the code that the preprocessor chose.
void removeConditionals(const std::vector<SgStatement *> &regions);

//! Write what macros stand for in the functions around regions if other
//! functions can't use them, and keep the definitions of macros in a region
//! behind it.
void separateMacros(const std::vector<SgStatement *> &regions);

//! Make the code that the functions around regions include inside of their
//! bodies a part of the source file.  The files of `#include`s aren't written,
//! so changes of their statements would be lost.
void takeIncludedCode(const std::vector<SgStatement *> &regions);

//! Replace the uses that only read a constant of a function with its
//! initializer, in regions to be outlined and what can move with them.
void useConstantValues(const std::vector<SgStatement *> &regions);

//! Let a type stand for another one in a copy map.
void bindType(SgType *type, SgType *result, SgCopyHelp &bindings);

//! Replace the types that the nodes of a tree use according to a copy map.
void projectTypes(SgNode *root, SgCopyHelp &bindings);

//! Remove the signature that the source writes for a function, so that only its
//! type is left.
void forgetWrittenSignature(SgFunctionDeclaration *function);

//! Stops because a block has to declare a function with C linkage, and isn't in
//! an `extern "C"`.  A block can't have one of its own.
[[noreturn]] void refuseCLinkage(SgFunctionDeclaration *function);

//! Keep what is noted about variables for the copies of them.  The copies can
//! also replace the variables.
void copyCaptures(const SgCopyHelp::copiedNodeMapType &copies, bool replace);

//! Another variable can get the address of one that is deleted.
void forgetCaptures(SgNode *root);

void clearCaptures();

//! Whether a reference is an item of a clause that lists variables.  Such a
//! reference names a variable and never becomes a dereference.
bool isClauseVariableName(const SgVarRefExp *reference);

//! A type that only the function around the region can name.  The outlined
//! function gets it as a template argument.
struct OutlinedLocalTypeTemplateEntry {
  //! How the function around the region writes the type
  SgType *argument = nullptr;
  //! The captured variables that have the type
  std::set<const SgInitializedName *> variables;
  //! The types that the region writes and that become the parameter
  std::vector<SgType *> types;
  SgTemplateParameter *parameter = nullptr;
  SgType *defining_parameter_type = nullptr;
  SgFunctionDeclaration *owning_function = nullptr;
  std::size_t template_parameter_index = 0;
};

struct OutlinedLocalTypeTemplatePlan {
  std::vector<OutlinedLocalTypeTemplateEntry> entries;
};

inline bool isValidOutliningScope(const SgScopeStatement *scope) {
  if (scope == nullptr) {
    return false;
  }
  return isSgGlobal(scope) != nullptr;
}

//! A set of flags to control the internal behavior of the outliner
//
// Default behavior
// ----------------------------------
// if none of the flags are set to true, the default behavior is:
// * all variables are passed by references whenever possible by default
// (pointer types, and pointer dereferencing)
// * function parameter packing is needed to transfer the value of parameter to
// a local declaration

// default behavior + variable cloning
// Using variable cloning(temp variable) to reduce the uses of pointer
// dereferencing in computation kernels.
// Details are in the paper: Chunhua Liao, Daniel J. Quinlan, Richard Vuduc, and
// Thomas Panas. 2009. Effective source-to-source outlining to support whole
// program empirical optimization. In Proceedings of the 22nd international
// conference on Languages and Compilers for Parallel Computing (LCPC'09).
ROSE_DLL_API extern bool
    temp_variable; // Use temporary variables to reduce the uses of pointer
                   // dereferencing. Activated by -rose:outline:temp_variable

// -----------------------------------
// Method 1: classic outlining behavior:
// Each parameter represents a single variable being passed in/out the outlined
// function. No parameter wrapping Use parameters of the outlined function
// directly in the function,  no local declaration/copying of parameter is
// needed . Side effect analysis is used for deciding on pass-by-value
// (readOnly) and pass-by-ref,
ROSE_DLL_API extern bool enable_classic;
// -----------------------------------
// Method 2: using a wrapper (array of pointers vs. structure of flexible typed
// members) use a wrapper for all variables or one parameter for a variable or a
// wrapper for all variables
ROSE_DLL_API extern bool
    useParameterWrapper; // use an array of pointers wrapper for parameters of
                         // the outlined function. all things are passed by
                         // pointers (addressOf) by default
ROSE_DLL_API extern bool
    useStructureWrapper; // use a structure-type wrapper for parameters of the
                         // outlined function, this is a sub option for
                         // useParameterWrapper. false means using array, true
                         // means using structure (the same as
                         // useParameterWrapper).
// turned on by command line option:   -rose:outline:parameter_wrapper

//---------------------------------others ---------------------
ROSE_DLL_API extern bool
    preproc_only_; // preprocessing only, -rose:outline:preproc-only
ROSE_DLL_API extern bool
    useNewFile; // Generate the outlined function into a separated new source
                // file -rose:outline:new_file
ROSE_DLL_API extern bool
    copy_origFile; // when generating the new file to store outlined function,
                   // copy entire original file to it.
ROSE_DLL_API extern std::vector<int>
    lines; // line positions of outlining targets, given by command line option
           // -rose:outline:line for each
ROSE_DLL_API extern bool enable_debug; // output debug information for outliner
ROSE_DLL_API extern bool exclude_headers; // exclude headers from the new file
                                          // containing outlined functions
ROSE_DLL_API extern bool
    enable_liveness; // enable liveness analysis to reduce restoring statements
                     // when temp variables are used
ROSE_DLL_API extern bool
    use_dlopen; // Outlining the target to a separated file and calling it using
                // a dlopen() scheme. It turns on useNewFile.
                // The library uses the functions and variables of the program,
                // so the program must be linked with -rdynamic.
// Note that use_dlopen_simple is treated as a suboption under use_dlopen.
// So we must turn on use_dlopen if use_dlopen_simple is turned on!
ROSE_DLL_API extern bool
    use_dlopen_simple; // Outlining the target to a separated file and calling
                       // it using a dlopen() scheme. It turns on useNewFile.
                       // Additionally using a simple call convention through
                       // findAndCallFunctionUsingDlopen

ROSE_DLL_API extern bool
    enable_template; // Enabling outlining code blocks inside template functions
ROSE_DLL_API extern bool
    select_omp_loop; // Find OpenMP for loops and outline them. This is used for
                     // testing purposes.

ROSE_DLL_API extern std::string
    output_path; // where to save the new file containing the outlined function

// DQ (3/19/2019): Suppress the output of the #include "autotuning_lib.h" since
// some tools will want to define there own supporting libraries and header
// files.
ROSE_DLL_API extern bool
    suppress_autotuning_header; // when generating the new file to store
                                // outlined function, suppress output of
                                // #include "autotuning_lib.h".

//! Constants used during translation
// A support lib's header name
// const std::string AUTOTUNING_LIB_HEADER="autotuning_lib.h";
const std::string AUTOTUNING_LIB_HEADER =
    "outlining_lib.h"; // we moved the lib to be inside of rose/src and renamed
                       // it.
// the lib function call to find a specified function pointer
const std::string FIND_FUNCP_DLOPEN = "findFunctionUsingDlopen";
// Find and call a function through dlopen, using a single function call to
// implement all logic of parameter packing, lib existence checking etc.
const std::string FIND_AND_CALL_FUNCP_DLOPEN = "findAndCallFunctionUsingDlopen";

//! Establish the runtime-header dependency required by a generated dlopen call.
//! Source directives for a separately compiled outlined-function library must
//! be captured first so this call-site-only dependency cannot leak into it.
void ensureDlopenSupportHeaderInCallSite(SgScopeStatement *scope);

const std::string DEFAULT_OUTPUT_PATH = "/tmp";

// If this variable has non empty value, we use it as the name for a single .so
// file including all outlined functions from multiple files An example value of
// this variable can be "master_shared_library.so" output_path specifies the
// path to this file.
ROSE_DLL_API extern std::string MASTER_SHARED_LIB_NAME;

//! Stores the main results of an outlining transformation.
struct Result {
  //! The outlined function's declaration and definition.
  SgFunctionDeclaration *decl_ = nullptr;

  //! A call statement to invoke the outlined function.
  SgStatement *call_ = nullptr;

  ROSE_DLL_API Result(void); //! Sets all fields to 0

  ROSE_DLL_API
  Result(SgFunctionDeclaration *, SgStatement *);

  ROSE_DLL_API Result(const Result &);   //! Copy constructor.
  ROSE_DLL_API ~Result(void) = default;  //! Shallow; does not delete fields.
  ROSE_DLL_API bool isValid(void) const; //! Returns true iff result is usable
};

/** Validate and adjust analysis settings.
 *
 *  This function should be called after changing analysis settings (directly or
 * via command-line parsing) to ensure they are all in a consistent state before
 * any analysis is performed.
 *
 *  @todo Ideally this should happen automatically by those functions that
 * perform analysis so the user doesn't have to remember this, but I'm not
 * familiar enough which the code to know which functions those are. Originally,
 * the outliner only validated its settings when they were changed by its @ref
 * commandLineProcessing function, which still happes. [Robb P Matzke
 * 2016-09-11] */
ROSE_DLL_API void validateSettings();

//! Accept a set of command line options to adjust internal behaviors
// Please use this function before calling the frontend() to set the internal
// flags
ROSE_DLL_API void commandLineProcessing(std::vector<std::string> &argvList);
//
//! Returns true iff the statement is "outlineable."
ROSE_DLL_API bool isOutlineable(const SgStatement *s, bool verbose = false);
/*!
 *  \brief Returns what in or around the statement has no form outside of its
 *  function, or null.
 */
ROSE_DLL_API const char *unsupportedCode(const SgStatement *statement);
/*!
 *  \brief Returns the parameters that the outlined functions of a function, and
 *  the structures for their arguments, get from the templates around it.  Every
 *  use names all arguments: only the last parameter can be a pack, and a
 *  parameter without a name is not there.  Neither is a value whose type depends
 *  on the pack; \a left_out gets the names of these.
 */
SgTemplateParameterPtrList
outlinedTemplateParameters(SgFunctionDeclaration *function,
                           std::set<std::string> *left_out = nullptr);

/*!
 *  \brief Finds the types that a region uses and that only the function around
 *  it can name: local types, those of variables with `auto` in a template, and
 *  `decltype(x + 1)` if x is a variable of the function.  The structure for the
 *  variables stands in front of the class or namespace around the region, so it
 *  can't name the types that these declare, either, nor the private ones of
 *  classes ahead of it.  \a by_address has the
 *  variables of which the structure only keeps the address, or is null if there
 *  is no structure.  First, the names in the region that only its source can
 *  write are replaced by what they stand for: these types count, too.
 */
OutlinedLocalTypeTemplatePlan
planTypeParameters(SgBasicBlock *region, const ASTtools::VarSymSet_t &symbols,
                   const ASTtools::VarSymSet_t *by_address = nullptr);
/*!
 *  \brief Tells whether a declaration can have this type without naming a
 *  variable that has it, as `decltype` and `typeof` do.
 */
bool canBeWritten(SgType *type);

/*!
 *  \brief Create a unique outlined-function name for the specified
 *  statement.
 *
 *  The generated name will be "unique" within the current
 *  translation unit, and is likely (but not guaranteed) to be
 *  unique across a project.
 */
std::string generateFuncName(const SgStatement *stmt);

/*!
 *  \brief Create a unique outlined-function's wrapper argument name for the
 * specified statement.
 *
 *  The generated name will be "unique" within the current
 *  translation unit, and is likely (but not guaranteed) to be
 *  unique across a project.
 */
std::string generateFuncArgName(const SgStatement *stmt);

//! Outlines the given statement. The main programming interface.
/*!
 *  This function pre-process the target stmt first and
 *  outlines the specified statement, s. It creates a
 *  new outlined function definition, f, inserts f into the first
 *  scope surrounding s that may contain a function (or member
 *  function) definition, replaces s with a call to f, and finally
 *  returns f.
 *
 *  It can also does pre-processing only if directed by the internal flag,
 *  which is specified by user command line option and processed by
 *  commandLineProcessing();
 *
 *  Programmers are expected to tell if a statement is outlineable before
 *  calling this function.
 */
ROSE_DLL_API Result outline(SgStatement *s);

//! Outline to a new function with the specified name, calling preprocessing
//! internally
Result outline(SgStatement *s, const std::string &func_name);

//! If 's' is an outline pragma, this function "executes" it.
/*!
 *  \post The outlined statement and the pragma are removed from the
 *  AST.
 */
Result outline(SgPragmaDeclaration *s);

//! Outlines all regions marked by outlining pragmas.
/*!
 *  \returns The number of outline directives processed.
 */
ROSE_DLL_API size_t outlineAll(SgProject *);

//! Return whether a pragma is the outliner's consumed control directive.
ROSE_DLL_API bool isOutlineDirective(const SgPragmaDeclaration *);

/**
 * \name The following routines, intended for debugging, mirror the
 * core outlining routines above, but only run the outlining
 * preprocessing phase, returning the outlineable statement if
 * present.
 */
//@{
ROSE_DLL_API SgBasicBlock *preprocess(SgStatement *s);
ROSE_DLL_API SgBasicBlock *preprocess(SgPragmaDeclaration *s);
ROSE_DLL_API size_t preprocessAll(SgProject *);
//@}

/*!
 *  \brief Outlines the given basic block into a function named
 *  'name'.
 *
 *  This routine performs the outlining transformation, including
 *  insertion of the new outlined-function declaration and call.
 */
Result outlineBlock(SgBasicBlock *b, const std::string &name);

/*!
 *  \brief Computes the set of variables in 's' that need to be
 *  passed to the outlined routine (semantically equivalent to shared variables
 * in OpenMP)
 *
 *  Note: user codes should handle non-generic variable handling on their own.
 *  Outliner only handles generic operations.
 *  For example, in OpenMP translation calling outliner: OpenMP specific
 * variables such as private, firstprivate, reduction variables are handled by
 * OmpSupport::transOmpVariables() before it calls outliner. So the outliner can
 * focus on generic operations while the caller should handle their special
 * variables in advance.
 */
// Inspect root without changing its ownership. outline_site supplies lexical
// visibility when root is a type-owned expression rather than a statement.
void collectVars(const SgNode *root, const SgStatement *outline_site,
                 ASTtools::VarSymSet_t &syms);

/*!
 *  \brief Creates a file for outlined functions of a source file.
 *
 *  It starts as a copy of the source file and keeps the definitions that every
 *  file can have, such as those of classes and static functions.  It declares
 *  the other functions and variables.  The outlined functions are replaced by
 *  their copies in \a functions; the source file still has them, too.  A
 *  file for the host shares the static variables of the source file.
 */
ROSE_DLL_API SgSourceFile *
copySourceFile(SgSourceFile *source, const std::string &file_name,
               std::vector<SgFunctionDeclaration *> &functions, bool is_device);

//! auto count() { return 1; }
bool hasDeducedReturnType(SgFunctionDeclaration *function);

//! Removes outlined functions from a file, and what was generated only for
//! them.  The rest of the file still declares those that it uses.
ROSE_DLL_API void
removeOutlinedFunctions(SgGlobal *scope,
                        const std::vector<SgFunctionDeclaration *> &functions);

//! Does the function go to a separate file? Templates never do: their
//! instances need the definition in the source file.
bool isSeparate(const SgFunctionDeclaration *function);

//! The name of the separate file of an outlined function: rose_X_lib.EXT for
//! all functions of X.EXT, or a file named after the function
std::string separateFileName(const SgSourceFile *source,
                             const std::string &function_name);

//! Remembers an outlined function that gets a file of its own.
void moveToSeparateFile(SgFunctionDeclaration *function,
                        const std::string &file_name);

/*!
 *  \brief Moves the outlined functions to their separate files.
 *
 *  outline() leaves them in the source file, also if a new file is asked for.
 *  outlineAll() calls this at its end; other callers do it when they have
 *  outlined everything.  Result::decl_ is gone afterwards.
 */
ROSE_DLL_API void separateOutlinedFunctions();

ROSE_DLL_API SgType *captureValueType(SgType *type);

//! Is this `T &&` with a type T that an instance can make a reference?
ROSE_DLL_API bool isForwardingReference(SgType *type);

/*!
 *  \brief Maps the types that a region of a template names without a qualifier
 *  to the names that they have outside of the template.
 */
void bindMemberTypes(SgBasicBlock *region, const ASTtools::VarSymSet_t &symbols,
                     SgCopyHelp &type_bindings);
/*!
 *  \brief Maps the arrays that a region uses to copies if names in their bounds
 *  need qualifiers in the outlined function, like `int[n::size]`.  The typedefs
 *  that the outlined function declares itself and the results of deduced types
 *  have to be known before.
 */
void bindArrayBounds(SgBasicBlock *region, const ASTtools::VarSymSet_t &symbols,
                     SgCopyHelp &type_bindings);
/*!
 *  \brief Maps `decltype(x)` and `typeof(x)` in a region to the types that they
 *  mean if x is a member or a local variable from outside of the region.  In
 *  the outlined function, x can be a reference or have no name.
 */
void bindDeducedTypes(SgBasicBlock *region,
                      const ASTtools::VarSymSet_t &symbols,
                      SgCopyHelp &type_bindings);
/*!
 *  \brief Replaces all types like `decltype(x)` and `typeof(x)` in a function
 *  that moves to another file, where not all names exist.
 */
void resolveDeducedTypes(SgFunctionDeclaration *function);
/*!
 *  \brief Builds the empty struct that wraps the parameters of an outlined
 *  function.  It is a template if the outlined code is in a template.
 */
SgClassDeclaration *buildWrapperDeclaration(
    const SgName &name, SgFunctionDeclaration *source, SgScopeStatement *scope,
    const OutlinedLocalTypeTemplatePlan &local_type_template_plan);
//! The type of the wrapper in the outlined code.
SgType *wrapperType(SgClassDeclaration *wrapper);
//! The type of the wrapper in the function around the region.
SgType *
wrapperType(SgClassDeclaration *wrapper, SgScopeStatement *scope,
            const OutlinedLocalTypeTemplatePlan &local_type_template_plan);

//! Returns the structure around the copy of a variable that is an array or can
//! be one, or null if \a member, which belongs to a parameter structure, has
//! none.
SgClassDefinition *copyStructure(SgVariableSymbol *member);

//! Declares a structure around the copy of an array, at the end of a class or
//! at the beginning of a block.
SgClassDeclaration *addCopyStructure(const std::string &variable, SgType *type,
                                     SgType *written_type,
                                     SgScopeStatement *scope);

//! Returns the class of an object or of an array's elements if one of its copy
//! constructors isn't public, else null.
SgClassDefinition *classWithHiddenCopyConstructor(SgType *type);

//! Returns the class whose private or protected member a type is or is made of,
//! else null.
SgClassDefinition *classWithHiddenType(SgType *type);

/*!\brief Generate a struct declaration to wrap all variables to be passed to
 * the outlined function There are two ways to wrap a variable: Using its value
 * vs. Using its address (pointer type)
 *
 * This function will also insert the declaration inside the global scope point
 * right before the outlining target If the scope of the outlined function is
 * different, a declaration will also be inserted there.
 */
ROSE_DLL_API
SgClassDeclaration *generateParameterStructureDeclaration(
    SgBasicBlock *s, // the outlining target
    const std::string
        &func_name_str, // the name for the outlined function, we generate the
                        // name of struct based on this.
    const ASTtools::VarSymSet_t &syms, // variables to be passed as parameters
    ASTtools::VarSymSet_t
        &pdSyms, // variables must use pointer types (pointer dereferencing:
                 // pdf). The rest variables use pass-by-value
    SgScopeStatement *func_scope, // the scope of the outlined function, could
                                  // be in another file
    const OutlinedLocalTypeTemplatePlan &local_type_template_plan);

/*!
 *  \brief Returns a new outlined function containing a deep-copy
 *  of s.
 *
 *  This function only creates and returns an outlined function
 *  definition, f. Although it sets the scope of 'f' to be the
 *  first scope surrounding 's' that may contain a function (or
 *  member function) definition, it does not insert 'f' into that
 *  scope.
 *
 *  This function is an "inner" outlining routine which does not
 *  properly handle non-local control flow. To outline statements
 *  containing non-local flow, a caller should instead call \ref
 *  Outliner::outline(), which preprocesses non-local control
 *  flow appropriately. See \ref
 *  Outliner::transformNonLocalControlFlow() for more details.
 *
 *  pdSyms is used to store symbols which must be replaced with
 *  their corresponding pointer dereferencing if replaced during
 *  outlining. Used to support -rose:outline:temp_variable
 *       It is also used to support struct wrapper parameter to indicate
 *       if a variable is stored by its address (not value) in the wrapper.
 *
 * // pSyms are OpenMP private variables, or dead variables (neither livein nor
 * liveout)
 *
 *  Note: private, firstprivate, reduction variables are handled by
 * OmpSupport::transOmpVariables() They are not in actual use anymore.
 *
 *  \pre The statement does not contain non-local control flow.
 */
//! Consumes an optional detached leading parameter list before publication.
ROSE_DLL_API
SgFunctionDeclaration *generateFunction(
    SgBasicBlock *s, const std::string &func_name_str,
    const ASTtools::VarSymSet_t &syms,
    const ASTtools::VarSymSet_t &
        pdSyms, // variables using their addresses as parameters of the outlined
                // functions, compared to use their values (pass-by-value)
    const std::set<SgInitializedName *>
        &restoreVars, // variables need to be restored after their clones finish
                      // computation
    SgClassDeclaration *struct_decl, /*optional struct type to wrap parameters*/
    SgScopeStatement *scope,
    OutlinedLocalTypeTemplatePlan &local_type_template_plan,
    OutlinedFunctionParameterBindings &parameter_bindings,
    SgFunctionParameterList *leading_parameters = nullptr);

//! Generate packing (wrapping) statements for the variables to be passed
// return the unique wrapper parameter for the outlined function
// target is the outlining target
ROSE_DLL_API std::string generatePackingStatements(
    SgStatement *target, ASTtools::VarSymSet_t &syms,
    ASTtools::VarSymSet_t &pdsyms, SgClassDeclaration *struct_decl,
    const OutlinedLocalTypeTemplatePlan &local_type_template_plan);

/*!
 *  \brief Inserts an outlined-function declaration into the target scope.
 *
 *  The scope is the global scope of the source file.
 *
 *  The caller also provides the original target to be outlined. This
 *  information is used to insert the prototypes into the correct places in the
 *  AST.
 */
ROSE_DLL_API SgFunctionDeclaration *insert(SgFunctionDeclaration *func,
                                           SgScopeStatement *scope,
                                           SgBasicBlock *outlining_target);

/*!
 *  \brief Generates a function call parameter list using a set of symbols
 */
void appendIndividualFunctionCallArgs(
    const ASTtools::VarSymSet_t &syms, // all symbols for parameters
    const std::set<SgInitializedName *>
        varUsingOriginalType, // symbols which should be passed using their
                              // original types
    SgExprListExp *e_list);   // the result expression list
//! Returns how the source writes the type of a captured variable, or null if
//! the semantic type tells it.
SgType *exactCapturedVariableSourceType(const SgInitializedName *variable);
/*!
 *  \brief Returns the parameters of a class template around a function, under the
 *  names that they have in the function.  A member function that is defined
 *  outside of its class can give them other names.
 */
SgTemplateParameterPtrList
templateParametersIn(SgFunctionDeclaration *user,
                     SgTemplateClassDeclaration *record);
//! Gives the template parameters of the classes around a function the names
//! that they have in it, in arguments that no one else uses.
void renameParameters(SgTemplateArgumentPtrList &arguments,
                      SgFunctionDeclaration *user);
/*!
 *  \brief Returns the dependent name that a class template, or a class, enum or
 *  other name inside it, has outside of that template, such as
 *  `Outer<T>::Inner`, or null for a declaration that is not in a template.  The
 *  arguments have the names that the template parameters have in \a user.
 */
SgNonrealDecl *buildDependentName(SgDeclarationStatement *declaration,
                                  SgFunctionDeclaration *user = nullptr);
//! Returns the qualifier of a dependent name, or else the declaration of the
//! class or the scope that it is found in.
SgNode *scopeOwner(const SgNonrealDecl *name);

//! Returns true if a name has template arguments, also if its list is empty,
//! as in `function<>`.
bool isTemplateId(const SgNonrealDecl *name);
/*!
 *  \brief Returns the same name in the namespace of its outermost template, or
 *  null if that is no namespace.
 */
SgNonrealDecl *buildNameFromNamespace(SgNonrealDecl *name,
                                      SgFunctionDeclaration *user);

//! The same template-id for uses that need the keyword: `object->template f<2>`
SgNonrealDecl *addTemplateKeyword(SgNonrealDecl *use);

//! Rebuilds a name whose qualifier begins with a class template around a
//! function.  There, the source can write it without arguments and keywords.
//! Returns null for other names.
SgNonrealDecl *buildMemberOfEnclosingClass(SgNonrealDecl *name,
                                           SgFunctionDeclaration *user);

/*!
 *  \brief Returns true if a dependent name begins with the arguments of an
 *  outermost template, so that it has the same meaning in other functions.
 */
bool isCompleteName(SgNonrealDecl *use);
/*!
 *  \brief Forgets how the source under \a root qualifies names.  The written
 *  names fit the scope that they are in, and not always one that the code moves
 *  to.
 */
void forgetWrittenNames(SgNode *root);

//! Makes nodes a part of another file.
void moveToFile(SgNode *tree, const Sg_File_Info *file);
/*!
 *  \brief Names an outlined function.  A template is named with its arguments,
 *  since the runtime's parameters do not say what they are.
 */
SgExpression *buildFunctionReference(
    SgFunctionDeclaration *source_call_declaration, SgScopeStatement *scope,
    const OutlinedLocalTypeTemplatePlan &local_type_template_plan = {});
/*!
 *  \brief Generates a call to an outlined function.
 */
SgStatement *
generateCall(SgFunctionDeclaration *source_call_declaration,
             const ASTtools::VarSymSet_t &syms,
             const std::set<SgInitializedName *> readOnlyVars,
             std::string wrapper_arg_name, SgScopeStatement *scope,
             const OutlinedLocalTypeTemplatePlan &local_type_template_plan);

}; // namespace Outliner

#endif // !defined(INC_LIAOUTLINER_HH)

// eof
