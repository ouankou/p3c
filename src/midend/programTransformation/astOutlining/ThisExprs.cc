/**
 *  \file ThisExprs.cc
 *  \brief Preprocessor phase to convert 'this' expressions
 *  to-be-outlined into references to a local variable.
 */
// tps (01/14/2010) : Switching from rose.h to sage3.
#include "sage3basic.h"

#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <limits>

#include <list>

#include <string>

#include "ASTtools.hh"

#include "Preprocess.hh"

#include "PreprocessingInfo.hh"

#include "This.hh"

#include "VarSym.hh"

// =====================================================================

using namespace std;
using namespace Outliner;
using namespace SageInterface;

// =====================================================================

/*!
 *  Checks that a set of 'this' expressions has the same exact class or
 *  current-instantiation symbol, and returns that symbol.
 */
static SgSymbol *getThisSymbolAndVerify(const ASTtools::ThisExprSet_t &E,
                                        SgType **this_pointer_type) {
  SgSymbol *sym = NULL;
  if (this_pointer_type != NULL) {
    *this_pointer_type = NULL;
  }
  if (!E.empty()) {
    for (ASTtools::ThisExprSet_t::const_iterator i = E.begin(); i != E.end();
         ++i) {
      const SgThisExp *t = *i;
      ROSE_ASSERT(t);
      SgClassSymbol *class_symbol = t->get_class_symbol();
      SgNonrealSymbol *nonreal_symbol = t->get_nonreal_symbol();
      if ((class_symbol == NULL) == (nonreal_symbol == NULL)) {
        cerr << "REX_AST_INVARIANT[outliner-this-symbol]: outlined 'this' "
                "expression must have exactly one class or current-"
                "instantiation symbol"
             << endl;
        ROSE_ABORT();
      }
      SgSymbol *this_symbol = class_symbol != NULL
                                  ? static_cast<SgSymbol *>(class_symbol)
                                  : static_cast<SgSymbol *>(nonreal_symbol);
      if (sym == NULL)
        sym = this_symbol;
      else if (sym != this_symbol &&
               // Each use names the current instantiation by itself.  The
               // comparison of the types below tells whether it is the same.
               (this_pointer_type == NULL || isSgNonrealSymbol(sym) == NULL ||
                nonreal_symbol == NULL)) {
        cerr << "REX_AST_INVARIANT[outliner-this-symbol]: outlined 'this' "
                "expressions use different exact receiver symbols"
             << endl;
        ROSE_ABORT();
      }
      if (this_pointer_type != NULL) {
        SgType *current_pointer_type = t->get_type();
        if (current_pointer_type == NULL ||
            isSgPointerType(current_pointer_type) == NULL) {
          cerr << "REX_AST_INVARIANT[outliner-this-result-type]: outlined "
                  "'this' expression has no exact pointer result type"
               << endl;
          ROSE_ABORT();
        }
        if (*this_pointer_type == NULL) {
          *this_pointer_type = current_pointer_type;
        } else if (*this_pointer_type != current_pointer_type &&
                   !SageInterface::isEquivalentType(*this_pointer_type,
                                                    current_pointer_type)) {
          cerr << "REX_AST_INVARIANT[outliner-this-result-type]: outlined "
                  "'this' expressions have different semantic pointer types"
               << endl;
          ROSE_ABORT();
        }
      }
    }
  }
  return sym;
}
//!  class Hello *this__ptr__ = this;
// creation and insertion if it does not yet exist
// multiple outlining targets within the same member function can share the same
// declaration
static SgVariableDeclaration *createThisShadowDecl(
    const string &name,
    SgSymbol *sym, /* exact class/current-instantiation symbol */
    SgFunctionDefinition *func_def, /*The enclosing class member function*/
    SgType *this_pointer_type)
