#include "openmpDirectives.h"

#include "directivePositions.h"

#include "ompSupport.h"
#include "sage3basic.h"
#include "sageBuilder.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {

[[noreturn]] void fail(const char *category, const std::string &detail) {
  std::cerr << "REX_OMP_AST_INVARIANT[" << category << "]: " << detail << '\n';
  ROSE_ABORT();
}

[[noreturn]] void refuse(const char *rule, const std::string &detail) {
  std::cerr << "REX_OMP_SEMANTIC[" << rule << "]: " << detail << '\n';
  ROSE_ABORT();
}

template <typename Directive>
Directive *withClauses(Directive *directive, const RoupOmpDirective &tree,
                       const OpenMPClauses &clauses) {
  clauses.append(directive, tree.clauses);
  return directive;
}

template <typename Directive> Directive *withBody(SgStatement *body) {
  Directive *directive = nullptr;
  if constexpr (std::is_base_of<SgOmpClauseBodyStatement, Directive>::value)
    directive = new Directive(body, new SgOmpClauseList());
  else
    directive = new Directive(body);
  if (body != nullptr)
    body->set_parent(directive);
  return directive;
}

template <typename Directive>
SgStatement *buildConstruct(const RoupOmpDirective &tree,
                            const OpenMPClauses &clauses, SgStatement *body) {
  return withClauses(withBody<Directive>(body), tree, clauses);
}

template <typename Directive>
SgStatement *buildStandalone(const RoupOmpDirective &tree,
                             const OpenMPClauses &clauses) {
  return withClauses(new Directive(new SgOmpClauseList()), tree, clauses);
}

template <typename Directive>
SgStatement *buildDeclarative(const RoupOmpDirective &tree,
                              const OpenMPClauses &clauses) {
  return withClauses(new Directive(), tree, clauses);
}

// The variable of a list item and the members that lead to its part, such as
// "s", "a" and "b" for "s.a[1].b". Elements and sections of an array count as
// the array.
std::vector<SgVariableSymbol *> pathOf(SgExpression *item) {
  if (auto *reference = isSgVarRefExp(item))
    return {reference->get_symbol()};
  if (auto *mapped = isSgOmpMapItem(item))
    return pathOf(mapped->get_expression());
  if (auto *operation = isSgUnaryOp(item))
    return pathOf(operation->get_operand());
  auto *operation = isSgBinaryOp(item);
  if (operation == nullptr)
    return {};
  std::vector<SgVariableSymbol *> path = pathOf(operation->get_lhs_operand());
  if (isSgDotExp(operation) != nullptr || isSgArrowExp(operation) != nullptr) {
    const auto member = pathOf(operation->get_rhs_operand());
    path.insert(path.end(), member.begin(), member.end());
  }
  return path;
}

// A list item and a part of it can't be in different clauses, either.
bool isSameOrPart(const std::vector<SgVariableSymbol *> &first,
                  const std::vector<SgVariableSymbol *> &second) {
  const size_t length = std::min(first.size(), second.size());
  return length > 0 &&
         std::equal(first.begin(), first.begin() + length, second.begin());
}

void requireDifferentItems(SgOmpTargetUpdateStatement *update) {
  std::vector<std::vector<SgVariableSymbol *>> earlier;
  for (SgOmpClause *clause : update->get_clauses()) {
    if (isSgOmpToClause(clause) == nullptr &&
        isSgOmpFromClause(clause) == nullptr)
      continue;
    std::vector<std::vector<SgVariableSymbol *>> items;
    for (SgExpression *item :
         isSgOmpVariablesClause(clause)->get_variables()->get_expressions()) {
      items.push_back(pathOf(item));
      for (const auto &other : earlier)
        if (isSameOrPart(items.back(), other))
          refuse("directive-list-item-uniqueness",
                 "target update repeats an OpenMP list item across clauses");
    }
    earlier.insert(earlier.end(), items.begin(), items.end());
  }
}

// The items of a clause that can give each thread or task its own variable
SgExpressionPtrList privateItems(SgOmpClause *clause) {
  switch (clause->variantT()) {
  case V_SgOmpPrivateClause:
  case V_SgOmpFirstprivateClause:
  case V_SgOmpLastprivateClause:
  case V_SgOmpLinearClause:
  case V_SgOmpReductionClause:
  case V_SgOmpTaskReductionClause:
  case V_SgOmpInReductionClause:
    return isSgOmpVariablesClause(clause)->get_variables()->get_expressions();
  case V_SgOmpInductionClause: {
    SgExpressionPtrList items;
    for (SgOmpInductionItem *item : isSgOmpInductionClause(clause)->get_items())
      if (item->get_kind() != SgOmpClause::e_omp_induction_item_step)
        items.push_back(item->get_expression());
    return items;
  }
  default:
    return {};
  }
}

