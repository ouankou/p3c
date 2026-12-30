#include "openmpDataEnvironment.h"

#include "ompSupport.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <set>
#include <utility>
#include <vector>

using namespace OmpSupport;
using namespace SageBuilder;
using namespace SageInterface;

namespace {

struct OmpListItemIdentity {
  SgVariableSymbol *root = nullptr;
  std::vector<SgVariableSymbol *> member_path;
};

SgVariableSymbol *extractClauseVariableSymbol(SgNode *node) {
  if (SgInitializedName *initialized_name = isSgInitializedName(node)) {
    return isSgVariableSymbol(
        initialized_name->search_for_symbol_from_symbol_table());
  }

  if (SgVarRefExp *var_ref = isSgVarRefExp(node)) {
    return var_ref->get_symbol();
  }

  if (SgPntrArrRefExp *array_ref = isSgPntrArrRefExp(node)) {
    return extractClauseVariableSymbol(array_ref->get_lhs_operand());
  }

  if (SgDotExp *dot = isSgDotExp(node)) {
    return extractClauseVariableSymbol(dot->get_lhs_operand());
  }

  if (SgArrowExp *arrow = isSgArrowExp(node)) {
    return extractClauseVariableSymbol(arrow->get_lhs_operand());
  }

  if (SgCastExp *cast_exp = isSgCastExp(node)) {
    return extractClauseVariableSymbol(cast_exp->get_operand());
  }

  if (SgUnaryOp *unary_op = isSgUnaryOp(node)) {
    return extractClauseVariableSymbol(unary_op->get_operand());
  }

  return nullptr;
}

bool buildOmpListItemIdentity(SgNode *node, OmpListItemIdentity &identity) {
  if (node == nullptr) {
    return false;
  }

  if (SgInitializedName *initialized_name = isSgInitializedName(node)) {
    SgVariableSymbol *symbol = isSgVariableSymbol(
        initialized_name->search_for_symbol_from_symbol_table());
    if (symbol == nullptr || identity.root != nullptr) {
      return false;
    }
    identity.root = symbol;
    return true;
  }

  if (SgVarRefExp *var_ref = isSgVarRefExp(node)) {
    if (var_ref->get_symbol() == nullptr || identity.root != nullptr) {
      return false;
    }
    identity.root = var_ref->get_symbol();
    return true;
  }

  if (SgPntrArrRefExp *array_ref = isSgPntrArrRefExp(node)) {
    // OpenMP treats an array item and sections/elements derived from that item
    // as the same underlying list-item identity for directive-wide uniqueness.
    return buildOmpListItemIdentity(array_ref->get_lhs_operand(), identity);
  }

  auto append_member = [&](SgExpression *lhs, SgExpression *rhs) {
    if (!buildOmpListItemIdentity(lhs, identity)) {
      return false;
    }
    SgVariableSymbol *member = extractClauseVariableSymbol(rhs);
    if (member == nullptr) {
      return false;
    }
    identity.member_path.push_back(member);
    return true;
  };

  if (SgDotExp *dot = isSgDotExp(node)) {
    return append_member(dot->get_lhs_operand(), dot->get_rhs_operand());
  }
  if (SgArrowExp *arrow = isSgArrowExp(node)) {
    return append_member(arrow->get_lhs_operand(), arrow->get_rhs_operand());
  }
  if (SgCastExp *cast_exp = isSgCastExp(node)) {
    return buildOmpListItemIdentity(cast_exp->get_operand(), identity);
  }
  if (SgUnaryOp *unary_op = isSgUnaryOp(node)) {
    return buildOmpListItemIdentity(unary_op->get_operand(), identity);
  }

  return false;
}

bool ompListItemIdentitiesConflict(const OmpListItemIdentity &lhs,
                                   const OmpListItemIdentity &rhs) {
  ROSE_ASSERT(lhs.root != nullptr && rhs.root != nullptr);
  if (lhs.root != rhs.root) {
    return false;
  }

  const size_t common_length =
      std::min(lhs.member_path.size(), rhs.member_path.size());
  for (size_t index = 0; index < common_length; ++index) {
    if (lhs.member_path[index] != rhs.member_path[index]) {
      return false;
    }
  }

  // Equal paths are the same list item. A proper-prefix path denotes an
  // aggregate item together with one of its parts, which OpenMP also forbids
  // on the same directive.
  return true;
}

std::vector<OmpListItemIdentity>
requireOpenMPClauseListItemIdentities(SgOmpVariablesClause *clause,
                                      const char *contract) {
  if (clause == nullptr || contract == nullptr ||
      clause->get_variables() == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[copyprivate-data-environment]: "
                 "clause has no typed variable list\n";
    ROSE_ABORT();
  }
  std::vector<OmpListItemIdentity> identities;
  for (SgExpression *expression : clause->get_variables()->get_expressions()) {
    OmpListItemIdentity identity;
    if (!buildOmpListItemIdentity(expression, identity) ||
        identity.root == nullptr) {
      std::cerr << "REX_OMP_AST_INVARIANT[" << contract
                << "]: clause item has no exact typed identity\n";
      ROSE_ABORT();
    }
    identities.push_back(std::move(identity));
  }
  if (identities.empty()) {
    std::cerr << "REX_OMP_AST_INVARIANT[" << contract
              << "]: clause owns an empty typed variable list\n";
    ROSE_ABORT();
  }
  return identities;
}

bool ompClauseMayCreatePrivateCopy(SgOmpClause *clause) {
  return isSgOmpPrivateClause(clause) != nullptr ||
         isSgOmpFirstprivateClause(clause) != nullptr ||
         isSgOmpLastprivateClause(clause) != nullptr ||
         isSgOmpLinearClause(clause) != nullptr ||
         isSgOmpReductionClause(clause) != nullptr ||
         isSgOmpTaskReductionClause(clause) != nullptr ||
         isSgOmpInReductionClause(clause) != nullptr;
}

bool hasOpenMPPrivateOrInheritedDataSharingForOrphanedSingle(
    const OmpListItemIdentity &item, SgOmpSingleStatement *single,
    SgSourceFile *source_file) {
  ROSE_ASSERT(item.root != nullptr && single != nullptr &&
              source_file != nullptr);

  // A lexically enclosed single construct gets its data-sharing attributes
  // from that parallel region.  The called-routine rule below applies only to
  // an orphaned single construct whose binding parallel region is dynamic.
  for (SgNode *ancestor = single->get_parent(); ancestor != nullptr;
       ancestor = ancestor->get_parent()) {
    if (isSgOmpParallelStatement(ancestor) != nullptr) {
      return false;
    }
  }

  SgInitializedName *declaration = item.root->get_declaration();
  if (declaration == nullptr) {
    std::cerr << "REX_OMP_AST_INVARIANT[copyprivate-data-environment]: "
                 "copyprivate identity has no exact declaration\n";
    ROSE_ABORT();
  }

  const bool is_c_or_cxx = source_file->get_C_only() ||
                           source_file->get_C99_only() ||
                           source_file->get_Cxx_only();
  if (is_c_or_cxx &&
      isSgFunctionParameterList(declaration->get_parent()) != nullptr) {
    if (declaration->get_type() == nullptr) {
      std::cerr << "REX_OMP_AST_INVARIANT[copyprivate-data-environment]: "
                   "function parameter has no exact type\n";
      ROSE_ABORT();
    }
    // C/C++ value parameters are automatic objects owned by each invocation.
    // Reference parameters instead inherit the data-sharing attribute of the
    // associated actual argument. An orphaned construct has a dynamic binding
    // parallel region, so its static helper definition cannot reject that
    // valid inherited category: a private actual makes the referenced item
    // private in the enclosing context.
    return true;
  }

  SgVariableDeclaration *variable_declaration =
      isSgVariableDeclaration(declaration->get_declaration());
  if (variable_declaration == nullptr ||
      SageInterface::isStatic(variable_declaration) ||
      SageInterface::isExtern(variable_declaration)) {
    return false;
  }

  SgScopeStatement *declaration_scope = declaration->get_scope();
  if (declaration_scope == nullptr ||
      isSgGlobal(declaration_scope) != nullptr ||
      isSgNamespaceDefinitionStatement(declaration_scope) != nullptr) {
    return false;
  }

  SgFunctionDefinition *single_function =
      SageInterface::getEnclosingFunctionDefinition(single);
  SgFunctionDefinition *declaration_function =
      SageInterface::getEnclosingFunctionDefinition(declaration);
  return single_function != nullptr && single_function == declaration_function;
}

bool createsOpenMPTeam(SgNode *node) {
  switch (node->variantT()) {
  case V_SgOmpParallelStatement:
  case V_SgOmpTeamsStatement:
  case V_SgOmpParallelMasterStatement:
  case V_SgOmpParallelMaskedStatement:
  case V_SgOmpParallelLoopStatement:
  case V_SgOmpParallelMasterTaskloopStatement:
  case V_SgOmpParallelMasterTaskloopSimdStatement:
  case V_SgOmpTargetParallelStatement:
  case V_SgOmpTargetParallelForStatement:
  case V_SgOmpTargetParallelForSimdStatement:
  case V_SgOmpTargetParallelLoopStatement:
  case V_SgOmpTargetTeamsStatement:
  case V_SgOmpTargetTeamsDistributeStatement:
  case V_SgOmpTargetTeamsDistributeSimdStatement:
  case V_SgOmpTargetTeamsLoopStatement:
  case V_SgOmpTargetTeamsDistributeParallelForStatement:
  case V_SgOmpTargetTeamsDistributeParallelForSimdStatement:
  case V_SgOmpTeamsDistributeStatement:
  case V_SgOmpTeamsDistributeSimdStatement:
  case V_SgOmpTeamsDistributeParallelForStatement:
  case V_SgOmpTeamsDistributeParallelForSimdStatement:
  case V_SgOmpTeamsLoopStatement:
    return true;
  default:
    return false;
  }
}

bool createsOpenMPTask(SgNode *node) {
  return isSgOmpTaskStatement(node) || isSgOmpTaskloopStatement(node) ||
         isSgOmpTaskloopSimdStatement(node) ||
         isSgOmpMasterTaskloopStatement(node) ||
         isSgOmpMasterTaskloopSimdStatement(node) ||
         isSgOmpMaskedTaskloopStatement(node) ||
         isSgOmpMaskedTaskloopSimdStatement(node);
}

class TaskDataEnvironmentConstruction {
  std::set<SgInitializedName *> threadprivate;

