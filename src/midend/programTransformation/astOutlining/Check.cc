/**
 *  \file Check.cc
 *  \brief Verifies that a given outline target meets certain
 *  preconditions.
 */
#include "sage3basic.h"

#include <algorithm>
#include <iostream>

#include <string>

#include "ASTtools.hh"

#include "Outliner.hh"

#include "This.hh"

using namespace std;

static bool checkType(const SgStatement *s) {
  if (s)
    switch (s->variantT()) {
    case V_SgBasicBlock:
    case V_SgBreakStmt:
    case V_SgContinueStmt:
    case V_SgDoWhileStmt:
    case V_SgExprStatement:
    case V_SgForStatement:
    case V_SgGotoStatement:
    case V_SgIfStmt:
    case V_SgReturnStmt:
    case V_SgSwitchStatement:
    case V_SgTryStmt:
    case V_SgWhileStmt:
    case V_SgOmpForStatement:
    case V_SgOmpSectionStatement:
    case V_SgOmpSectionsStatement:
      return true;
    default:
      break;
    }
  // Default: assume not outlineable.
  return false;
}

bool isHiddenType(const SgType *type) {
  if (!type)
    return false;
  const SgType *base_type = type->findBaseType();
  if (base_type) {
    if (isSgTemplateType(base_type) != NULL ||
        isSgNonrealType(base_type) != NULL) {
      // Template/dependent types are valid within templates.
      return false;
    }
    const SgNamedType *n = isSgNamedType(base_type);
    if (n) { // Get the declaration of a named type
      const SgDeclarationStatement *decl = n->get_declaration();
      if (decl) {
        const SgScopeStatement *scope = decl->get_scope();
        while (!isSgGlobal(scope)) {
          // Non-global scoped declaration, not within a class or name space,
          // a hidden type!
          if (!isSgClassDefinition(scope) &&
              !isSgNamespaceDefinitionStatement(scope))
            return true;
          scope = scope->get_scope();
        }
      }
    }
  }
  return false;
}

// Whether the statement declares the type, which then moves with it.
static bool declaresNamedType(const SgStatement *statement,
                              const SgType *type) {
  const SgNamedType *named = isSgNamedType(type->findBaseType());
  return named != nullptr &&
         SageInterface::isAncestor(const_cast<SgStatement *>(statement),
                                   named->get_declaration());
}

static bool
isSupportedFunctionLocalType(const SgType *type, const SgStatement *statement,
                             SgFunctionDeclaration *enclosingFunction) {
  if (!isHiddenType(type) || declaresNamedType(statement, type))
    return true;

  if (!SageInterface::is_Cxx_language() || Outliner::enable_classic ||
      !Outliner::useParameterWrapper)
    return false;

  SgFunctionDeclaration *owner =
      ASTtools::functionOwningHiddenNamedType(const_cast<SgType *>(type));
  return owner != NULL &&
         ASTtools::isLexicallyWithinFunction(enclosingFunction, owner);
}

/*!
 *  \brief Returns 'true' if the given statement has a variable reference or
 *  declaration whose function-local type cannot be carried by the explicit
 *  outlined-function template channel.
 */
static bool
doesRefUnsupportedHiddenTypes(const SgStatement *s,
                              SgFunctionDeclaration *enclosingFunction) {
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t refs =
      NodeQuery::querySubTree(const_cast<SgStatement *>(s), V_SgVarRefExp);
  for (NodeList_t::const_iterator i = refs.begin(); i != refs.end(); ++i) {
    const SgVarRefExp *ref = isSgVarRefExp(*i);
    ROSE_ASSERT(ref);
    const SgType *type = ref->get_type();
    if (!isSupportedFunctionLocalType(type, s, enclosingFunction))
      return true;
  }

  refs = NodeQuery::querySubTree(const_cast<SgStatement *>(s),
                                 V_SgVariableDeclaration);
  for (NodeList_t::const_iterator i = refs.begin(); i != refs.end(); ++i) {
    const SgVariableDeclaration *decl = isSgVariableDeclaration(*i);
    ROSE_ASSERT(decl);
    const SgInitializedNamePtrList &names = decl->get_variables();
    for (SgInitializedNamePtrList::const_iterator v = names.begin();
         v != names.end(); ++v)
      if (!isSupportedFunctionLocalType((*v)->get_type(), s, enclosingFunction))
        return true;
  }

  return false;
}