//                      SgScopeStatement* scope)
{
#ifdef __linux__
  if (enable_debug)
    cout << "Entering " << __PRETTY_FUNCTION__ << endl;
#endif
  SgVariableDeclaration *decl = NULL;
  ROSE_ASSERT(sym && func_def);

  // Analyze function definition.
  SgBasicBlock *func_body = func_def->get_body();
  ROSE_ASSERT(func_body);

  // Build name for shadow variable.
  SgName var_name(name);

  SgVariableSymbol *exist_symbol = func_body->lookup_variable_symbol(var_name);
  if (exist_symbol) {
    // decl =
    // isSgVariableDeclaration(exist_symbol->get_declaration()->get_definition());
    decl = isSgVariableDeclaration(
        exist_symbol->get_declaration()->get_declaration());
    ROSE_ASSERT(decl);
    ROSE_ASSERT(decl->get_scope() == isSgScopeStatement(func_body));
  } else {
    if (this_pointer_type == NULL ||
        isSgPointerType(this_pointer_type) == nullptr) {
      cerr << "REX_AST_INVARIANT[outliner-this-result-type]: this shadow "
              "requires the original exact pointer type"
           << endl;
      ROSE_ABORT();
    }
    SgType *var_type = this_pointer_type;
    ROSE_ASSERT(var_type);

    // Build initial value: this pointer
    SgThisExp *this_expr = SageBuilder::buildThisExp(sym, this_pointer_type);
    ROSE_ASSERT(this_expr);
    SgAssignInitializer *init =
        SageBuilder::buildAssignInitializer(this_expr, var_type);

    // Build final declaration.
    decl = SageBuilder::buildVariableDeclaration(var_name, var_type, init,
                                                 func_body);
    ROSE_ASSERT(decl->get_baseTypeDefiningDeclaration() == nullptr);
    SageInterface::prependStatement(decl, func_body);
  }
  ROSE_ASSERT(decl);

  // We insert it to the enclosing member function definition
  if (enable_debug) {
    cout << "prepending a statement declaring this__ptr into a function body:"
         << func_body << endl;
    cout << "The function body's file info is:" << endl;
    func_body->get_file_info()->display();
    func_body->unparseToString();
  }

  // decl->set_isModified(true);
  return decl;
}

//! Replace this->member  with this__ptr__->member
static void replaceThisExprs(ASTtools::ThisExprSet_t &this_exprs,
                             SgVariableDeclaration *decl) {
  SgVariableSymbol *sym = SageInterface::getFirstVarSym(decl);
  ROSE_ASSERT(sym);

  for (ASTtools::ThisExprSet_t::iterator i = this_exprs.begin();
       i != this_exprs.end(); ++i) {
    SgThisExp *e_this = const_cast<SgThisExp *>(*i);
    ROSE_ASSERT(e_this);

    SgVarRefExp *e_repl = SageBuilder::buildVarRefExp(sym);
    ROSE_ASSERT(e_repl);
    SageInterface::publishGeneratedSubtreeOutputOwner(e_repl, e_this);

    SgExpression *receiver = e_this;
    while (auto *conversion = isSgCastExp(receiver->get_parent())) {
      if (conversion->get_cast_type() != SgCastExp::e_implicit_cast)
        break;
      ROSE_ASSERT(conversion->get_operand() == receiver);
      receiver = conversion;
    }
    auto *access = isSgArrowExp(receiver->get_parent());
    if (access != nullptr && access->get_lhs_operand() == receiver &&
        access->get_emission_role() == SgArrowExp::e_implicit_object_access)
      access->set_emission_role(SgArrowExp::e_emit_arrow_operator);
    // A lambda that captures `this` has a copy of the pointer, which only [=]
    // makes without naming the variable.
    if (auto *capture = isSgLambdaCapture(e_this->get_parent())) {
      auto *lambda = isSgLambdaExp(capture->get_parent()->get_parent());
      ASSERT_not_null(lambda);
      capture->set_capture_by_reference(false);
      capture->set_implicit(lambda->get_capture_default() &&
                            !lambda->get_default_is_by_reference());
    }
    SageInterface::replaceExpression(e_this, e_repl);
  }
}

// =====================================================================

static SgClassSymbol *
getClassSymbolFromMemberFunctionDecl(const SgMemberFunctionDeclaration *decl) {
  if (decl == NULL)
    return NULL;

  SgDeclarationStatement *assoc_decl = decl->get_associatedClassDeclaration();
  SgClassDeclaration *class_decl = isSgClassDeclaration(assoc_decl);
  if (class_decl == NULL)
    return NULL;

  SgSymbol *sym = class_decl->get_symbol_from_symbol_table();
  if (sym == NULL && class_decl->get_scope() != NULL) {
    sym = class_decl->get_scope()->lookup_class_symbol(class_decl->get_name());
  }

  return isSgClassSymbol(sym);
}