// "allocate" says where the private variables of the same directive are.
void requirePrivateItems(const RoupOmpDirective &tree, SgStatement *directive) {
  if (tree.kind == ROUP_OMP_DIRECTIVE_KIND_ALLOCATORS ||
      std::none_of(tree.clauses.items, tree.clauses.items + tree.clauses.count,
                   [](const RoupOmpClause &clause) {
                     return clause.payload.tag ==
                            ROUP_OMP_CLAUSE_PAYLOAD_ALLOCATE;
                   }))
    return;
  std::vector<SgOmpAllocateClause *> allocations;
  std::vector<std::vector<SgVariableSymbol *>> items;
  // A combined directive can be several statements.
  while (isSgOmpClauseStatement(directive) != nullptr ||
         isSgOmpClauseBodyStatement(directive) != nullptr) {
    for (SgOmpClause *clause :
         OmpSupport::getOmpClauseList(directive)->get_clauses()) {
      if (auto *allocation = isSgOmpAllocateClause(clause))
        allocations.push_back(allocation);
      for (SgExpression *item : privateItems(clause))
        items.push_back(pathOf(item));
    }
    auto *outer = isSgOmpClauseBodyStatement(directive);
    directive = outer != nullptr && outer->get_source_form_is_combined()
                    ? outer->get_body()
                    : nullptr;
  }
  for (SgOmpAllocateClause *allocation : allocations)
    for (SgExpression *item : allocation->get_variables()->get_expressions()) {
      const std::vector<SgVariableSymbol *> path = pathOf(item);
      if (path.empty())
        fail("allocate-list-item", "an allocate list item is not a variable");
      if (std::none_of(items.begin(), items.end(), [&path](const auto &other) {
            return isSameOrPart(path, other);
          }))
        refuse("allocate-private-list-item",
               "allocate list item '" + path.back()->get_name().getString() +
                   "' has no data-sharing clause on the same directive that "
                   "may create its private copy");
    }
}

SgStatement *buildTargetUpdate(const RoupOmpDirective &tree,
                               const OpenMPClauses &clauses) {
  auto *update = new SgOmpTargetUpdateStatement(new SgOmpClauseList());
  clauses.append(update, tree.clauses);
  requireDifferentItems(update);
  return update;
}

bool belongsToParallel(const RoupOmpClause &tree) {
  switch (tree.payload.tag) {
  case ROUP_OMP_CLAUSE_PAYLOAD_IF:
    return tree.directive_name_modifier == nullptr ||
           *tree.directive_name_modifier != ROUP_OMP_DIRECTIVE_KIND_SIMD;
  case ROUP_OMP_CLAUSE_PAYLOAD_COPYIN:
  case ROUP_OMP_CLAUSE_PAYLOAD_DEFAULT:
  case ROUP_OMP_CLAUSE_PAYLOAD_NUM_THREADS:
  case ROUP_OMP_CLAUSE_PAYLOAD_PROC_BIND:
  case ROUP_OMP_CLAUSE_PAYLOAD_SHARED:
    return true;
  default:
    return false;
  }
}

// "parallel" and a worksharing construct that is its body
template <typename Worksharing>
SgStatement *buildParallel(const RoupOmpDirective &tree,
                           const OpenMPClauses &clauses, SgStatement *body) {
  auto *worksharing = withBody<Worksharing>(body);
  auto *parallel = withBody<SgOmpParallelStatement>(worksharing);
  parallel->set_source_form_is_combined(true);
  for (size_t index = 0; index < tree.clauses.count; ++index) {
    const RoupOmpClause &clause_tree = tree.clauses.items[index];
    SgOmpClause *clause = clauses.build(clause_tree);
    clause->initialize_combined_source_order(index);
    if (belongsToParallel(clause_tree))
      OmpSupport::addOmpClause(parallel, clause);
    else
      OmpSupport::addOmpClause(worksharing, clause);
  }
  return parallel;
}

SgStatement *buildCritical(const RoupOmpDirective &tree,
                           const OpenMPClauses &clauses, SgStatement *body) {
  const std::string name = tree.parameter != nullptr
                               ? stringOf(tree.parameter->critical_section)
                               : "";
  auto *directive =
      new SgOmpCriticalStatement(body, new SgOmpClauseList(), name);
  if (body != nullptr)
    body->set_parent(directive);
  return withClauses(directive, tree, clauses);
}