  static SgOmpClauseBodyStatement *enclosingRegion(SgNode *node) {
    for (node = node->get_parent(); node != nullptr; node = node->get_parent())
      if (auto *region = isSgOmpClauseBodyStatement(node)) {
        if (!isSgOmpMetadirectiveStatement(region))
          return region;
      }
    return nullptr;
  }

  static SgStatement *bodyOf(SgOmpClauseBodyStatement *region) {
    if (SgStatement *body = region->get_body())
      return body;
    for (SgNode *owner = region->get_parent(); owner != nullptr;
         owner = owner->get_parent()) {
      if (auto *metadirective = isSgOmpMetadirectiveStatement(owner)) {
        ASSERT_not_null(metadirective->get_body());
        return metadirective->get_body();
      }
      if (isSgOmpContextSelector(owner))
        return nullptr;
    }
    ROSE_ABORT();
  }

  static omp_construct_enum clauseAttribute(SgOmpClause *clause) {
    if (isSgOmpSharedClause(clause))
      return e_shared;
    if (isSgOmpFirstprivateClause(clause))
      return e_firstprivate;
    if (isSgOmpPrivateClause(clause))
      return e_private;
    if (isSgOmpLastprivateClause(clause))
      return e_lastprivate;
    if (isSgOmpLinearClause(clause))
      return e_linear;
    if (isSgOmpReductionClause(clause) || isSgOmpInReductionClause(clause) ||
        isSgOmpTaskReductionClause(clause))
      return e_reduction;
    if (isSgOmpCopyinClause(clause))
      return e_threadprivate;
    return e_unknown;
  }