/*!
 *  \brief Returns 'true' if the given statement contains any
 *  references to the GNU function, '__builtin_va_start'.
 */
static bool doesCall__builtin_va_start(const SgStatement *s) {
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t refs =
      NodeQuery::querySubTree(const_cast<SgStatement *>(s), V_SgFunctionRefExp);
  for (NodeList_t::const_iterator i = refs.begin(); i != refs.end(); ++i) {
    const SgFunctionRefExp *ref = isSgFunctionRefExp(*i);
    ROSE_ASSERT(ref);
    const SgFunctionSymbol *sym = ref->get_symbol_i();
    ROSE_ASSERT(sym);
    if (sym->get_name() == "__builtin_va_start")
      return true;
  }
  return false;
}

/*!
 *  \brief Returns 'true' if the statement contains a va_start()
 *  expression.
 */
static bool hasVAStart(const SgStatement *s) {
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t L =
      NodeQuery::querySubTree(const_cast<SgStatement *>(s), V_SgVarArgStartOp);
  return !L.empty();
}

/*!
 *  \brief Returns 'true' if the given statement is part of a 'for'
 *  statement's initializer or test statement.
 */
static bool isForInitOrTest(const SgStatement *s) {
  const SgNode *s_par = s->get_parent();
  if (isSgForInitStatement(s_par))
    return true;

  const SgForStatement *loop = isSgForStatement(s_par);
  if (loop) {
    // Check if the statement is one of the init statements
    const SgStatementPtrList &stmts = loop->get_init_stmt();
    if (find(stmts.begin(), stmts.end(), s) != stmts.end())
      return true;
    // Check if the statement is a test statement for a for loop
    if (s == loop->get_test())
      return true;
  }

  return false;
}

// Does a lambda around the region have no copy of a constant and no reference
// to it?  The call of the outlined function would need the address.  Members of
// an object have that of the object.
static bool usesUncapturedConstant(SgStatement *region,
                                   SgInitializedName *variable) {
  auto *declaration = isSgVariableDeclaration(variable->get_declaration());
  if (declaration == nullptr ||
      (!SageInterface::isConstType(variable->get_type()) &&
       !declaration->get_is_constexpr()) ||
      declaration->get_declarationModifier().get_storageModifier().isStatic() ||
      isSgClassDefinition(variable->get_scope()) != nullptr ||
      SageInterface::getEnclosingFunctionDefinition(declaration) == nullptr)
    return false;
  for (SgNode *function = SageInterface::getEnclosingFunctionDefinition(region);
       function != nullptr && !SageInterface::isAncestor(function, variable);
       function = SageInterface::getEnclosingFunctionDefinition(function)) {
    auto *lambda = SageInterface::getEnclosingNode<SgLambdaExp>(function);
    if (lambda == nullptr || lambda->get_capture_default())
      continue;
    const auto &captures =
        lambda->get_lambda_capture_list()->get_capture_list();
    if (std::none_of(
            captures.begin(), captures.end(), [&](SgLambdaCapture *capture) {
              auto *captured = isSgVarRefExp(capture->get_capture_variable());
              return captured != nullptr &&
                     captured->get_symbol()->get_declaration() == variable;
            }))
      return true;
  }
  return false;
}

// auto &[first, second] = object;  first is a bit-field of the object
static bool isBitField(SgInitializedName *variable) {
  auto *part = isSgDotExp(variable->get_structured_binding_value());
  auto *member =
      part != nullptr ? isSgVarRefExp(part->get_rhs_operand()) : nullptr;
  if (member == nullptr)
    return false;
  SgVariableDefinition *definition =
      member->get_symbol()->get_declaration()->get_definition();
  return definition != nullptr && definition->get_bitfield() != nullptr;
}

/*!
 *  \brief Check whether the candidate statement satisfies the
 *  conditions of an outlineable statement.
 */