static SgSymbol *getPublishedSymbolForThisPointerType(SgType *pointer_type) {
  SgPointerType *pointer = isSgPointerType(pointer_type);
  SgType *pointee = pointer != NULL ? pointer->get_base_type() : NULL;
  if (pointee != NULL) {
    pointee = pointee->stripType(SgType::STRIP_MODIFIER_TYPE |
                                 SgType::STRIP_TYPEDEF_TYPE);
  }

  if (SgClassType *class_type = isSgClassType(pointee)) {
    SgClassDeclaration *declaration =
        isSgClassDeclaration(class_type->get_declaration());
    SgClassDeclaration *first =
        declaration != NULL
            ? isSgClassDeclaration(
                  declaration->get_firstNondefiningDeclaration())
            : NULL;
    for (SgClassDeclaration *candidate : {declaration, first}) {
      SgSymbol *symbol =
          candidate != NULL ? candidate->get_symbol_from_symbol_table() : NULL;
      if (isSgClassSymbol(symbol) != NULL) {
        return symbol;
      }
    }
    return NULL;
  }

  if (SgNonrealType *nonreal_type = isSgNonrealType(pointee)) {
    SgNonrealDecl *declaration =
        isSgNonrealDecl(nonreal_type->get_declaration());
    return declaration != NULL
               ? isSgNonrealSymbol(declaration->get_symbol_from_symbol_table())
               : NULL;
  }

  return NULL;
}

SgPointerType *
ASTtools::buildThisPointerType(SgType *object,
                               const SgMemberFunctionType *function) {
  if (function->isConstFunc() || function->isVolatileFunc() ||
      function->isRestrictFunc()) {
    SgTypeModifier modifier;
    if (function->isConstFunc())
      modifier.get_constVolatileModifier().setConst();
    if (function->isVolatileFunc())
      modifier.get_constVolatileModifier().setVolatile();
    if (function->isRestrictFunc())
      modifier.setRestrict();
    object = SageBuilder::buildModifierType(object, modifier);
  }
  return SgPointerType::createType(object);
}

static SgType *
buildImplicitThisPointerType(SgClassSymbol *sym,
                             const SgMemberFunctionDeclaration *member_decl) {
  SgMemberFunctionType *member_type =
      member_decl != NULL ? isSgMemberFunctionType(member_decl->get_type())
                          : NULL;
  if (sym == NULL || member_decl == NULL || member_type == NULL) {
    cerr << "REX_AST_INVARIANT[outliner-this-result-type]: implicit this use "
            "requires exact class and member-function "
            "semantic types"
         << endl;
    ROSE_ABORT();
  }

  SgType *base_type = sym->get_type();
  if (SgNonrealDecl *instantiation = Outliner::buildDependentName(
          sym->get_declaration(),
          const_cast<SgMemberFunctionDeclaration *>(member_decl)))
    base_type = instantiation->get_type();
  if (base_type == NULL) {
    cerr << "REX_AST_INVARIANT[outliner-this-result-type]: class symbol has "
            "no exact semantic type"
         << endl;
    ROSE_ABORT();
  }

  return ASTtools::buildThisPointerType(base_type, member_type);
}

static bool isNonStaticMemberFunctionDecl(const SgFunctionDeclaration *decl) {
  if (decl == NULL)
    return false;

  if (isSgMemberFunctionDeclaration(decl) == NULL &&
      isSgTemplateMemberFunctionDeclaration(decl) == NULL)
    return false;

  return decl->get_declarationModifier().get_storageModifier().isStatic() ==
         false;
}