  static omp_construct_enum
  explicitAttribute(SgInitializedName *variable,
                    SgOmpClauseBodyStatement *region) {
    omp_construct_enum result = e_unknown;
    for (SgOmpClause *clause : region->get_clauses()) {
      const omp_construct_enum attribute = clauseAttribute(clause);
      if (attribute == e_unknown)
        continue;
      for (const OmpListItemIdentity &identity :
           requireOpenMPClauseListItemIdentities(isSgOmpVariablesClause(clause),
                                                 "task-data-environment")) {
        if (identity.root->get_declaration() != variable)
          continue;
        if ((result == e_firstprivate && attribute == e_lastprivate) ||
            (result == e_lastprivate && attribute == e_firstprivate)) {
          result = e_firstprivate;
        } else {
          ROSE_ASSERT(result == e_unknown || result == attribute);
          result = attribute;
        }
      }
    }
    return result;
  }

  bool hasStaticStorage(SgInitializedName *variable) const {
    auto *declaration = isSgVariableDeclaration(variable->get_declaration());
    SgScopeStatement *scope = variable->get_scope();
    ASSERT_not_null(scope);
    return isSgGlobal(scope) || isSgNamespaceDefinitionStatement(scope) ||
           (declaration != nullptr && (SageInterface::isStatic(declaration) ||
                                       SageInterface::isExtern(declaration)));
  }