const char *Outliner::unsupportedCode(const SgStatement *statement) {
  auto *region = const_cast<SgStatement *>(statement);
  if (ASTtools::copiesObjectIntoLambda(region))
    return "a lambda that captures `*this`";
  SgFunctionDeclaration *function =
      SageInterface::getEnclosingFunctionDeclaration(region);
  for (SgNode *node : NodeQuery::querySubTree(region, V_SgVarRefExp)) {
    SgInitializedName *variable =
        isSgVarRefExp(node)->get_symbol()->get_declaration();
    if (SageInterface::isAncestor(region, variable))
      continue;
    if (variable->get_is_parameter_pack())
      return "a function parameter pack from outside of the region";
    if (usesUncapturedConstant(region, variable))
      return "a constant that a lambda uses without a capture";
    // The outlined function gets the addresses of the variables.
    if (isBitField(variable))
      return "a bit-field that a structured binding outside of the region "
             "names";
    if (variable->get_structured_binding_kind() ==
        SgInitializedName::e_dependent_structured_binding)
      return "a structured binding outside of the region with a type that "
             "depends on a template parameter";
  }
  // The outlined function can't name these.  Other variables of functions are
  // only template arguments if they are constants.
  for (SgNode *node : ASTtools::writtenNodes(region))
    if (auto *use = isSgVarRefExp(node);
        use != nullptr && isSgTemplateArgument(use->get_parent())) {
      SgInitializedName *variable = use->get_symbol()->get_declaration();
      if (SageInterface::isStatic(variable->get_declaration()) &&
          SageInterface::getEnclosingFunctionDefinition(variable) != nullptr &&
          !SageInterface::isAncestor(region, variable))
        return "a static variable of the function as a template argument";
    }
  for (SgFunctionDeclaration *outer = function; outer != nullptr;
       outer = SageInterface::getEnclosingFunctionDeclaration(outer))
    for (SgInitializedName *parameter : outer->get_parameterList()->get_args())
      // Such a parameter has a template parameter without a name.
      if (auto *type = isSgTemplateType(parameter->get_type()->findBaseType());
          type != nullptr && type->get_name().is_null())
        return "a region in a function with a parameter of the type `auto`";
  // The type names the parameter of the function around the region.
  for (SgNode *node : NodeQuery::querySubTree(region, V_SgInitializedName)) {
    SgType *type = isSgInitializedName(node)->get_type()->stripType(
        SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_REFERENCE_TYPE |
        SgType::STRIP_RVALUE_REFERENCE_TYPE | SgType::STRIP_POINTER_TYPE |
        SgType::STRIP_ARRAY_TYPE);
    auto *dependent = isSgNonrealType(type);
    auto *name = dependent != nullptr
                     ? isSgNonrealDecl(dependent->get_declaration())
                     : nullptr;
    if (name != nullptr &&
        isSgTemplateDeclaration(name->get_templateDeclaration()) != nullptr)
      return "a variable with the type of a template template parameter that "
             "is declared";
  }
  std::set<std::string> left_out;
  const SgTemplateParameterPtrList parameters =
      outlinedTemplateParameters(function, &left_out);
  if (!left_out.empty())
    for (SgNode *part : {static_cast<SgNode *>(function->get_parameterList()),
                         static_cast<SgNode *>(function->get_definition())})
      for (const std::string &name : ASTtools::namedTemplateParameters(part))
        if (left_out.count(name) != 0)
          return "a template parameter that depends on a parameter pack";
  if (parameters.size() > 1 &&
      parameters[parameters.size() - 2]->get_is_parameter_pack())
    return "a template with several parameter packs";
  // The names that `this` and the members of a class template get outside of
  // it consist of the names of its parameters.
  const bool uses_object =
      !NodeQuery::querySubTree(region, V_SgThisExp).empty();
  for (auto *scope = isSgClassDefinition(function->get_scope());
       scope != nullptr;
       scope = isSgClassDefinition(scope->get_declaration()->get_scope())) {
    auto *record = isSgTemplateClassDeclaration(scope->get_declaration());
    if (record == nullptr)
      continue;
    const bool specializes =
        !record->get_templateSpecializationArguments().empty();
    const SgTemplateParameterPtrList names =
        templateParametersIn(function, record);
    for (size_t index = 0; index < names.size(); ++index) {
      const std::string name = ASTtools::templateParameterName(names[index]);
      if (uses_object && !specializes && name.empty())
        return "the object of a class template with an unnamed parameter";
      if (specializes &&
          ASTtools::templateParameterName(
              record->get_templateParameters().at(index)) != name)
        return "a member function that renames the parameters of a partial "
               "specialization";
    }
  }
  return nullptr;
}