static bool isImplicitMemberFunctionCall(const SgFunctionCallExp *call) {
  if (call == NULL)
    return false;

  // Overloaded operator syntax such as `cout << value` can lower to a
  // member-function call. These calls already have an explicit receiver and
  // must not be rewritten as implicit `this` uses.
  if (call->get_uses_operator_syntax()) {
    return false;
  }

  SgExpression *func_expr = call->get_function();
  if (SgMemberFunctionRefExp *mem_ref = isSgMemberFunctionRefExp(func_expr)) {
    SgMemberFunctionSymbol *sym = mem_ref->get_symbol();
    return isNonStaticMemberFunctionDecl(sym ? sym->get_declaration() : NULL);
  }

  if (SgTemplateMemberFunctionRefExp *mem_ref =
          isSgTemplateMemberFunctionRefExp(func_expr)) {
    SgTemplateMemberFunctionSymbol *sym = mem_ref->get_symbol();
    return isNonStaticMemberFunctionDecl(sym ? sym->get_declaration() : NULL);
  }

  return false;
}

static bool isNonStaticMemberVariableDecl(const SgInitializedName *init_name) {
  if (init_name == NULL)
    return false;

  SgVariableDeclaration *decl =
      isSgVariableDeclaration(init_name->get_parent());
  if (decl == NULL)
    return false;

  SgClassDefinition *class_scope = isSgClassDefinition(decl->get_scope());
  SgDeclarationGroupStatement *group =
      isSgDeclarationGroupStatement(decl->get_parent());
  const bool direct_member = class_scope != NULL &&
                             decl->get_parent() == class_scope &&
                             class_scope->statementExistsInScope(decl);
  const bool grouped_member =
      class_scope != NULL && group != NULL &&
      group->get_parent() == class_scope && group->get_scope() == class_scope &&
      class_scope->statementExistsInScope(group) &&
      std::count(group->get_declarations().begin(),
                 group->get_declarations().end(), decl) == 1;
  if (!direct_member && !grouped_member)
    return false;

  return decl->get_declarationModifier().get_storageModifier().isStatic() ==
         false;
}

static bool isImplicitMemberVarRef(const SgVarRefExp *var_ref) {
  if (var_ref == NULL)
    return false;

  SgVariableSymbol *sym = var_ref->get_symbol();
  if (sym == NULL)
    return false;

  if (!isNonStaticMemberVariableDecl(sym->get_declaration())) {
    return false;
  }

  // {.field = value}
  SgNode *parent = var_ref->get_parent();
  auto *designator = isSgDesignator(parent);
  if (designator != nullptr &&
      designator->get_kind() == SgDesignator::e_designator_field)
    return false;

  SgBinaryOp *binary_parent = isSgBinaryOp(parent);
  if ((isSgDotExp(parent) != NULL || isSgArrowExp(parent) != NULL) &&
      binary_parent != NULL && binary_parent->get_rhs_operand() == var_ref) {
    return false;
  }

  // Forming a pointer to member, &C::field, names the member itself.  A
  // semantic template argument built from Clang's resolved value records that
  // on the address-of operator rather than as written qualification.
  SgAddressOfOp *address = isSgAddressOfOp(parent);
  if (address != NULL && address->get_operand() == var_ref &&
      address->get_address_operand_form() ==
          SgAddressOfOp::e_address_operand_qualified_id) {
    return false;
  }

  return true;
}

// The member function whose object a statement can use.  A lambda has to
// capture the object.
static SgMemberFunctionDeclaration *
findFunctionWithObject(const SgStatement *statement) {
  SgFunctionDeclaration *function =
      getEnclosingFunctionDeclaration(const_cast<SgStatement *>(statement));
  while (auto *member = isSgMemberFunctionDeclaration(function)) {
    auto *record = isSgClassDefinition(member->get_scope());
    if (record == nullptr || record->get_declaration()->get_class_type() !=
                                 SgClassDeclaration::e_lambda_closure)
      return isNonStaticMemberFunctionDecl(member) ? member : nullptr;
    auto *lambda = getEnclosingNode<SgLambdaExp>(member);
    ROSE_ASSERT(lambda != nullptr);
    const auto &captures =
        lambda->get_lambda_capture_list()->get_capture_list();
    if (!lambda->get_capture_default() &&
        std::none_of(captures.begin(), captures.end(),
                     [](const SgLambdaCapture *capture) {
                       return isSgThisExp(capture->get_capture_variable());
                     }))
      return nullptr;
    function = getEnclosingFunctionDeclaration(lambda);
  }
  return nullptr;
}