  // A member of a class is a part of the shared object, unless a region around
  // the use has its own copy of it.
  bool predeterminedShared(SgInitializedName *variable,
                           SgOmpClauseBodyStatement *region) const {
    if (isSgClassDefinition(variable->get_scope())) {
      while ((region = enclosingRegion(region)) != nullptr) {
        const omp_construct_enum attribute =
            explicitAttribute(variable, region);
        if (attribute != e_unknown)
          return attribute == e_shared;
      }
      return true;
    }
    return variable->get_is_predefined_identifier();
  }

  static bool loopIndexInRegion(SgInitializedName *variable,
                         SgOmpClauseBodyStatement *region, SgStatement *body) {
    if (isSgOmpForStatement(region) || isSgOmpSimdStatement(region) ||
        isSgOmpForSimdStatement(region) ||
        isSgOmpParallelMasterTaskloopStatement(region) ||
        isSgOmpParallelMasterTaskloopSimdStatement(region) ||
        (createsOpenMPTask(region) && !isSgOmpTaskStatement(region)))
      return SageInterface::getLoopIndexVariable(body) == variable;
    return false;
  }

  omp_construct_enum attribute(SgInitializedName *variable,
                               SgOmpClauseBodyStatement *region) const {
    const omp_construct_enum explicit_attribute =
        explicitAttribute(variable, region);
    if (explicit_attribute != e_unknown)
      return explicit_attribute;
    OmpListItemIdentity identity;
    identity.root =
        isSgVariableSymbol(variable->get_symbol_from_symbol_table());
    ASSERT_not_null(identity.root);
    if (threadprivate.count(variable) ||
        OmpSupport::isThreadLocal(identity.root->get_declaration()))
      return e_threadprivate;
    if (predeterminedShared(variable, region))
      return e_shared;
    SgStatement *body = bodyOf(region);
    ASSERT_not_null(body);
    if (isAncestor(body, variable))
      return hasStaticStorage(variable) ? e_shared : e_private;
    if (loopIndexInRegion(variable, region, body))
      return e_private;
    for (SgOmpClause *clause : region->get_clauses()) {
      auto *default_clause = isSgOmpDefaultClause(clause);
      if (default_clause == nullptr)
        continue;
      switch (default_clause->get_data_sharing()) {
      case SgOmpClause::e_omp_default_shared:
        return e_shared;
      case SgOmpClause::e_omp_default_private:
        return e_private;
      case SgOmpClause::e_omp_default_firstprivate:
        return e_firstprivate;
      case SgOmpClause::e_omp_default_none:
        std::cerr << "REX_OMP_SEMANTIC[task-data-environment]: variable '"
                  << variable->get_name()
                  << "' has no explicit attribute under default(none)\n";
        ROSE_ABORT();
      default:
        ROSE_ABORT();
      }
    }
    if (createsOpenMPTeam(region))
      return e_shared;
    SgOmpClauseBodyStatement *parent = enclosingRegion(region);
    const omp_construct_enum enclosing_attribute =
        parent != nullptr            ? attribute(variable, parent)
        : hasStaticStorage(variable) ? e_shared
                                     : e_private;
    if (createsOpenMPTask(region))
      return enclosing_attribute == e_shared ? e_shared : e_firstprivate;
    return enclosing_attribute;
  }