// Without exactly one construct, "cancel" and "cancellation point" mean
// nothing.
template <typename Directive>
SgStatement *buildCancellation(const RoupOmpDirective &tree,
                               const OpenMPClauses &clauses) {
  const RoupOmpClause *items = tree.clauses.items;
  const auto constructs = std::count_if(
      items, items + tree.clauses.count, [](const RoupOmpClause &clause) {
        return clause.payload.tag ==
               ROUP_OMP_CLAUSE_PAYLOAD_CANCELLED_CONSTRUCT;
      });
  if (constructs != 1)
    refuse("cancelled-construct",
           "the directive has to name one construct to cancel");
  return withClauses(new Directive(new SgOmpClauseList()), tree, clauses);
}

SgExpression *buildListItem(const RoupOmpDeclareTargetListItem &item,
                            const OpenMPClauses &clauses) {
  return clauses.expressions().buildName(item.name);
}

SgExpression *buildListItem(const RoupClauseItem &item,
                            const OpenMPClauses &clauses) {
  return clauses.expressions().build(item.variable);
}

// The variable in "flush acq_rel (variable)", or null. OpenMP 5.0 has the list
// there, and OpenMP 6.0 a constant that belongs to the clause.
SgExpression *buildFlushedVariable(const RoupOmpClausePayload &clause,
                                   const OpenMPClauses &clauses) {
  if (clause.tag != ROUP_OMP_CLAUSE_PAYLOAD_MEMORY_ORDER ||
      clause.memory_order.use_semantics == nullptr)
    return nullptr;
  SgExpression *argument =
      clauses.expressions().build(*clause.memory_order.use_semantics);
  return SageInterface::isIntegralConstantExpression(argument) ? nullptr
                                                               : argument;
}

SgStatement *buildFlush(const RoupOmpDirective &tree,
                        const OpenMPClauses &clauses) {
  auto *directive = new SgOmpFlushStatement(new SgOmpClauseList());
  for (size_t index = 0; index < tree.clauses.count; ++index) {
    RoupOmpClause clause = tree.clauses.items[index];
    if (SgExpression *variable =
            buildFlushedVariable(clause.payload, clauses)) {
      directive->append_variable(variable);
      clause.payload.memory_order.use_semantics = nullptr;
    }
    OmpSupport::addOmpClause(directive, clauses.build(clause));
  }
  if (tree.parameter == nullptr)
    return directive;
  const RoupClauseItemList &items = tree.parameter->flush_list;
  for (size_t index = 0; index < items.count; ++index)
    directive->append_variable(buildListItem(items.items[index], clauses));
  return directive;
}

SgStatement *buildAllocate(const RoupOmpDirective &tree,
                           const OpenMPClauses &clauses) {
  auto *directive = new SgOmpAllocateStatement(new SgOmpClauseList());
  withClauses(directive, tree, clauses);
  const RoupClauseItemList &items = tree.parameter->allocate_list;
  for (size_t index = 0; index < items.count; ++index)
    directive->append_variable(buildListItem(items.items[index], clauses));
  return directive;
}

SgStatement *buildThreadprivate(const RoupOmpDirective &tree,
                                const OpenMPClauses &clauses) {
  auto *directive = new SgOmpThreadprivateStatement();
  const RoupClauseItemList &items = tree.parameter->threadprivate_list;
  for (size_t index = 0; index < items.count; ++index) {
    SgExpression *variable = buildListItem(items.items[index], clauses);
    directive->get_variables().push_back(variable);
    variable->set_parent(directive);
  }
  directive->set_definingDeclaration(directive);
  return directive;
}

template <typename Items>
SgExprListExp *buildListItems(const Items &items,
                              const OpenMPClauses &clauses) {
  SgExprListExp *list = SageBuilder::buildExprListExp();
  for (size_t index = 0; index < items.count; ++index)
    list->append_expression(buildListItem(items.items[index], clauses));
  return list;
}

SgStatement *buildGroupprivate(const RoupOmpDirective &tree,
                               const OpenMPClauses &clauses) {
  SgExprListExp *variables =
      buildListItems(tree.parameter->groupprivate_list, clauses);
  auto *directive =
      new SgOmpGroupprivateStatement(variables, new SgOmpClauseList());
  variables->set_parent(directive);
  return withClauses(directive, tree, clauses);
}

// OpenMP 6.0 writes "declare_target".
template <typename Directive>
Directive *withSpelling(Directive *directive, const RoupOmpDirective &tree) {
  directive->set_use_underscore_spelling(tree.source_alias != nullptr);
  return directive;
}

SgStatement *buildDeclareTarget(const RoupOmpDirective &tree,
                                const OpenMPClauses &clauses) {
  auto *directive = withSpelling(new SgOmpDeclareTargetStatement(), tree);
  if (tree.parameter != nullptr) {
    SgExprListExp *names =
        buildListItems(tree.parameter->declare_target_list, clauses);
    auto *clause = new SgOmpToClause(names, SgOmpClause::e_omp_to_kind_unknown);
    names->set_parent(clause);
    clause->set_declare_target_extended_list(true);
    SageInterface::setOneSourcePositionForTransformation(clause);
    OmpSupport::addOmpClause(directive, clause);
  }
  return withClauses(directive, tree, clauses);
}