static bool isBaseClass(SgType *type, const SgClassDefinition *record) {
  auto *name = isSgNonrealType(type);
  auto *parameter =
      name != nullptr ? isSgNonrealDecl(name->get_declaration()) : nullptr;
  if (parameter != nullptr && !parameter->get_is_template_param())
    parameter = nullptr;
  for (SgBaseClass *base : record->get_inheritances()) {
    if (auto *dependent = isSgNonrealBaseClass(base)) {
      auto *written = isSgTemplateType(
          base->get_source_type()->stripType(SgType::STRIP_MODIFIER_TYPE));
      if (parameter != nullptr && written != nullptr &&
          parameter->get_template_parameter_depth() ==
              written->get_template_parameter_depth() &&
          parameter->get_template_parameter_position() ==
              written->get_template_parameter_position())
        return true;
      if (isEquivalentType(dependent->get_base_class_nonreal()->get_type(),
                           type))
        return true;
      continue;
    }
    SgClassDeclaration *declaration = base->get_base_class();
    if (declaration == nullptr)
      continue;
    if (isEquivalentType(declaration->get_type(), type))
      return true;
    auto *defining =
        isSgClassDeclaration(declaration->get_definingDeclaration());
    if (defining != nullptr && defining->get_definition() != nullptr &&
        isBaseClass(type, defining->get_definition()))
      return true;
  }
  return false;
}

// Can only a constant stand here?
static bool isInConstantExpression(SgExpression *expression) {
  for (SgNode *node = expression; !isSgScopeStatement(node);
       node = node->get_parent()) {
    if (isSgTemplateArgument(node) || isSgStaticAssertionDeclaration(node) ||
        isSgCaseOptionStmt(node))
      return true;
    if (auto *declaration = isSgVariableDeclaration(node))
      return declaration->get_is_constexpr();
  }
  return false;
}

static SgNode *qualifierOf(const SgNonrealDecl *name) {
  return SageBuilder::getDeclarationScopeOwner(
      isSgDeclarationScope(name->get_scope()));
}

// `object->Base<T>::name` needs all namespaces of the template if the type of
// the object depends on a template: Clang doesn't find the template otherwise.
static void qualifyFromGlobalScope(SgNonrealRefExp *name) {
  SgNonrealDecl *declaration =
      Outliner::buildNameFromNamespace(name->get_symbol()->get_declaration(),
                                       getEnclosingFunctionDeclaration(name));
  if (declaration == nullptr)
    return;
  name->set_symbol(
      isSgNonrealSymbol(declaration->get_symbol_from_symbol_table()));
  ASTtools::writeWholeQualifier(name, true);
}

// Is `Base<T>::name` a member of the object?  Only instances of the template
// know what the name means.  An object can also name a static member, but the
// address of a member isn't one of its object, and a constant is static.
static bool isImplicitBaseMember(SgNonrealRefExp *name,
                                 const SgClassDefinition *record) {
  SgNode *parent = name->get_parent();
  auto *access = isSgBinaryOp(parent);
  if ((isSgDotExp(parent) || isSgArrowExp(parent)) &&
      access->get_rhs_operand() == name)
    return false;
  auto *address = isSgAddressOfOp(parent);
  if (address != nullptr && address->get_address_operand_form() ==
                                SgAddressOfOp::e_address_operand_qualified_id)
    return false;
  auto *owner = isSgDeclarationStatement(
      qualifierOf(name->get_symbol()->get_declaration()));
  auto *qualifier = isSgNonrealDecl(owner);
  SgType *type = qualifier != nullptr ? qualifier->get_type() : nullptr;
  if (qualifier != nullptr)
    owner = qualifier->get_templateDeclaration();
  if (!isSgTemplateTypedefDeclaration(owner))
    if (auto *alias = isSgTypedefDeclaration(owner))
      type = alias->get_base_type();
  return type != nullptr &&
         isBaseClass(type->stripType(SgType::STRIP_TYPEDEF_TYPE), record) &&
         !isInConstantExpression(name);
}

// The calls of member functions and the members that use the object of the
// enclosing member function without writing `this`
struct ImplicitThisUses {
  std::vector<SgFunctionCallExp *> calls;
  std::vector<SgExpression *> members;

  bool empty() const { return calls.empty() && members.empty(); }
};