bool Outliner::isOutlineable(const SgStatement *s, bool verbose) {
  if (verbose) {
    cerr << "=== Checking Outliner preconditions for " << (const void *)s;
    if (s) {
      cerr << ':' << s->class_name() << ' ' << ASTtools::toStringFileLoc(s);
    }
    cerr << "... ===" << endl;
  }

  if (!s) {
    if (verbose)
      cerr << "*** Statement must not be NULL. ***" << endl;
    return false;
  }
  if (SgLocatedNode *located = isSgLocatedNode(const_cast<SgStatement *>(s))) {
    if (SageInterface::insideSystemHeader(located)) {
      if (verbose)
        cerr << "*** Can't outline statements from system headers. ***" << endl;
      return false;
    }
  }
  if (isSgVariableDeclaration(s)) {
    if (verbose)
      cerr << "*** Can't outline a variable declaration by itself. ***" << endl;
    return false;
  }
  const SgFunctionDeclaration *decl =
      SageInterface::getEnclosingFunctionDeclaration(
          const_cast<SgStatement *>(s));
  if (!decl) {
    if (verbose)
      cerr << "*** Statement must appear in an enclosing function declaration. "
              "***"
           << endl;
    return false;
  }

  // Template instantiations are compiler-generated semantic materializations
  // of a source template pattern.  Clang preserves source locations on their
  // bodies, but transforming them emits a second class member beside the
  // transformed pattern.  The source template declaration is the stable
  // transformation target.  An instantiated body includes the members of its
  // local classes, and an instantiated class those of its nested classes, so
  // check every enclosing declaration.  An explicit specialization and its
  // members are source.
  for (const SgNode *node = decl; node != NULL; node = node->get_parent()) {
    const SgClassDeclaration *record = isSgTemplateInstantiationDecl(node);
    const SgFunctionDeclaration *function =
        isSgTemplateInstantiationFunctionDecl(node);
    if (function == NULL)
      function = isSgTemplateInstantiationMemberFunctionDecl(node);
    if ((record != NULL && !record->isSpecialization()) ||
        (function != NULL && !function->isSpecialization())) {
      if (verbose)
        cerr << "*** Can't outline template instantiations yet. ***" << endl;
      return false;
    }
  }

  if (isSgDeclarationStatement(s)) {
    if (verbose) {
      cerr << "*** Statement must not be a declaration statement. ***" << endl
           << "    (Statement: " << (const void *)s << ":<" << s->class_name()
           << ">)" << " " << ASTtools::toStringFileLoc(s) << endl;
    }
    return false;
  }

  if (!checkType(s)) {
    if (verbose)
      cerr << "*** Statement must have the correct type. ***" << endl;
    return false;
  }

  if (doesRefUnsupportedHiddenTypes(
          s, const_cast<SgFunctionDeclaration *>(decl))) {
    if (verbose)
      cerr << "*** Function-local types require the exact C++ template "
              "parameter wrapper channel. ***"
           << endl;
    return false;
  }

  if (const char *unsupported = unsupportedCode(s)) {
    if (verbose)
      cerr << "*** Can't outline " << unsupported << ". ***" << endl;
    return false;
  }

  if (doesCall__builtin_va_start(s)) {
    if (verbose)
      cerr << "*** __builtin_va_start() calls not supported. ***" << endl;
    return false;
  }

  if (isSgBasicBlock(s) && (!isSgBasicBlock(s->get_parent()) &&
                            !isSgOmpBodyStatement(s->get_parent()))) {
    if (verbose)
      cerr << "*** Basic blocks must be secondary (nested) or body of "
              "SgOmpBodyStatement. ***"
           << endl;
    return false;
  }

  if (isForInitOrTest(s)) {
    if (verbose)
      cerr << "*** Can't outline for-init or for-test statements. ***" << endl;
    return false;
  }

  if (hasVAStart(s)) {
    if (verbose)
      cerr << "*** Can't outline va_start(). ***" << endl;
    return false;
  }

  if (ASTtools::isIfCond(s) || ASTtools::isWhileCond(s) ||
      ASTtools::isSwitchCond(s)) {
    if (verbose)
      cerr << "*** Can't outline the condition of an 'if', 'while', or "
              "'switch' statement. ***"
           << endl;
    return false;
  }

  // Passes all checks
  return true;
}