SgStatement *buildDepobj(const RoupOmpDirective &tree,
                         const OpenMPClauses &clauses) {
  if (tree.parameter == nullptr)
    unsupportedInOpenMP("depobj without an object");
  SgExpression *object = clauses.expressions().build(tree.parameter->depobj);
  auto *directive = new SgOmpDepobjStatement(new SgOmpClauseList(), object);
  object->set_parent(directive);
  return withClauses(directive, tree, clauses);
}

bool hasVirtualBase(SgClassDefinition *definition) {
  for (SgBaseClass *base : definition->get_inheritances()) {
    auto *declaration =
        base->get_base_class() != nullptr
            ? isSgClassDeclaration(
                  base->get_base_class()->get_definingDeclaration())
            : nullptr;
    if (base->get_baseClassModifier()->isVirtual() ||
        (declaration != nullptr &&
         hasVirtualBase(declaration->get_definition())))
      return true;
  }
  return false;
}

void requireMapperType(SgType *type) {
  const bool is_cxx = SageInterface::is_Cxx_language();
  auto *object = isSgClassType(type->stripType(SgType::STRIP_MODIFIER_TYPE |
                                               SgType::STRIP_TYPEDEF_TYPE));
  if (object == nullptr)
    refuse("declare-mapper-type",
           is_cxx ? "C++ mapper type must be a struct, union, or class type"
                  : "C mapper type must be a struct or union type");
  auto *declaration = isSgClassDeclaration(
      object->get_declaration()->get_definingDeclaration());
  if (declaration == nullptr)
    fail("declare-mapper-type", "the type of the mapper has no definition");
  if (is_cxx && hasVirtualBase(declaration->get_definition()))
    refuse("declare-mapper-virtual-base",
           "C++ mapper type must not be derived from a virtual base class");
}

SgStatement *buildDeclareMapper(const RoupOmpDirective &tree,
                                const OpenMPClauses &clauses) {
  const RoupOmpDeclareMapper &mapper = tree.parameter->declare_mapper;
  if (std::none_of(tree.clauses.items, tree.clauses.items + tree.clauses.count,
                   [](const RoupOmpClause &clause) {
                     return clause.payload.tag == ROUP_OMP_CLAUSE_PAYLOAD_MAP;
                   }))
    refuse("declare-mapper-map-clause",
           "declare mapper requires at least one map clause");
  SgType *type = clauses.expressions().buildType(mapper.type_name);
  requireMapperType(type);

  // The variable of the mapper is visible in its clauses only.
  SgDeclarationScope *scope = SageBuilder::buildDeclarationScope();
  const std::string name = stringOf(mapper.variable);
  SageBuilder::buildSemanticAuxiliaryVariableDeclaration(name, type, nullptr,
                                                         scope);
  auto *directive = new SgOmpDeclareMapperStatement();
  SageBuilder::setNonrealDeclarationScope(directive, scope);

  const RoupOmpMapperId *identifier = mapper.identifier;
  directive->set_identifier_is_explicit(identifier != nullptr);
  if (identifier == nullptr || identifier->tag == ROUP_OMP_MAPPER_ID_DEFAULT) {
    directive->set_identifier(
        SgOmpClause::e_omp_declare_mapper_identifier_default);
  } else {
    directive->set_identifier(
        SgOmpClause::e_omp_declare_mapper_identifier_user);
    SgOmpNameExpression *user = buildOpenMPName(stringOf(identifier->user));
    directive->set_user_defined_identifier(user);
    user->set_parent(directive);
  }
  SgTypeExpression *type_expression = SageBuilder::buildTypeExpression(type);
  directive->set_mapper_type(type_expression);
  type_expression->set_parent(directive);
  SgVarRefExp *variable =
      SageBuilder::buildVarRefExp(scope->lookup_variable_symbol(name));
  directive->set_mapper_variable(variable);
  variable->set_parent(directive);
  withClauses(directive, tree, clauses.within(scope));

  const auto isMapped = [variable](SgExpression *item) {
    const std::vector<SgVariableSymbol *> path = pathOf(item);
    return !path.empty() && path.front() == variable->get_symbol();
  };
  const auto mapsVariable = [&isMapped](SgOmpClause *clause) {
    auto *map = isSgOmpMapClause(clause);
    if (map == nullptr)
      return false;
    const SgExpressionPtrList &items = map->get_variables()->get_expressions();
    return std::any_of(items.begin(), items.end(), isMapped);
  };
  const SgOmpClausePtrList &mapped = directive->get_clauses();
  if (std::none_of(mapped.begin(), mapped.end(), mapsVariable))
    refuse("declare-mapper-map-clause",
           "declare mapper requires a map clause that maps its variable");
  return directive;
}