static ImplicitThisUses collectImplicitThisUses(SgBasicBlock *body) {
  ImplicitThisUses uses;
  const SgMemberFunctionDeclaration *function = findFunctionWithObject(body);
  const SgClassDefinition *record =
      function != nullptr ? isSgClassDefinition(function->get_scope())
                          : nullptr;
  for (SgNode *node : NodeQuery::querySubTree(body, V_SgExpression)) {
    auto *call = isSgFunctionCallExp(node);
    auto *name = isSgNonrealRefExp(node);
    const bool is_call = isImplicitMemberFunctionCall(call);
    if ((!is_call && !isImplicitMemberVarRef(isSgVarRefExp(node)) &&
         (name == nullptr || record == nullptr ||
          !isImplicitBaseMember(name, record))) ||
        ASTtools::belongsToNestedClass(node, body))
      continue;
    if (is_call)
      uses.calls.push_back(call);
    else
      uses.members.push_back(isSgExpression(node));
  }
  return uses;
}

static void replaceImplicitMemberFunctionCalls(
    const std::vector<SgFunctionCallExp *> &calls, SgVariableSymbol *sym) {
  for (SgFunctionCallExp *call : calls) {
    SgExpression *func_expr = call->get_function();
    if (func_expr == NULL || func_expr->get_parent() != call) {
      cerr << "REX_OUTLINER_INVARIANT[implicit-member-call-owner]: source "
              "callee must be owned directly by its call"
           << endl;
      ROSE_ABORT();
    }
    SgType *function_type = func_expr->get_type();
    if (function_type == NULL) {
      cerr << "REX_OUTLINER_INVARIANT[implicit-member-call-type]: source "
              "callee has no exact semantic type"
           << endl;
      ROSE_ABORT();
    }

    SgVarRefExp *this_ref = SageBuilder::buildVarRefExp(sym);
    ROSE_ASSERT(this_ref != NULL);

    // The strict binary-expression builder adopts detached operands.  The
    // callee is initially owned by the call, so detach that exact edge before
    // publishing it under the new arrow expression.
    call->set_function(NULL);
    func_expr->set_parent(NULL);
    if (call->get_function() != NULL || func_expr->get_parent() != NULL) {
      cerr << "REX_OUTLINER_INVARIANT[implicit-member-call-detach]: callee "
              "ownership was not detached exactly once"
           << endl;
      ROSE_ABORT();
    }

    SgArrowExp *arrow =
        SageBuilder::buildArrowExp(this_ref, func_expr, function_type);
    ROSE_ASSERT(arrow != NULL);
    SageInterface::publishGeneratedSubtreeOutputOwner(arrow, call);

    call->set_function(arrow);
    arrow->set_parent(call);
    if (call->get_function() != arrow || arrow->get_parent() != call ||
        arrow->get_lhs_operand() != this_ref ||
        arrow->get_rhs_operand() != func_expr ||
        this_ref->get_parent() != arrow || func_expr->get_parent() != arrow) {
      cerr << "REX_OUTLINER_INVARIANT[implicit-member-call-publish]: arrow "
              "receiver/callee ownership was not published exactly"
           << endl;
      ROSE_ABORT();
    }
  }
}

static void replaceImplicitMembers(const std::vector<SgExpression *> &members,
                                   SgVariableSymbol *sym) {
  for (SgExpression *member : members) {
    SgVarRefExp *this_ref = SageBuilder::buildVarRefExp(sym);
    ROSE_ASSERT(this_ref != NULL);

    // `base::member` keeps its qualification.
    SgExpression *member_ref = SageInterface::copyExpression(member);
    ROSE_ASSERT(member_ref != NULL);

    SgArrowExp *arrow = SageBuilder::buildArrowExp(this_ref, member_ref,
                                                   member_ref->get_type());
    ROSE_ASSERT(arrow != NULL);
    arrow->set_need_paren(member_ref->get_need_paren());
    member_ref->set_need_paren(false);
    SageInterface::publishGeneratedSubtreeOutputOwner(arrow, member);

    SageInterface::replaceExpression(member, arrow);
    if (auto *name = isSgNonrealRefExp(member_ref))
      qualifyFromGlobalScope(name);
  }
}