  bool refersToEnclosingStorage(SgVarRefExp *reference,
                                SgOmpTaskStatement *task,
                                SgStatement *body) const {
    SgInitializedName *variable = reference->get_symbol()->get_declaration();
    for (SgNode *owner = reference->get_parent();
         owner != body && owner != nullptr; owner = owner->get_parent()) {
      if (isSgOmpPrivateClause(owner))
        return false;
      if (isSgOmpContextSelector(owner))
        return false;
      if (auto *region = isSgOmpClauseBodyStatement(owner)) {
        if (region == task)
          break;
        if (isAncestor(bodyOf(region), reference) &&
            attribute(variable, region) == e_private)
          return false;
      }
    }
    return true;
  }

public:
  explicit TaskDataEnvironmentConstruction(SgSourceFile *file) {
    for (SgNode *node :
         NodeQuery::querySubTree(file, V_SgOmpThreadprivateStatement)) {
      auto *statement = isSgOmpThreadprivateStatement(node);
      for (SgExpression *expression : statement->get_variables()) {
        OmpListItemIdentity identity;
        ROSE_ASSERT(buildOmpListItemIdentity(expression, identity));
        threadprivate.insert(identity.root->get_declaration());
      }
    }
  }

  void construct(SgOmpTaskStatement *task,
                 SgOmpClauseBodyStatement *source_context,
                 const SgInitializedNamePtrList &generated_firstprivate,
                 const SgInitializedNamePtrList &generated_private) const {
    SgStatement *body = bodyOf(task);
    if (body == nullptr)
      return;
    std::set<SgInitializedName *> seen;
    SgInitializedNamePtrList firstprivate = generated_firstprivate;
    SgInitializedNamePtrList private_variables = generated_private;
    for (const auto *list : {&firstprivate, &private_variables})
      for (SgInitializedName *variable : *list) {
        ASSERT_not_null(variable);
        ROSE_ASSERT(seen.insert(variable).second);
      }
    auto classify = [&](SgInitializedName *variable) {
      ASSERT_not_null(variable);
      if (!seen.insert(variable).second || isAncestor(body, variable))
        return;
      switch (attribute(variable, source_context)) {
      case e_firstprivate:
        firstprivate.push_back(variable);
        break;
      case e_private:
        private_variables.push_back(variable);
        break;
      case e_shared:
      case e_threadprivate:
      case e_lastprivate:
      case e_linear:
      case e_reduction:
        break;
      default:
        ROSE_ABORT();
      }
    };
    for (SgNode *node : NodeQuery::querySubTree(body, V_SgVarRefExp)) {
      auto *reference = isSgVarRefExp(node);
      ASSERT_not_null(reference->get_symbol());
      SgInitializedName *variable = reference->get_symbol()->get_declaration();
      const bool is_member = isSgClassDefinition(variable->get_scope()) &&
                             !hasStaticStorage(variable);
      if (is_member && SageInterface::isMemberOfAnotherObject(reference))
        continue;
      if (refersToEnclosingStorage(reference, task, body))
        classify(reference->get_symbol()->get_declaration());
    }
    for (SgOmpClause *clause : task->get_clauses()) {
      if (isSgOmpFirstprivateClause(clause) || isSgOmpPrivateClause(clause))
        for (const auto &identity : requireOpenMPClauseListItemIdentities(
                 isSgOmpVariablesClause(clause), "task-data-environment"))
          classify(identity.root->get_declaration());
    }
    task->initialize_semantic_data_environment(firstprivate, private_variables);
  }
};

} // namespace