// Null if the directive has a body
SgStatement *buildWithoutBody(const RoupOmpDirective &tree,
                              const OpenMPClauses &clauses) {
  switch (tree.kind) {
  case ROUP_OMP_DIRECTIVE_KIND_ALLOCATE:
    return buildAllocate(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_ASSUMES:
    return buildDeclarative<SgOmpAssumesStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_BARRIER:
    return new SgOmpBarrierStatement();
  case ROUP_OMP_DIRECTIVE_KIND_BEGIN_ASSUMES:
    return buildDeclarative<SgOmpBeginAssumesStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_BEGIN_DECLARE_TARGET:
    return withClauses(
        withSpelling(new SgOmpBeginDeclareTargetStatement(), tree), tree,
        clauses);
  case ROUP_OMP_DIRECTIVE_KIND_BEGIN_DECLARE_VARIANT:
    return buildDeclarative<SgOmpBeginDeclareVariantStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_CANCEL:
    return buildCancellation<SgOmpCancelStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_CANCELLATION_POINT:
    return buildCancellation<SgOmpCancellationPointStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_DECLARE_MAPPER:
    return buildDeclareMapper(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_DECLARE_TARGET:
    return buildDeclareTarget(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_DEPOBJ:
    return buildDepobj(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_END_ASSUME:
    return new SgOmpEndAssumeStatement();
  case ROUP_OMP_DIRECTIVE_KIND_END_ASSUMES:
    return new SgOmpEndAssumesStatement();
  case ROUP_OMP_DIRECTIVE_KIND_END_DECLARE_TARGET:
    return withSpelling(new SgOmpEndDeclareTargetStatement(), tree);
  case ROUP_OMP_DIRECTIVE_KIND_END_DECLARE_VARIANT:
    return new SgOmpEndDeclareVariantStatement();
  case ROUP_OMP_DIRECTIVE_KIND_ERROR:
    return buildStandalone<SgOmpErrorStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_FLUSH:
    return buildFlush(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_GROUPPRIVATE:
    return buildGroupprivate(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_INTEROP:
    return buildStandalone<SgOmpInteropStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_NOTHING:
    return new SgOmpNothingStatement();
  case ROUP_OMP_DIRECTIVE_KIND_ORDERED:
    // With dependences, the directive stands alone.
    return std::any_of(
               tree.clauses.items, tree.clauses.items + tree.clauses.count,
               [](const RoupOmpClause &clause) {
                 return clause.payload.tag == ROUP_OMP_CLAUSE_PAYLOAD_DOACROSS;
               })
               ? buildStandalone<SgOmpOrderedDependStatement>(tree, clauses)
               : nullptr;
  case ROUP_OMP_DIRECTIVE_KIND_REQUIRES:
    return buildDeclarative<SgOmpRequiresStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_SCAN:
    return buildStandalone<SgOmpScanStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_ENTER_DATA:
    return buildStandalone<SgOmpTargetEnterDataStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_EXIT_DATA:
    return buildStandalone<SgOmpTargetExitDataStatement>(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_UPDATE:
    return buildTargetUpdate(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_TASKWAIT:
    return withClauses(new SgOmpTaskwaitStatement(), tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_TASKYIELD:
    return new SgOmpTaskyieldStatement();
  case ROUP_OMP_DIRECTIVE_KIND_THREADPRIVATE:
    return buildThreadprivate(tree, clauses);
  case ROUP_OMP_DIRECTIVE_KIND_DECLARE_INDUCTION:
    unsupportedInOpenMP("the declare induction directive");
  case ROUP_OMP_DIRECTIVE_KIND_DECLARE_REDUCTION:
    unsupportedInOpenMP("the declare reduction directive");
  case ROUP_OMP_DIRECTIVE_KIND_DECLARE_SIMD:
  case ROUP_OMP_DIRECTIVE_KIND_DECLARE_VARIANT:
    fail("function-directive",
         "a directive for a function stands in another directive");
  case ROUP_OMP_DIRECTIVE_KIND_TASK_ITERATION:
    unsupportedInOpenMP("the task_iteration directive");
  case ROUP_OMP_DIRECTIVE_KIND_END_METADIRECTIVE:
    fail("paired-end", "unmatched C/C++ OpenMP end directive");
  default:
    return nullptr;
  }
}

// The body is null for a variant.
SgStatement *buildWithBody(const RoupOmpDirective &tree,
                           const OpenMPClauses &clauses, SgStatement *body) {
  switch (tree.kind) {
  case ROUP_OMP_DIRECTIVE_KIND_ASSUME:
    return buildConstruct<SgOmpAssumeStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_ATOMIC:
    return buildConstruct<SgOmpAtomicStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_CRITICAL:
    return buildCritical(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_DISPATCH:
    return buildConstruct<SgOmpDispatchStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_DISTRIBUTE:
    return buildConstruct<SgOmpDistributeStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_DISTRIBUTE_PARALLEL_FOR:
    return buildConstruct<SgOmpDistributeParallelForStatement>(tree, clauses,
                                                               body);
  case ROUP_OMP_DIRECTIVE_KIND_DISTRIBUTE_PARALLEL_FOR_SIMD:
    return buildConstruct<SgOmpDistributeParallelForSimdStatement>(
        tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_DISTRIBUTE_SIMD:
    return buildConstruct<SgOmpDistributeSimdStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_FOR:
    return buildConstruct<SgOmpForStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_FOR_SIMD:
    return buildConstruct<SgOmpForSimdStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_FUSE:
    return buildConstruct<SgOmpFuseStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_INTERCHANGE:
    return buildConstruct<SgOmpInterchangeStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_LOOP:
    return buildConstruct<SgOmpLoopStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_MASKED:
    return buildConstruct<SgOmpMaskedStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_MASKED_TASKLOOP:
    return buildConstruct<SgOmpMaskedTaskloopStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_MASKED_TASKLOOP_SIMD:
    return buildConstruct<SgOmpMaskedTaskloopSimdStatement>(tree, clauses,
                                                            body);
  case ROUP_OMP_DIRECTIVE_KIND_MASTER:
    return buildConstruct<SgOmpMasterStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_MASTER_TASKLOOP:
    return buildConstruct<SgOmpMasterTaskloopStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_MASTER_TASKLOOP_SIMD:
    return buildConstruct<SgOmpMasterTaskloopSimdStatement>(tree, clauses,
                                                            body);
  case ROUP_OMP_DIRECTIVE_KIND_BEGIN_METADIRECTIVE:
  case ROUP_OMP_DIRECTIVE_KIND_METADIRECTIVE:
    return buildConstruct<SgOmpMetadirectiveStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_ORDERED:
    return buildConstruct<SgOmpOrderedStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL:
    return buildConstruct<SgOmpParallelStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_FOR:
    return buildParallel<SgOmpForStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_FOR_SIMD:
    return buildParallel<SgOmpForSimdStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_LOOP:
    return buildConstruct<SgOmpParallelLoopStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_MASKED:
    return buildConstruct<SgOmpParallelMaskedStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_MASTER:
    return buildConstruct<SgOmpParallelMasterStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_MASTER_TASKLOOP:
    return buildConstruct<SgOmpParallelMasterTaskloopStatement>(tree, clauses,
                                                                body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_MASTER_TASKLOOP_SIMD:
    return buildConstruct<SgOmpParallelMasterTaskloopSimdStatement>(
        tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL_SECTIONS:
    return buildParallel<SgOmpSectionsStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_REVERSE:
    return buildConstruct<SgOmpReverseStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_SCOPE:
    return buildConstruct<SgOmpScopeStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_SECTION:
    return buildConstruct<SgOmpSectionStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_SECTIONS:
    return buildConstruct<SgOmpSectionsStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_SIMD:
    return buildConstruct<SgOmpSimdStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_SINGLE:
    return buildConstruct<SgOmpSingleStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET:
    return buildConstruct<SgOmpTargetStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_DATA:
    return tree.source_alias != nullptr
               ? buildConstruct<SgOmpTargetDataCompositeStatement>(
                     tree, clauses, body)
               : buildConstruct<SgOmpTargetDataStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_PARALLEL:
    return buildConstruct<SgOmpTargetParallelStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_PARALLEL_FOR:
    return buildConstruct<SgOmpTargetParallelForStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_PARALLEL_FOR_SIMD:
    return buildConstruct<SgOmpTargetParallelForSimdStatement>(tree, clauses,
                                                               body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_PARALLEL_LOOP:
    return buildConstruct<SgOmpTargetParallelLoopStatement>(tree, clauses,
                                                            body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_SIMD:
    return buildConstruct<SgOmpTargetSimdStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_TEAMS:
    return buildConstruct<SgOmpTargetTeamsStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_TEAMS_DISTRIBUTE:
    return buildConstruct<SgOmpTargetTeamsDistributeStatement>(tree, clauses,
                                                               body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_TEAMS_DISTRIBUTE_PARALLEL_FOR:
    return buildConstruct<SgOmpTargetTeamsDistributeParallelForStatement>(
        tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_TEAMS_DISTRIBUTE_PARALLEL_FOR_SIMD:
    return buildConstruct<SgOmpTargetTeamsDistributeParallelForSimdStatement>(
        tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_TEAMS_DISTRIBUTE_SIMD:
    return buildConstruct<SgOmpTargetTeamsDistributeSimdStatement>(
        tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_TEAMS_LOOP:
    return buildConstruct<SgOmpTargetTeamsLoopStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TASK:
    return buildConstruct<SgOmpTaskStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TASKGRAPH:
    return buildConstruct<SgOmpTaskgraphStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TASKGROUP:
    return buildConstruct<SgOmpTaskgroupStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TASKLOOP:
    return buildConstruct<SgOmpTaskloopStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TASKLOOP_SIMD:
    return buildConstruct<SgOmpTaskloopSimdStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS:
    return buildConstruct<SgOmpTeamsStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS_DISTRIBUTE:
    return buildConstruct<SgOmpTeamsDistributeStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS_DISTRIBUTE_PARALLEL_FOR:
    return buildConstruct<SgOmpTeamsDistributeParallelForStatement>(
        tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS_DISTRIBUTE_PARALLEL_FOR_SIMD:
    return buildConstruct<SgOmpTeamsDistributeParallelForSimdStatement>(
        tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS_DISTRIBUTE_SIMD:
    return buildConstruct<SgOmpTeamsDistributeSimdStatement>(tree, clauses,
                                                             body);
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS_LOOP:
    return buildConstruct<SgOmpTeamsLoopStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_TILE:
    return buildConstruct<SgOmpTileStatement>(tree, clauses, body);
  case ROUP_OMP_DIRECTIVE_KIND_UNROLL:
    return buildConstruct<SgOmpUnrollStatement>(tree, clauses, body);
  default:
    unsupportedInOpenMP("'" + clauses.expressions().spelling(tree.span) + "'");
  }
}

SgStatement *takeBody(SgPragmaDeclaration *pragma) {
  SgStatement *body = SageInterface::getNextStatement(pragma);
  // A nothing directive is no statement that could be the body. It can also be
  // ahead of the construct, since it has no effect.
  while (isSgOmpNothingStatement(body) != nullptr) {
    SageInterface::detachUnchangedStatement(body);
    SageInterface::insertStatementBefore(pragma, body, false);
    body = SageInterface::getNextStatement(pragma);
  }
  // A pragma behind a directive that needs a statement was not converted.
  if (body == nullptr || isSgPragmaDeclaration(body) != nullptr)
    fail("directive-body", "no statement follows the directive");
  // The nodes of the construct would belong to different files.
  const Sg_File_Info *place = pragma->get_startOfConstruct();
  const Sg_File_Info *start = body->get_startOfConstruct();
  if (start->get_physical_file_id() >= 0 &&
      (start->get_physical_file_id() != place->get_physical_file_id() ||
       start->get_physical_file_occurrence_id() !=
           place->get_physical_file_occurrence_id()))
    refuse("directive-file",
           "the directive and its statement are in different files");
  SageInterface::detachUnchangedStatement(body);
  return body;
}

// A directive stands directly before the declaration of its function. Other
// directives can be between them.
SgFunctionSymbol *functionBehind(SgPragmaDeclaration *pragma) {
  SgScopeStatement *scope = pragma->get_scope();
  const std::vector<SgNode *> children =
      scope->get_traversalSuccessorContainer();
  const auto position = std::find(children.begin(), children.end(), pragma);
  const auto next =
      std::find_if(position, children.end(), [](const SgNode *child) {
        return isSgPragmaDeclaration(child) == nullptr;
      });
  auto *function =
      next != children.end() ? isSgFunctionDeclaration(*next) : nullptr;
  if (function == nullptr || function->get_scope() != scope)
    fail("function-directive",
         "next direct lexical declaration is not a function");
  SgSymbol *symbol = function->get_symbol_from_symbol_table();
  if (symbol == nullptr && function->get_firstNondefiningDeclaration())
    symbol = function->get_firstNondefiningDeclaration()
                 ->get_symbol_from_symbol_table();
  if (isSgFunctionSymbol(symbol) == nullptr)
    fail("function-directive", "the function has no symbol");
  return isSgFunctionSymbol(symbol);
}

} // namespace

OpenMPDirective::OpenMPDirective(SgPragmaDeclaration *pragma)
    : parsed_(pragma, ParsedDirective::Language::openmp) {}

SgFunctionSymbol *OpenMPDirective::findFunction() {
  if (kind() == ROUP_OMP_DIRECTIVE_KIND_DECLARE_SIMD ||
      kind() == ROUP_OMP_DIRECTIVE_KIND_DECLARE_VARIANT)
    function_ = functionBehind(pragma());
  return function_;
}

const RoupOmpDirective &OpenMPDirective::tree() const {
  return parsed_.result().openmp->directive;
}

// The parameters of the function are visible in the clauses.
OpenMPClauses OpenMPDirective::clauses() const {
  return OpenMPClauses(pragma(), parsed_.source(),
                       function_ != nullptr ? function_->get_declaration()
                                            : nullptr);
}

SgStatement *
OpenMPDirective::buildDeclareSimd(const OpenMPClauses &clauses) const {
  if (tree().parameter != nullptr)
    fail("declare-simd-target", "the function is named only in Fortran");
  SgExpression *function = buildFunctionReference(function_);
  auto *directive = new SgOmpDeclareSimdStatement(
      function, /*function_ref_is_explicit=*/false, ordinal_);
  function->set_parent(directive);
  return withClauses(directive, tree(), clauses);
}

SgStatement *
OpenMPDirective::buildDeclareVariant(const OpenMPClauses &clauses) const {
  const RoupOmpDeclareVariantTarget &names = tree().parameter->declare_variant;
  if (names.base != nullptr)
    fail("declare-variant-target",
         "the base function is named only in Fortran");
  SgExpression *variant = clauses.expressions().buildName(names.variant);
  SgExpression *base = buildFunctionReference(function_);
  auto *directive = new SgOmpDeclareVariantStatement(
      variant, base, /*base_function_ref_is_explicit=*/false, ordinal_);
  variant->set_parent(directive);
  base->set_parent(directive);
  return withClauses(directive, tree(), clauses);
}

// The statement behind the directive belongs to it only if a variant has a
// region:
//   #pragma omp metadirective when(user = {condition(n > 5)} : barrier)
SgStatement *
OpenMPDirective::buildMetadirective(const OpenMPClauses &clauses) const {
  auto *directive =
      isSgOmpMetadirectiveStatement(buildWithBody(tree(), clauses, nullptr));
  if (kind() == ROUP_OMP_DIRECTIVE_KIND_BEGIN_METADIRECTIVE ||
      OmpSupport::hasRegion(directive)) {
    SgStatement *body = takeBody(pragma());
    directive->set_body(body);
    body->set_parent(directive);
  }
  return directive;
}

SgStatement *OpenMPDirective::convert() const {
  const OpenMPClauses clauses = this->clauses();
  SgStatement *statement = nullptr;
  if (kind() == ROUP_OMP_DIRECTIVE_KIND_DECLARE_SIMD)
    statement = buildDeclareSimd(clauses);
  else if (kind() == ROUP_OMP_DIRECTIVE_KIND_DECLARE_VARIANT)
    statement = buildDeclareVariant(clauses);
  else if (kind() == ROUP_OMP_DIRECTIVE_KIND_METADIRECTIVE ||
           kind() == ROUP_OMP_DIRECTIVE_KIND_BEGIN_METADIRECTIVE)
    statement = buildMetadirective(clauses);
  else
    statement = buildWithoutBody(tree(), clauses);
  if (statement == nullptr)
    statement = buildWithBody(tree(), clauses, takeBody(pragma()));

  auto *declaration = isSgDeclarationStatement(statement);
  if (declaration != nullptr &&
      declaration->get_definingDeclaration() == nullptr)
    declaration->set_firstNondefiningDeclaration(declaration);
  if (declaration == nullptr && isSgGlobal(pragma()->get_scope()) != nullptr)
    fail("global-directive", "the directive needs a function around it");
  if (pragma()->get_cxx_pragma_payload_kind() ==
      SgPragmaDeclaration::e_cxx_pragma_source_attribute) {
    auto *with_body = isSgOmpClauseBodyStatement(statement);
    if (with_body == nullptr)
      unsupportedInOpenMP("an attribute with a directive without a statement");
    with_body->set_source_form_is_attribute(true);
  }
  requirePrivateItems(tree(), statement);
  placeAtPragma(pragma(), statement);
  replacePragma(pragma(), statement);
  return statement;
}

void OpenMPDirective::appendClausesTo(SgStatement *directive) const {
  clauses().append(directive, tree().clauses);
}

SgStatement *buildOpenMPVariant(const RoupOmpDirective &tree,
                                const OpenMPClauses &clauses) {
  SgStatement *statement = buildWithoutBody(tree, clauses);
  if (statement == nullptr)
    statement = buildWithBody(tree, clauses, nullptr);
  requirePrivateItems(tree, statement);
  placeAtPragma(clauses.pragma(), statement);
  return statement;
}