void ASTtools::replaceThis(SgBasicBlock *body, SgVariableDeclaration *pointer) {
  ThisExprSet_t this_exprs;
  collectThisExpressions(body, this_exprs);
  const ImplicitThisUses implicit_uses = collectImplicitThisUses(body);
  SgVariableSymbol *symbol = SageInterface::getFirstVarSym(pointer);
  ROSE_ASSERT(symbol != nullptr);
  for (const SgThisExp *object : this_exprs)
    if (auto *arrow = isSgArrowExp(object->get_parent()))
      if (auto *name = isSgNonrealRefExp(arrow->get_rhs_operand()))
        qualifyFromGlobalScope(name);
  replaceThisExprs(this_exprs, pointer);
  replaceImplicitMemberFunctionCalls(implicit_uses.calls, symbol);
  replaceImplicitMembers(implicit_uses.members, symbol);
}

SgBasicBlock *Outliner::Preprocess::transformThisExprs(SgBasicBlock *b) {
#ifdef __linux__
  if (enable_debug)
    cout << "Entering " << __PRETTY_FUNCTION__ << endl;
#endif
  if (b == nullptr) {
    return b;
  }
  // Find all 'this' expressions.
  ASTtools::ThisExprSet_t this_exprs;
  ASTtools::collectThisExpressions(b, this_exprs);
  // No transformation required.
  if (this_exprs.empty() && collectImplicitThisUses(b).empty()) {
#ifdef __linux__
    if (enable_debug)
      cout << "empty this expression set, exiting " << __PRETTY_FUNCTION__
           << " without create this shadow declaration. " << endl;
#endif
    return b;
  }

  if (enable_debug) {
    cout << "The input BB is:" << b << endl;
    b->get_file_info()->display();
  }
  // Get the exact class/current-instantiation identity for the receiver.
  SgSymbol *sym = NULL;
  SgType *this_pointer_type = NULL;
  const SgFunctionDefinition *func_def = ASTtools::findFirstFuncDef(b);
  const SgMemberFunctionDeclaration *member_decl = findFunctionWithObject(b);
  if (!this_exprs.empty())
    sym = getThisSymbolAndVerify(this_exprs, &this_pointer_type);
  // The type of `this` can have the names that the parameters of the templates
  // have in the class.
  if (this_exprs.empty() ||
      (isSgTemplateMemberFunctionDeclaration(member_decl) != NULL &&
       isSgClassDefinition(member_decl->get_parent()) == NULL)) {
    SgClassSymbol *class_symbol =
        getClassSymbolFromMemberFunctionDecl(member_decl);
    this_pointer_type = buildImplicitThisPointerType(class_symbol, member_decl);
    sym = getPublishedSymbolForThisPointerType(this_pointer_type);
  }
  if (sym == NULL || this_pointer_type == NULL ||
      isSgPointerType(this_pointer_type) == NULL ||
      (isSgClassSymbol(sym) == NULL && isSgNonrealSymbol(sym) == NULL)) {
    cerr << "REX_AST_INVARIANT[outliner-this-identity]: receiver requires an "
            "exact class/current-instantiation symbol and matching pointer "
            "type"
         << endl;
    ROSE_ABORT();
  }
  // Liao 10/27/2009
  // we have to consider the AST changes for both #pragma rose_outline and
  // #pragma omp parallel/task They have different layout: the first one has an
  // outlining target following the pragma
  //    generating an inner level BB and return it as the new outlining target
  //    can keep the this_ptr declaration
  // but the 2nd case has a child block as the outlining target
  //    the whole child block will be replaced and the this_ptr declaration will
  //    get lost
  // So the solution is to create the this__ptr__ declaration within the
  // enclosing member function definition No new inner level BB is created at
  // all.
  SgVariableDeclaration *decl = createThisShadowDecl(
      string("this__ptr__"), sym, const_cast<SgFunctionDefinition *>(func_def),
      this_pointer_type);
  ROSE_ASSERT(decl);
  Outliner::addThisPointer(decl->get_variables().front());

  // Replace instances of SgThisExp with the shadow variable.
  ASTtools::replaceThis(b, decl);
  if (enable_debug) {
    cout << "Debug Outliner::Preprocess::transformThisExprs() output BB is:"
         << b << endl;
    b->unparseToString();
  }

  return b;
}

// eof