void validateCopyprivateClauses(SgSourceFile *sourceFile) {
  const Rose_STL_Container<SgNode *> copyprivate_clauses =
      NodeQuery::querySubTree(sourceFile, V_SgOmpCopyprivateClause);
  if (copyprivate_clauses.empty()) {
    return;
  }

  std::vector<OmpListItemIdentity> threadprivate_items;
  for (SgNode *node :
       NodeQuery::querySubTree(sourceFile, V_SgOmpThreadprivateStatement)) {
    SgOmpThreadprivateStatement *statement =
        isSgOmpThreadprivateStatement(node);
    ROSE_ASSERT(statement != nullptr);
    for (SgExpression *expression : statement->get_variables()) {
      OmpListItemIdentity identity;
      if (!buildOmpListItemIdentity(expression, identity) ||
          identity.root == nullptr) {
        std::cerr << "REX_OMP_AST_INVARIANT[copyprivate-data-environment]: "
                     "threadprivate item has no exact typed identity\n";
        ROSE_ABORT();
      }
      threadprivate_items.push_back(std::move(identity));
    }
  }

  for (SgNode *node : copyprivate_clauses) {
    SgOmpCopyprivateClause *copyprivate = isSgOmpCopyprivateClause(node);
    SgOmpClauseList *clause_list =
        copyprivate != nullptr ? isSgOmpClauseList(copyprivate->get_parent())
                               : nullptr;
    SgOmpSingleStatement *single =
        clause_list != nullptr
            ? isSgOmpSingleStatement(clause_list->get_parent())
            : nullptr;
    if (single == nullptr) {
      std::cerr << "REX_OMP_AST_INVARIANT[copyprivate-data-environment]: "
                   "copyprivate clause is not owned by a single construct\n";
      ROSE_ABORT();
    }

    const std::vector<OmpListItemIdentity> copied_items =
        requireOpenMPClauseListItemIdentities(copyprivate,
                                              "copyprivate-data-environment");
    for (const OmpListItemIdentity &copied : copied_items) {
      bool is_private =
          std::any_of(threadprivate_items.begin(), threadprivate_items.end(),
                      [&](const OmpListItemIdentity &threadprivate) {
                        return ompListItemIdentitiesConflict(copied,
                                                             threadprivate);
                      }) ||
          OmpSupport::isThreadLocal(copied.root->get_declaration());
      bool is_shared = false;

      for (SgNode *ancestor = single->get_parent();
           !is_private && !is_shared && ancestor != nullptr;
           ancestor = ancestor->get_parent()) {
        SgOmpClauseBodyStatement *context =
            isSgOmpClauseBodyStatement(ancestor);
        if (context == nullptr) {
          continue;
        }
        const bool reached_binding_parallel =
            isSgOmpParallelStatement(context) != nullptr;
        SgOmpClauseList *context_clauses = getOmpClauseList(context);
        ROSE_ASSERT(context_clauses != nullptr);
        bool has_explicit_private = false;
        bool has_explicit_shared = false;
        SgOmpDefaultClause *default_clause = nullptr;
        // Explicit item attributes override the default independently of
        // source clause order, so classify the complete clause list first.
        for (SgOmpClause *clause : context_clauses->get_clauses()) {
          if (SgOmpDefaultClause *candidate = isSgOmpDefaultClause(clause)) {
            if (default_clause != nullptr) {
              std::cerr << "REX_OMP_SEMANTIC[copyprivate-data-environment]: "
                           "enclosing context has multiple default clauses\n";
              ROSE_ABORT();
            }
            default_clause = candidate;
            continue;
          }
          SgOmpVariablesClause *variables = isSgOmpVariablesClause(clause);
          const bool creates_private = ompClauseMayCreatePrivateCopy(clause);
          const bool creates_shared = isSgOmpSharedClause(clause) != nullptr;
          if (variables == nullptr || (!creates_private && !creates_shared)) {
            continue;
          }
          const std::vector<OmpListItemIdentity> attributed =
              requireOpenMPClauseListItemIdentities(
                  variables, "copyprivate-data-environment");
          const bool matches = std::any_of(
              attributed.begin(), attributed.end(),
              [&](const OmpListItemIdentity &candidate) {
                return ompListItemIdentitiesConflict(copied, candidate);
              });
          if (matches) {
            has_explicit_private = has_explicit_private || creates_private;
            has_explicit_shared = has_explicit_shared || creates_shared;
          }
        }

        SgInitializedName *declaration = copied.root->get_declaration();
        SgStatement *body = context->get_body();
        SgVariableDeclaration *variable_declaration =
            declaration != nullptr
                ? isSgVariableDeclaration(declaration->get_declaration())
                : nullptr;
        // Lexical containment is sufficient only for automatic locals.
        // Static, extern, and thread-storage declarations remain shared or
        // threadprivate even when their declaration appears inside the
        // binding parallel region's body.
        const bool has_automatic_storage =
            variable_declaration != nullptr &&
            !SageInterface::isStatic(variable_declaration) &&
            !SageInterface::isExtern(variable_declaration) &&
            !OmpSupport::isThreadLocal(copied.root->get_declaration());
        const bool has_predetermined_private = has_automatic_storage &&
                                               body != nullptr &&
                                               isAncestor(body, declaration);
        if (has_explicit_private && has_explicit_shared) {
          std::cerr << "REX_OMP_SEMANTIC[copyprivate-data-environment]: "
                       "copyprivate list item has conflicting explicit "
                       "data-sharing attributes in an enclosing context\n";
          ROSE_ABORT();
        }
        if (has_predetermined_private && has_explicit_shared) {
          std::cerr << "REX_OMP_SEMANTIC[copyprivate-data-environment]: "
                       "predetermined private item is explicitly shared in "
                       "an enclosing context\n";
          ROSE_ABORT();
        }

        if (has_explicit_private || has_predetermined_private) {
          is_private = true;
        } else if (has_explicit_shared) {
          is_shared = true;
        } else if (default_clause != nullptr) {
          switch (default_clause->get_data_sharing()) {
          case SgOmpClause::e_omp_default_private:
          case SgOmpClause::e_omp_default_firstprivate:
            is_private = true;
            break;
          case SgOmpClause::e_omp_default_shared:
            is_shared = true;
            break;
          case SgOmpClause::e_omp_default_none:
            break;
          case SgOmpClause::e_omp_default_unknown:
          case SgOmpClause::e_omp_default_variant:
          case SgOmpClause::e_omp_default_last:
            std::cerr
                << "REX_OMP_AST_INVARIANT[copyprivate-data-environment]: "
                   "enclosing context has an invalid default data-sharing "
                   "kind\n";
            ROSE_ABORT();
          }
        }

        // The nearest enclosing parallel region determines the data-sharing
        // environment seen by this single construct. An item that is private
        // in an outer region is shared when referenced from a nested parallel
        // region unless the inner region gives it another attribute, so an
        // outer clause or declaration must not override the binding region.
        if (reached_binding_parallel) {
          break;
        }
      }

      if (!is_private && !is_shared) {
        is_private = hasOpenMPPrivateOrInheritedDataSharingForOrphanedSingle(
            copied, single, sourceFile);
      }

      if (!is_private) {
        std::cerr << "REX_OMP_SEMANTIC[copyprivate-data-environment]: "
                     "copyprivate list item '"
                  << copied.root->get_name().getString()
                  << "' is neither threadprivate nor private in an enclosing "
                     "context\n";
        ROSE_ABORT();
      }
    }
  }
}

void completeTaskDataEnvironments(SgSourceFile *file) {
  const std::vector<SgNode *> tasks =
      NodeQuery::querySubTree(file, V_SgOmpTaskStatement);
  if (tasks.empty())
    return;
  TaskDataEnvironmentConstruction environments(file);
  for (SgNode *task : tasks)
    environments.construct(isSgOmpTaskStatement(task),
                           isSgOmpTaskStatement(task), {}, {});
}

namespace OmpSupport {

void initializeTaskDataEnvironment(
    SgOmpTaskStatement *task, SgOmpClauseBodyStatement *source_context,
    const SgInitializedNamePtrList &generated_firstprivate,
    const SgInitializedNamePtrList &generated_private) {
  ASSERT_not_null(task);
  ASSERT_not_null(source_context);
  SgSourceFile *source = getEnclosingSourceFile(source_context);
  ASSERT_not_null(source);
  TaskDataEnvironmentConstruction(source).construct(
      task, source_context, generated_firstprivate, generated_private);
}

} // namespace OmpSupport
