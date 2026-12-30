#include "sage3basic.h"

#include "openmpClauses.h"
#include "parsedDirective.h"

#include "ompSupport.h"
#include "openmpDirectives.h"
#include "openmpSelectors.h"

#include "sageBuilder.h"

#include <cctype>
#include <iostream>
#include <string>

namespace {

template <typename Node> Node *positioned(Node *node) {
  SageInterface::setOneSourcePositionForTransformation(node);
  return node;
}

// Gives an expression, which can be null, to its clause.
void own(SgNode *owner, SgExpression *expression) {
  if (expression != nullptr)
    expression->set_parent(owner);
}

SgExprListExp *emptyList() { return SageBuilder::buildExprListExp(); }

// A clause whose first operand is an expression, which can be null, or a list
template <typename Clause, typename Operand, typename... Rest>
Clause *clauseOf(Operand *operand, Rest... rest) {
  auto *clause = new Clause(operand, rest...);
  own(clause, operand);
  return clause;
}

SgOmpClause::omp_directive_name_modifier_enum
nameModifier(RoupOmpDirectiveKind kind) {
  switch (kind) {
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL:
    return SgOmpClause::e_omp_directive_name_modifier_parallel;
  case ROUP_OMP_DIRECTIVE_KIND_FOR:
    return SgOmpClause::e_omp_directive_name_modifier_for;
  case ROUP_OMP_DIRECTIVE_KIND_DISTRIBUTE:
    return SgOmpClause::e_omp_directive_name_modifier_distribute;
  case ROUP_OMP_DIRECTIVE_KIND_SECTIONS:
    return SgOmpClause::e_omp_directive_name_modifier_sections;
  case ROUP_OMP_DIRECTIVE_KIND_SINGLE:
    return SgOmpClause::e_omp_directive_name_modifier_single;
  case ROUP_OMP_DIRECTIVE_KIND_SCOPE:
    return SgOmpClause::e_omp_directive_name_modifier_scope;
  case ROUP_OMP_DIRECTIVE_KIND_TARGET:
    return SgOmpClause::e_omp_directive_name_modifier_target;
  case ROUP_OMP_DIRECTIVE_KIND_TASK:
    return SgOmpClause::e_omp_directive_name_modifier_task;
  case ROUP_OMP_DIRECTIVE_KIND_TASKLOOP:
    return SgOmpClause::e_omp_directive_name_modifier_taskloop;
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS:
    return SgOmpClause::e_omp_directive_name_modifier_teams;
  default:
    unsupportedInOpenMP("this directive name as a modifier");
  }
}

SgOmpClause::omp_if_modifier_enum ifModifier(const RoupOmpDirectiveKind *kind) {
  if (kind == nullptr)
    return SgOmpClause::e_omp_if_modifier_unknown;
  switch (*kind) {
  case ROUP_OMP_DIRECTIVE_KIND_PARALLEL:
    return SgOmpClause::e_omp_if_parallel;
  case ROUP_OMP_DIRECTIVE_KIND_SIMD:
    return SgOmpClause::e_omp_if_simd;
  case ROUP_OMP_DIRECTIVE_KIND_TARGET:
    return SgOmpClause::e_omp_if_target;
  case ROUP_OMP_DIRECTIVE_KIND_CANCEL:
    return SgOmpClause::e_omp_if_cancel;
  case ROUP_OMP_DIRECTIVE_KIND_TASKLOOP:
    return SgOmpClause::e_omp_if_taskloop;
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_DATA:
    return SgOmpClause::e_omp_if_target_data;
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_ENTER_DATA:
    return SgOmpClause::e_omp_if_target_enter_data;
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_EXIT_DATA:
    return SgOmpClause::e_omp_if_target_exit_data;
  case ROUP_OMP_DIRECTIVE_KIND_TASK:
    return SgOmpClause::e_omp_if_task;
  case ROUP_OMP_DIRECTIVE_KIND_TARGET_UPDATE:
    return SgOmpClause::e_omp_if_target_update;
  case ROUP_OMP_DIRECTIVE_KIND_TEAMS:
    return SgOmpClause::e_omp_if_teams;
  default:
    unsupportedInOpenMP("this directive name in an if clause");
  }
}

SgOmpClause::omp_directive_kind_list
directiveKinds(const RoupOmpDirectiveKindList &trees) {
  const auto kindOf = [](RoupOmpDirectiveKind kind) {
    switch (kind) {
    case ROUP_OMP_DIRECTIVE_KIND_PARALLEL:
      return SgOmpClause::e_omp_directive_kind_parallel;
    case ROUP_OMP_DIRECTIVE_KIND_FOR:
      return SgOmpClause::e_omp_directive_kind_for;
    case ROUP_OMP_DIRECTIVE_KIND_DO:
      return SgOmpClause::e_omp_directive_kind_do;
    case ROUP_OMP_DIRECTIVE_KIND_SIMD:
      return SgOmpClause::e_omp_directive_kind_simd;
    case ROUP_OMP_DIRECTIVE_KIND_TARGET:
      return SgOmpClause::e_omp_directive_kind_target;
    case ROUP_OMP_DIRECTIVE_KIND_TEAMS:
      return SgOmpClause::e_omp_directive_kind_teams;
    case ROUP_OMP_DIRECTIVE_KIND_DISTRIBUTE:
      return SgOmpClause::e_omp_directive_kind_distribute;
    case ROUP_OMP_DIRECTIVE_KIND_TASK:
      return SgOmpClause::e_omp_directive_kind_task;
    case ROUP_OMP_DIRECTIVE_KIND_TASKLOOP:
      return SgOmpClause::e_omp_directive_kind_taskloop;
    case ROUP_OMP_DIRECTIVE_KIND_SECTIONS:
      return SgOmpClause::e_omp_directive_kind_sections;
    case ROUP_OMP_DIRECTIVE_KIND_SECTION:
      return SgOmpClause::e_omp_directive_kind_section;
    case ROUP_OMP_DIRECTIVE_KIND_SINGLE:
      return SgOmpClause::e_omp_directive_kind_single;
    case ROUP_OMP_DIRECTIVE_KIND_MASTER:
      return SgOmpClause::e_omp_directive_kind_master;
    case ROUP_OMP_DIRECTIVE_KIND_MASKED:
      return SgOmpClause::e_omp_directive_kind_masked;
    case ROUP_OMP_DIRECTIVE_KIND_CRITICAL:
      return SgOmpClause::e_omp_directive_kind_critical;
    case ROUP_OMP_DIRECTIVE_KIND_BARRIER:
      return SgOmpClause::e_omp_directive_kind_barrier;
    case ROUP_OMP_DIRECTIVE_KIND_TASKWAIT:
      return SgOmpClause::e_omp_directive_kind_taskwait;
    case ROUP_OMP_DIRECTIVE_KIND_TASKGROUP:
      return SgOmpClause::e_omp_directive_kind_taskgroup;
    case ROUP_OMP_DIRECTIVE_KIND_ATOMIC:
      return SgOmpClause::e_omp_directive_kind_atomic;
    case ROUP_OMP_DIRECTIVE_KIND_FLUSH:
      return SgOmpClause::e_omp_directive_kind_flush;
    case ROUP_OMP_DIRECTIVE_KIND_ORDERED:
      return SgOmpClause::e_omp_directive_kind_ordered;
    case ROUP_OMP_DIRECTIVE_KIND_SCAN:
      return SgOmpClause::e_omp_directive_kind_scan;
    case ROUP_OMP_DIRECTIVE_KIND_SCOPE:
      return SgOmpClause::e_omp_directive_kind_scope;
    case ROUP_OMP_DIRECTIVE_KIND_LOOP:
      return SgOmpClause::e_omp_directive_kind_loop;
    case ROUP_OMP_DIRECTIVE_KIND_WORKSHARE:
      return SgOmpClause::e_omp_directive_kind_workshare;
    case ROUP_OMP_DIRECTIVE_KIND_CANCEL:
      return SgOmpClause::e_omp_directive_kind_cancel;
    case ROUP_OMP_DIRECTIVE_KIND_METADIRECTIVE:
      return SgOmpClause::e_omp_directive_kind_metadirective;
    default:
      unsupportedInOpenMP("this directive name in absent or contains");
    }
  };
  SgOmpClause::omp_directive_kind_list result;
  for (size_t index = 0; index < trees.count; ++index)
    result.push_back(kindOf(trees.items[index]));
  return result;
}

// The three clauses have enumerations of their own for the same operators.
struct ReductionOperator {
  SgOmpClause::omp_reduction_identifier_enum reduction;
  SgOmpClause::omp_in_reduction_identifier_enum in_reduction;
  SgOmpClause::omp_task_reduction_identifier_enum task_reduction;
};

ReductionOperator reductionOperator(RoupOmpReductionIdentifierTag tag) {
#define SAGE_OPERATOR(name)                                                    \
  {                                                                            \
    SgOmpClause::e_omp_reduction_##name,                                       \
        SgOmpClause::e_omp_in_reduction_identifier_##name,                     \
        SgOmpClause::e_omp_task_reduction_identifier_##name                    \
  }
  switch (tag) {
  case ROUP_OMP_REDUCTION_IDENTIFIER_ADD:
    return SAGE_OPERATOR(plus);
  case ROUP_OMP_REDUCTION_IDENTIFIER_SUBTRACT:
    return SAGE_OPERATOR(minus);
  case ROUP_OMP_REDUCTION_IDENTIFIER_MULTIPLY:
    return SAGE_OPERATOR(mul);
  case ROUP_OMP_REDUCTION_IDENTIFIER_BITWISE_AND:
    return SAGE_OPERATOR(bitand);
  case ROUP_OMP_REDUCTION_IDENTIFIER_BITWISE_OR:
    return SAGE_OPERATOR(bitor);
  case ROUP_OMP_REDUCTION_IDENTIFIER_BITWISE_XOR:
    return SAGE_OPERATOR(bitxor);
  case ROUP_OMP_REDUCTION_IDENTIFIER_LOGICAL_AND:
    return SAGE_OPERATOR(logand);
  case ROUP_OMP_REDUCTION_IDENTIFIER_LOGICAL_OR:
    return SAGE_OPERATOR(logor);
  case ROUP_OMP_REDUCTION_IDENTIFIER_MAX:
    return SAGE_OPERATOR(max);
  case ROUP_OMP_REDUCTION_IDENTIFIER_MIN:
    return SAGE_OPERATOR(min);
  case ROUP_OMP_REDUCTION_IDENTIFIER_NAME:
    return {SgOmpClause::e_omp_reduction_user_defined_identifier,
            SgOmpClause::e_omp_in_reduction_user_defined_identifier,
            SgOmpClause::e_omp_task_reduction_user_defined_identifier};
  default:
    unsupportedInOpenMP("a reduction operator of Fortran");
  }
#undef SAGE_OPERATOR
}

SgOmpClause::omp_reduction_modifier_enum
reductionModifier(const RoupReductionModifierList &modifiers) {
  if (modifiers.count == 0)
    return SgOmpClause::e_omp_reduction_modifier_unknown;
  if (modifiers.count > 1)
    unsupportedInOpenMP("a reduction clause with several modifiers");
  const RoupReductionModifier &modifier = modifiers.items[0];
  switch (modifier.tag) {
  case ROUP_REDUCTION_MODIFIER_TASK:
    return SgOmpClause::e_omp_reduction_task;
  case ROUP_REDUCTION_MODIFIER_INSCAN:
    return SgOmpClause::e_omp_reduction_inscan;
  case ROUP_REDUCTION_MODIFIER_DEFAULT:
    return SgOmpClause::e_omp_reduction_default;
  case ROUP_REDUCTION_MODIFIER_ORIGINAL:
    if (modifier.original != ROUP_ORIGINAL_SHARING_PRIVATE)
      unsupportedInOpenMP("original(default) or original(shared)");
    return SgOmpClause::e_omp_reduction_original_private;
  }
  ROSE_ABORT();
}

// The name of a reduction that the program declares
std::string identifierOf(const RoupOmpIdExpression &tree) {
  if (tree.tag != ROUP_OMP_ID_EXPRESSION_NAME)
    unsupportedInOpenMP("an operator function as a reduction identifier");
  const RoupQualifiedName &name = tree.name;
  if (name.root.tag == ROUP_NAME_ROOT_DECLTYPE)
    unsupportedInOpenMP("decltype in a reduction identifier");
  std::string result = name.root.tag == ROUP_NAME_ROOT_GLOBAL ? "::" : "";
  for (size_t index = 0; index < name.segments.count; ++index) {
    const RoupNameSegment &segment = name.segments.items[index];
    if (segment.template_arguments != nullptr)
      unsupportedInOpenMP("template arguments in a reduction identifier");
    result += (index > 0 ? "::" : "") + stringOf(segment.identifier);
  }
  return result;
}

SgOmpClause::omp_schedule_kind_enum scheduleKind(RoupScheduleKind kind) {
  switch (kind) {
  case ROUP_SCHEDULE_KIND_STATIC:
    return SgOmpClause::e_omp_schedule_kind_static;
  case ROUP_SCHEDULE_KIND_DYNAMIC:
    return SgOmpClause::e_omp_schedule_kind_dynamic;
  case ROUP_SCHEDULE_KIND_GUIDED:
    return SgOmpClause::e_omp_schedule_kind_guided;
  case ROUP_SCHEDULE_KIND_AUTO:
    return SgOmpClause::e_omp_schedule_kind_auto;
  case ROUP_SCHEDULE_KIND_RUNTIME:
    return SgOmpClause::e_omp_schedule_kind_runtime;
  }
  ROSE_ABORT();
}

SgOmpClause::omp_schedule_modifier_enum
scheduleModifier(const RoupScheduleModifierList &modifiers, size_t index) {
  if (index >= modifiers.count)
    return SgOmpClause::e_omp_schedule_modifier_unspecified;
  switch (modifiers.items[index]) {
  case ROUP_SCHEDULE_MODIFIER_MONOTONIC:
    return SgOmpClause::e_omp_schedule_modifier_monotonic;
  case ROUP_SCHEDULE_MODIFIER_NONMONOTONIC:
    return SgOmpClause::e_omp_schedule_modifier_nonmonotonic;
  case ROUP_SCHEDULE_MODIFIER_SIMD:
    return SgOmpClause::e_omp_schedule_modifier_simd;
  }
  ROSE_ABORT();
}

SgOmpClause::omp_defaultmap_behavior_enum
defaultmapBehavior(RoupDefaultmapBehavior behavior) {
  switch (behavior) {
  case ROUP_DEFAULTMAP_BEHAVIOR_ALLOC:
    return SgOmpClause::e_omp_defaultmap_behavior_alloc;
  case ROUP_DEFAULTMAP_BEHAVIOR_TO:
    return SgOmpClause::e_omp_defaultmap_behavior_to;
  case ROUP_DEFAULTMAP_BEHAVIOR_FROM:
    return SgOmpClause::e_omp_defaultmap_behavior_from;
  case ROUP_DEFAULTMAP_BEHAVIOR_TOFROM:
    return SgOmpClause::e_omp_defaultmap_behavior_tofrom;
  case ROUP_DEFAULTMAP_BEHAVIOR_FIRSTPRIVATE:
    return SgOmpClause::e_omp_defaultmap_behavior_firstprivate;
  case ROUP_DEFAULTMAP_BEHAVIOR_NONE:
    return SgOmpClause::e_omp_defaultmap_behavior_none;
  case ROUP_DEFAULTMAP_BEHAVIOR_DEFAULT:
    return SgOmpClause::e_omp_defaultmap_behavior_default;
  case ROUP_DEFAULTMAP_BEHAVIOR_PRESENT:
    return SgOmpClause::e_omp_defaultmap_behavior_present;
  case ROUP_DEFAULTMAP_BEHAVIOR_PRIVATE:
  case ROUP_DEFAULTMAP_BEHAVIOR_SELF_MAP:
  case ROUP_DEFAULTMAP_BEHAVIOR_STORAGE:
    unsupportedInOpenMP("defaultmap(private), (self) or (storage)");
  }
  ROSE_ABORT();
}

SgOmpClause::omp_defaultmap_category_enum
defaultmapCategory(const RoupDefaultmapCategory *category) {
  if (category == nullptr)
    return SgOmpClause::e_omp_defaultmap_category_unspecified;
  switch (*category) {
  case ROUP_DEFAULTMAP_CATEGORY_SCALAR:
    return SgOmpClause::e_omp_defaultmap_category_scalar;
  case ROUP_DEFAULTMAP_CATEGORY_AGGREGATE:
    return SgOmpClause::e_omp_defaultmap_category_aggregate;
  case ROUP_DEFAULTMAP_CATEGORY_POINTER:
    return SgOmpClause::e_omp_defaultmap_category_pointer;
  case ROUP_DEFAULTMAP_CATEGORY_ALL:
  case ROUP_DEFAULTMAP_CATEGORY_ALLOCATABLE:
    unsupportedInOpenMP("the variable category all or allocatable");
  }
  ROSE_ABORT();
}

SgOmpClause::omp_default_option_enum defaultOption(RoupDefaultKind kind) {
  switch (kind) {
  case ROUP_DEFAULT_KIND_SHARED:
    return SgOmpClause::e_omp_default_shared;
  case ROUP_DEFAULT_KIND_NONE:
    return SgOmpClause::e_omp_default_none;
  case ROUP_DEFAULT_KIND_PRIVATE:
    return SgOmpClause::e_omp_default_private;
  case ROUP_DEFAULT_KIND_FIRSTPRIVATE:
    return SgOmpClause::e_omp_default_firstprivate;
  }
  ROSE_ABORT();
}

SgOmpClause::omp_map_operator_enum
mapOperator(const RoupOmpClausePayloadMap &map) {
  switch (map.map_type_spelling) {
  case ROUP_MAP_TYPE_SPELLING_ALLOC:
    return SgOmpClause::e_omp_map_alloc;
  case ROUP_MAP_TYPE_SPELLING_RELEASE:
    return SgOmpClause::e_omp_map_release;
  case ROUP_MAP_TYPE_SPELLING_DELETE:
    return SgOmpClause::e_omp_map_delete;
  case ROUP_MAP_TYPE_SPELLING_CANONICAL:
    break;
  }
  if (map.map_type == nullptr)
    return SgOmpClause::e_omp_map_unknown;
  switch (*map.map_type) {
  case ROUP_MAP_TYPE_TO:
    return SgOmpClause::e_omp_map_to;
  case ROUP_MAP_TYPE_FROM:
    return SgOmpClause::e_omp_map_from;
  case ROUP_MAP_TYPE_TO_FROM:
    return SgOmpClause::e_omp_map_tofrom;
  case ROUP_MAP_TYPE_STORAGE:
    return SgOmpClause::e_omp_map_storage;
  }
  ROSE_ABORT();
}

std::vector<SgOmpClause::omp_map_modifier_enum>
mapModifiers(const RoupOmpClausePayloadMap &map) {
  std::vector<SgOmpClause::omp_map_modifier_enum> result;
  for (size_t index = 0; index < map.modifiers.count; ++index)
    switch (map.modifiers.items[index].tag) {
    case ROUP_MAP_MODIFIER_ALWAYS:
      result.push_back(SgOmpClause::e_omp_map_modifier_always);
      break;
    case ROUP_MAP_MODIFIER_CLOSE:
      result.push_back(SgOmpClause::e_omp_map_modifier_close);
      break;
    case ROUP_MAP_MODIFIER_PRESENT:
      result.push_back(SgOmpClause::e_omp_map_modifier_present);
      break;
    case ROUP_MAP_MODIFIER_SELF_MAP:
      result.push_back(SgOmpClause::e_omp_map_modifier_self);
      break;
    case ROUP_MAP_MODIFIER_ITERATOR:
      result.push_back(SgOmpClause::e_omp_map_modifier_iterator);
      break;
    case ROUP_MAP_MODIFIER_REF:
      unsupportedInOpenMP("ref_ptee, ref_ptr or ref_ptr_ptee in a map clause");
    case ROUP_MAP_MODIFIER_DELETE:
      // Sage has this as a map type. See mapOperator.
      if (map.map_type_spelling != ROUP_MAP_TYPE_SPELLING_DELETE)
        unsupportedInOpenMP("delete together with a map type");
      break;
    }
  if (map.mapper != nullptr)
    result.push_back(SgOmpClause::e_omp_map_modifier_mapper);
  if (result.size() > 3)
    unsupportedInOpenMP("a map clause with more than three modifiers");
  result.resize(3, SgOmpClause::e_omp_map_modifier_unspecified);
  return result;
}

SgOmpNameExpression *mapperName(const RoupOmpMapperId *mapper) {
  if (mapper == nullptr)
    return nullptr;
  return buildOpenMPName(mapper->tag == ROUP_OMP_MAPPER_ID_DEFAULT
                             ? "default"
                             : stringOf(mapper->user));
}

SgOmpClause::omp_map_dist_data_enum
distributionPolicy(RoupOmpDistDataPolicyKind kind) {
  switch (kind) {
  case ROUP_OMP_DIST_DATA_POLICY_KIND_DUPLICATE:
    return SgOmpClause::e_omp_map_dist_data_duplicate;
  case ROUP_OMP_DIST_DATA_POLICY_KIND_BLOCK:
    return SgOmpClause::e_omp_map_dist_data_block;
  case ROUP_OMP_DIST_DATA_POLICY_KIND_CYCLIC:
    return SgOmpClause::e_omp_map_dist_data_cyclic;
  }
  ROSE_ABORT();
}

SgOmpClause::omp_dependence_type_enum dependenceType(RoupDependType type) {
  switch (type) {
  case ROUP_DEPEND_TYPE_IN:
    return SgOmpClause::e_omp_depend_in;
  case ROUP_DEPEND_TYPE_OUT:
    return SgOmpClause::e_omp_depend_out;
  case ROUP_DEPEND_TYPE_INOUT:
    return SgOmpClause::e_omp_depend_inout;
  case ROUP_DEPEND_TYPE_INOUTSET:
    return SgOmpClause::e_omp_depend_inoutset;
  case ROUP_DEPEND_TYPE_MUTEXINOUTSET:
    return SgOmpClause::e_omp_depend_mutexinoutset;
  }
  ROSE_ABORT();
}

SgOmpClause::omp_depobj_modifier_enum
depobjModifier(RoupDepobjUpdateDependence dependence) {
  switch (dependence) {
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_IN:
    return SgOmpClause::e_omp_depobj_modifier_in;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_OUT:
    return SgOmpClause::e_omp_depobj_modifier_out;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_INOUT:
    return SgOmpClause::e_omp_depobj_modifier_inout;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_MUTEXINOUTSET:
    return SgOmpClause::e_omp_depobj_modifier_mutexinoutset;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_INOUTSET:
    unsupportedInOpenMP("update(inoutset)");
  }
  ROSE_ABORT();
}

SgOmpClause::omp_init_modifier_kind_enum
depinfoModifier(RoupDepobjUpdateDependence dependence) {
  switch (dependence) {
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_IN:
    return SgOmpClause::e_omp_init_modifier_depinfo_in;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_OUT:
    return SgOmpClause::e_omp_init_modifier_depinfo_out;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_INOUT:
    return SgOmpClause::e_omp_init_modifier_depinfo_inout;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_INOUTSET:
    return SgOmpClause::e_omp_init_modifier_depinfo_inoutset;
  case ROUP_DEPOBJ_UPDATE_DEPENDENCE_MUTEXINOUTSET:
    return SgOmpClause::e_omp_init_modifier_depinfo_mutexinoutset;
  }
  ROSE_ABORT();
}

// The three nodes with an allocator have enumerations of their own, too.
struct SageAllocator {
  SgOmpClause::omp_allocate_modifier_enum allocate;
  SgOmpClause::omp_allocator_modifier_enum allocator;
  SgOmpClause::omp_uses_allocators_allocator_enum uses_allocators;
};

SageAllocator predefinedAllocator(RoupPredefinedAllocator allocator) {
#define SAGE_ALLOCATOR(name)                                                   \
  {                                                                            \
    SgOmpClause::e_omp_allocate_##name##_mem_alloc,                            \
        SgOmpClause::e_omp_allocator_##name##_mem_alloc,                       \
        SgOmpClause::e_omp_uses_allocators_allocator_##name##_mem_alloc        \
  }
  switch (allocator) {
  case ROUP_PREDEFINED_ALLOCATOR_NULL:
    unsupportedInOpenMP("omp_null_allocator");
  case ROUP_PREDEFINED_ALLOCATOR_DEFAULT:
    return SAGE_ALLOCATOR(default);
  case ROUP_PREDEFINED_ALLOCATOR_LARGE_CAP:
    return SAGE_ALLOCATOR(large_cap);
  case ROUP_PREDEFINED_ALLOCATOR_CONST:
    return SAGE_ALLOCATOR(const);
  case ROUP_PREDEFINED_ALLOCATOR_HIGH_BW:
    return SAGE_ALLOCATOR(high_bw);
  case ROUP_PREDEFINED_ALLOCATOR_LOW_LAT:
    return SAGE_ALLOCATOR(low_lat);
  case ROUP_PREDEFINED_ALLOCATOR_CGROUP:
    return SAGE_ALLOCATOR(cgroup);
  case ROUP_PREDEFINED_ALLOCATOR_PTEAM:
    return SAGE_ALLOCATOR(pteam);
  case ROUP_PREDEFINED_ALLOCATOR_THREAD:
    return SAGE_ALLOCATOR(thread);
  }
#undef SAGE_ALLOCATOR
  ROSE_ABORT();
}

SgOmpInitModifierList *buildModifierList() {
  return positioned(new SgOmpInitModifierList());
}

void addModifier(SgOmpInitModifierList *list,
                 SgOmpClause::omp_init_modifier_kind_enum kind,
                 SgExpression *expression = nullptr) {
  auto *modifier = positioned(new SgOmpInitModifier(kind, expression));
  own(modifier, expression);
  list->get_modifiers().push_back(modifier);
  modifier->set_parent(list);
}

// Gives the iterators to the clause.
template <typename Clause>
Clause *withIterators(Clause *clause,
                      const SgOmpIteratorDefinitionPtrList &definitions) {
  clause->get_iterator_definitions() = definitions;
  for (SgOmpIteratorDefinition *definition : definitions)
    definition->set_parent(clause);
  return clause;
}

// The directives for global variables have it as a member.
void setDeviceType(SgStatement *directive, RoupDeviceType type) {
  auto kind = SgOmpClause::e_omp_when_context_kind_unknown;
  switch (type) {
  case ROUP_DEVICE_TYPE_HOST:
    kind = SgOmpClause::e_omp_when_context_kind_host;
    break;
  case ROUP_DEVICE_TYPE_NOHOST:
    kind = SgOmpClause::e_omp_when_context_kind_nohost;
    break;
  case ROUP_DEVICE_TYPE_ANY:
    kind = SgOmpClause::e_omp_when_context_kind_any;
    break;
  }
  if (auto *target = isSgOmpDeclareTargetStatement(directive))
    target->set_device_type_kind(kind);
  else if (auto *groupprivate = isSgOmpGroupprivateStatement(directive))
    groupprivate->set_device_type_kind(kind);
  else
    unsupportedInOpenMP("device_type on this directive");
}

// The label of an apply clause
std::string spellingOfLoops(const RoupOmpApplyLoopModifier &modifier) {
  if (modifier.indices.count > 0)
    unsupportedInOpenMP("indices in an apply clause");
  switch (modifier.kind) {
  case ROUP_OMP_APPLY_LOOP_KIND_FUSED:
    return "fused";
  case ROUP_OMP_APPLY_LOOP_KIND_GRID:
    return "grid";
  case ROUP_OMP_APPLY_LOOP_KIND_IDENTITY:
    return "identity";
  case ROUP_OMP_APPLY_LOOP_KIND_INTERCHANGED:
    return "interchanged";
  case ROUP_OMP_APPLY_LOOP_KIND_INTRATILE:
    return "intratile";
  case ROUP_OMP_APPLY_LOOP_KIND_OFFSETS:
    return "offsets";
  case ROUP_OMP_APPLY_LOOP_KIND_REVERSED:
    return "reversed";
  case ROUP_OMP_APPLY_LOOP_KIND_SPLIT:
    return "split";
  case ROUP_OMP_APPLY_LOOP_KIND_UNROLLED:
    return "unrolled";
  }
  ROSE_ABORT();
}

SgOmpClause::omp_fail_memory_order_kind_enum failOrder(RoupMemoryOrder order) {
  switch (order) {
  case ROUP_MEMORY_ORDER_SEQ_CST:
    return SgOmpClause::e_omp_fail_memory_order_kind_seq_cst;
  case ROUP_MEMORY_ORDER_ACQUIRE:
    return SgOmpClause::e_omp_fail_memory_order_kind_acquire;
  case ROUP_MEMORY_ORDER_RELAXED:
    return SgOmpClause::e_omp_fail_memory_order_kind_relaxed;
  case ROUP_MEMORY_ORDER_ACQ_REL:
  case ROUP_MEMORY_ORDER_RELEASE:
    unsupportedInOpenMP("fail(acq_rel) or fail(release)");
  }
  ROSE_ABORT();
}

// Clauses that Sage has only without an argument
template <typename Clause>
SgOmpClause *withoutArgument(const RoupExpr *argument, const char *clause) {
  if (argument != nullptr)
    unsupportedInOpenMP(std::string(clause) + " with an argument");
  return new Clause();
}

SgOmpClause *
buildCancelledConstruct(const RoupOmpClausePayloadCancelledConstruct &clause) {
  switch (clause.kind) {
  case ROUP_OMP_CLAUSE_KIND_FOR:
    return withoutArgument<SgOmpForClause>(clause.applies, "for");
  case ROUP_OMP_CLAUSE_KIND_PARALLEL:
    return withoutArgument<SgOmpParallelClause>(clause.applies, "parallel");
  case ROUP_OMP_CLAUSE_KIND_SECTIONS:
    return withoutArgument<SgOmpSectionsClause>(clause.applies, "sections");
  case ROUP_OMP_CLAUSE_KIND_TASKGROUP:
    return withoutArgument<SgOmpTaskgroupClause>(clause.applies, "taskgroup");
  default:
    unsupportedInOpenMP("this construct in a cancel directive");
  }
}

// Lets the expression have the text that the program has in its place if there
// are macros in it.
void keepMacros(SgExpression *expression, const SgPragmaDeclaration *pragma,
                const RoupSpan &span) {
  const std::vector<std::string> spellings = macroSpellings(pragma, {span});
  // Other expressions have no member for the text.
  if (spellings.empty() ||
      (isSgValueExp(expression) == nullptr &&
       isSgBinaryOp(expression) == nullptr &&
       isSgVarRefExp(expression) == nullptr &&
       isSgCastExp(expression) == nullptr &&
       isSgFunctionRefExp(expression) == nullptr))
    return;
  SgOmpSourceExpression *source = buildOpenMPSource(spellings.front());
  expression->set_originalExpressionTree(source);
  source->set_parent(expression);
}

// A macro can stand for several variables. So the list has the texts.
void keepMacros(SgOmpVariablesClause *clause,
                const SgPragmaDeclaration *pragma,
                const std::vector<RoupSpan> &items) {
  const std::vector<std::string> spellings = macroSpellings(pragma, items);
  if (spellings.empty())
    return;
  SgExprListExp *list = emptyList();
  for (const std::string &spelling : spellings)
    list->append_expression(buildOpenMPSource(spelling));
  clause->set_source_variables(list);
  clause->set_has_source_variables_override(true);
  list->set_parent(clause);
}

std::vector<RoupSpan> spansOf(const RoupClauseItemList &items) {
  std::vector<RoupSpan> spans;
  for (size_t index = 0; index < items.count; ++index)
    if (items.items[index].tag == ROUP_CLAUSE_ITEM_VARIABLE)
      spans.push_back(items.items[index].variable.span);
  return spans;
}

std::vector<RoupSpan> spansOf(const RoupExprList &expressions) {
  std::vector<RoupSpan> spans;
  for (size_t index = 0; index < expressions.count; ++index)
    spans.push_back(expressions.items[index].span);
  return spans;
}

// Only what is nothing but an expression can come from a macro.
std::vector<RoupSpan> spansOf(const RoupOmpLocatorList &locators) {
  std::vector<RoupSpan> spans;
  for (size_t index = 0; index < locators.count; ++index) {
    const RoupOmpLocator &locator = locators.items[index];
    if (locator.tag == ROUP_OMP_LOCATOR_L_VALUE)
      spans.push_back(locator.l_value.span);
    else if (locator.tag == ROUP_OMP_LOCATOR_POTENTIAL_L_VALUE)
      spans.push_back(locator.potential_l_value.span);
    else
      return {};
  }
  return spans;
}

} // namespace

void unsupportedInOpenMP(const std::string &what) {
  std::cerr << "REX_OMP_AST_INVARIANT[unsupported]: Sage has no node for "
            << what << '\n';
  ROSE_ABORT();
}

SgOmpNameExpression *buildOpenMPName(const std::string &name) {
  return positioned(new SgOmpNameExpression(name));
}

SgOmpSourceExpression *buildOpenMPSource(const std::string &text) {
  return positioned(new SgOmpSourceExpression(text));
}

std::string spellingOf(const RoupStringLiteral &literal) {
  const std::string value = stringOf(literal.value);
  for (const char character : value)
    if (character == '"' || character == '\\' ||
        std::iscntrl(static_cast<unsigned char>(character)) != 0)
      unsupportedInOpenMP("this string literal in a directive");
  if (literal.encoding != ROUP_CHARACTER_ENCODING_ORDINARY)
    unsupportedInOpenMP("a string literal with a prefix in a directive");
  return '"' + value + '"';
}

SgOmpClause::omp_atomic_default_mem_order_kind_enum
defaultMemoryOrder(RoupMemoryOrder order) {
  switch (order) {
  case ROUP_MEMORY_ORDER_SEQ_CST:
    return SgOmpClause::e_omp_atomic_default_mem_order_kind_seq_cst;
  case ROUP_MEMORY_ORDER_ACQ_REL:
    return SgOmpClause::e_omp_atomic_default_mem_order_kind_acq_rel;
  case ROUP_MEMORY_ORDER_RELEASE:
    return SgOmpClause::e_omp_atomic_default_mem_order_kind_release;
  case ROUP_MEMORY_ORDER_ACQUIRE:
    return SgOmpClause::e_omp_atomic_default_mem_order_kind_acquire;
  case ROUP_MEMORY_ORDER_RELAXED:
    return SgOmpClause::e_omp_atomic_default_mem_order_kind_relaxed;
  }
  ROSE_ABORT();
}

void OpenMPClauses::append(SgStatement *directive,
                           const RoupOmpClauseList &trees) const {
  for (size_t index = 0; index < trees.count; ++index) {
    const RoupOmpClausePayload &payload = trees.items[index].payload;
    if (payload.tag == ROUP_OMP_CLAUSE_PAYLOAD_DEVICE_TYPE)
      setDeviceType(directive, payload.device_type);
    else
      OmpSupport::addOmpClause(directive, build(trees.items[index]));
  }
}

SgOmpClause *OpenMPClauses::build(const RoupOmpClause &tree) const {
  SgOmpClause *clause = positioned(buildPayload(tree));
  if (tree.directive_name_modifier == nullptr ||
      isSgOmpIfClause(clause) != nullptr ||
      isSgOmpInitClause(clause) != nullptr)
    return clause;
  auto *variables = isSgOmpVariablesClause(clause);
  if (variables == nullptr)
    unsupportedInOpenMP("a directive name as a modifier of this clause");
  variables->set_directive_name_modifier(
      nameModifier(*tree.directive_name_modifier));
  return clause;
}

SgExpression *
OpenMPClauses::buildImpexType(const RoupOmpImpexType &tree) const {
  if (tree.tag == ROUP_OMP_IMPEX_TYPE_EXPRESSION)
    return buildExpression(tree.expression);
  switch (tree.constant) {
  case ROUP_OMP_IMPEX_CONSTANT_NOT_IMPEX:
    return buildOpenMPName("omp_not_impex");
  case ROUP_OMP_IMPEX_CONSTANT_IMPORT:
    return buildOpenMPName("omp_import");
  case ROUP_OMP_IMPEX_CONSTANT_EXPORT:
    return buildOpenMPName("omp_export");
  case ROUP_OMP_IMPEX_CONSTANT_IMPEX:
    return buildOpenMPName("omp_impex");
  }
  ROSE_ABORT();
}

SgExpression *OpenMPClauses::buildExpression(const RoupExpr &tree) const {
  SgExpression *expression = expressions_.build(tree);
  keepMacros(expression, pragma_, tree.span);
  return expression;
}

SgExprListExp *
OpenMPClauses::buildExpressions(const RoupExprList &trees) const {
  SgExprListExp *list = emptyList();
  for (size_t index = 0; index < trees.count; ++index)
    list->append_expression(buildExpression(trees.items[index]));
  return list;
}

template <typename Clause, typename... Rest>
SgOmpClause *OpenMPClauses::withExpression(const RoupExpr *tree,
                                           Rest... rest) const {
  return clauseOf<Clause>(tree != nullptr ? buildExpression(*tree) : nullptr,
                          rest...);
}

template <typename Clause, typename... Rest>
SgOmpClause *OpenMPClauses::withVariables(const RoupClauseItemList &items,
                                          Rest... rest) const {
  auto *clause = clauseOf<Clause>(expressions_.buildList(items), rest...);
  keepMacros(clause, pragma_, spansOf(items));
  return clause;
}

SgOmpClause *OpenMPClauses::buildPayload(const RoupOmpClause &tree) const {
  const RoupOmpClausePayload &payload = tree.payload;
  switch (payload.tag) {
  case ROUP_OMP_CLAUSE_PAYLOAD_NOWAIT:
    return withExpression<SgOmpNowaitClause>(payload.nowait);
  case ROUP_OMP_CLAUSE_PAYLOAD_NOGROUP:
    return withoutArgument<SgOmpNogroupClause>(payload.nogroup, "nogroup");
  case ROUP_OMP_CLAUSE_PAYLOAD_ITEM_LIST:
    return buildItems(payload.item_list);
  case ROUP_OMP_CLAUSE_PAYLOAD_SIZES:
    return clauseOf<SgOmpSizesClause>(buildExpressions(payload.sizes));
  case ROUP_OMP_CLAUSE_PAYLOAD_PERMUTATION:
    unsupportedInOpenMP("the permutation clause");
  case ROUP_OMP_CLAUSE_PAYLOAD_COUNTS:
    unsupportedInOpenMP("the counts clause");
  case ROUP_OMP_CLAUSE_PAYLOAD_ALIGN:
    return withExpression<SgOmpAlignClause>(&payload.align);
  case ROUP_OMP_CLAUSE_PAYLOAD_DESTROY:
    return withExpression<SgOmpDestroyClause>(payload.destroy);
  case ROUP_OMP_CLAUSE_PAYLOAD_FINAL:
    return withExpression<SgOmpFinalClause>(&payload.final);
  case ROUP_OMP_CLAUSE_PAYLOAD_GRAPH_ID:
    return withExpression<SgOmpGraphIdClause>(&payload.graph_id);
  case ROUP_OMP_CLAUSE_PAYLOAD_HINT:
    return withExpression<SgOmpHintClause>(&payload.hint);
  case ROUP_OMP_CLAUSE_PAYLOAD_HOLDS:
    return withExpression<SgOmpHoldsClause>(&payload.holds);
  case ROUP_OMP_CLAUSE_PAYLOAD_MESSAGE:
    return withExpression<SgOmpMessageClause>(&payload.message);
  case ROUP_OMP_CLAUSE_PAYLOAD_NOCONTEXT:
    return withExpression<SgOmpNocontextClause>(&payload.nocontext);
  case ROUP_OMP_CLAUSE_PAYLOAD_NOVARIANTS:
    return withExpression<SgOmpNovariantsClause>(&payload.novariants);
  case ROUP_OMP_CLAUSE_PAYLOAD_UNIFORM:
    return withVariables<SgOmpUniformClause>(payload.uniform);
  case ROUP_OMP_CLAUSE_PAYLOAD_USE:
    return withExpression<SgOmpUseClause>(&payload.use);
  case ROUP_OMP_CLAUSE_PAYLOAD_ENTER:
    if (payload.enter.automap)
      unsupportedInOpenMP("the automap modifier");
    if (tree.syntax.source_alias != nullptr)
      return withVariables<SgOmpToClause>(payload.enter.items,
                                          SgOmpClause::e_omp_to_kind_unknown);
    return withVariables<SgOmpEnterClause>(payload.enter.items);
  case ROUP_OMP_CLAUSE_PAYLOAD_TO:
    return buildMotion<SgOmpToClause>(
        payload.to.present, payload.to.mapper, payload.to.iterators,
        payload.to.locators, SgOmpClause::e_omp_to_kind_unknown,
        SgOmpClause::e_omp_to_kind_present, SgOmpClause::e_omp_to_kind_mapper,
        SgOmpClause::e_omp_to_kind_iterator);
  case ROUP_OMP_CLAUSE_PAYLOAD_FROM:
    return buildMotion<SgOmpFromClause>(
        payload.from.present, payload.from.mapper, payload.from.iterators,
        payload.from.locators, SgOmpClause::e_omp_from_kind_unknown,
        SgOmpClause::e_omp_from_kind_present,
        SgOmpClause::e_omp_from_kind_mapper,
        SgOmpClause::e_omp_from_kind_iterator);
  case ROUP_OMP_CLAUSE_PAYLOAD_SCAN:
    if (payload.scan.mode == ROUP_SCAN_CLAUSE_MODE_INCLUSIVE)
      return withVariables<SgOmpInclusiveClause>(payload.scan.items);
    return withVariables<SgOmpExclusiveClause>(payload.scan.items);
  case ROUP_OMP_CLAUSE_PAYLOAD_INIT_COMPLETE:
    unsupportedInOpenMP("the init_complete clause");
  case ROUP_OMP_CLAUSE_PAYLOAD_BRANCH:
    if (payload.branch.kind == ROUP_OMP_CLAUSE_KIND_INBRANCH)
      return withoutArgument<SgOmpInbranchClause>(payload.branch.condition,
                                                  "inbranch");
    return withoutArgument<SgOmpNotinbranchClause>(payload.branch.condition,
                                                   "notinbranch");
  case ROUP_OMP_CLAUSE_PAYLOAD_CANCELLED_CONSTRUCT:
    return buildCancelledConstruct(payload.cancelled_construct);
  case ROUP_OMP_CLAUSE_PAYLOAD_FULL:
    return withoutArgument<SgOmpFullClause>(payload.full, "full");
  case ROUP_OMP_CLAUSE_PAYLOAD_PARTIAL:
    return withExpression<SgOmpPartialClause>(payload.partial);
  case ROUP_OMP_CLAUSE_PAYLOAD_MERGEABLE:
    return withoutArgument<SgOmpMergeableClause>(payload.mergeable,
                                                 "mergeable");
  case ROUP_OMP_CLAUSE_PAYLOAD_UNTIED:
    return withoutArgument<SgOmpUntiedClause>(payload.untied, "untied");
  case ROUP_OMP_CLAUSE_PAYLOAD_SIMD:
    return withoutArgument<SgOmpSimdClause>(payload.simd, "simd");
  case ROUP_OMP_CLAUSE_PAYLOAD_THREADS:
    return withoutArgument<SgOmpThreadsClause>(payload.threads, "threads");
  case ROUP_OMP_CLAUSE_PAYLOAD_ASSUMPTION:
    return buildAssumption(payload.assumption);
  case ROUP_OMP_CLAUSE_PAYLOAD_INDIRECT:
    return withoutArgument<SgOmpIndirectClause>(payload.indirect, "indirect");
  case ROUP_OMP_CLAUSE_PAYLOAD_REPLAYABLE:
    unsupportedInOpenMP("the replayable clause");
  case ROUP_OMP_CLAUSE_PAYLOAD_SAFESYNC:
    return withExpression<SgOmpSafesyncClause>(payload.safesync);
  case ROUP_OMP_CLAUSE_PAYLOAD_TRANSPARENT:
    return clauseOf<SgOmpTransparentClause>(
        payload.transparent != nullptr ? buildImpexType(*payload.transparent)
                                       : nullptr);
  case ROUP_OMP_CLAUSE_PAYLOAD_ABSENT:
    return new SgOmpAbsentClause(directiveKinds(payload.absent));
  case ROUP_OMP_CLAUSE_PAYLOAD_CONTAINS:
    return new SgOmpContainsClause(directiveKinds(payload.contains));
  case ROUP_OMP_CLAUSE_PAYLOAD_ADJUST_ARGS:
    return buildAdjustArgs(payload.adjust_args);
  case ROUP_OMP_CLAUSE_PAYLOAD_APPEND_ARGS:
    return buildAppendArgs(payload.append_args);
  case ROUP_OMP_CLAUSE_PAYLOAD_COLLECTOR:
    unsupportedInOpenMP("the collector clause");
  case ROUP_OMP_CLAUSE_PAYLOAD_INDUCTOR:
    unsupportedInOpenMP("the inductor clause");
  case ROUP_OMP_CLAUSE_PAYLOAD_APPLY:
    return buildApply(payload.apply);
  case ROUP_OMP_CLAUSE_PAYLOAD_INDUCTION:
    return buildInduction(payload.induction);
  case ROUP_OMP_CLAUSE_PAYLOAD_PRIVATE:
    return withVariables<SgOmpPrivateClause>(payload.private_);
  case ROUP_OMP_CLAUSE_PAYLOAD_FIRSTPRIVATE: {
    SgOmpClause *clause =
        withVariables<SgOmpFirstprivateClause>(payload.firstprivate.items);
    isSgOmpFirstprivateClause(clause)->set_saved(
        payload.firstprivate.modifier != nullptr);
    return clause;
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_LASTPRIVATE:
    return withVariables<SgOmpLastprivateClause>(
        payload.lastprivate.items,
        payload.lastprivate.modifier != nullptr
            ? SgOmpClause::e_omp_lastprivate_conditional
            : SgOmpClause::e_omp_lastprivate_modifier_unspecified);
  case ROUP_OMP_CLAUSE_PAYLOAD_SHARED:
    return withVariables<SgOmpSharedClause>(payload.shared);
  case ROUP_OMP_CLAUSE_PAYLOAD_DEFAULT:
    if (payload.default_.category != nullptr)
      unsupportedInOpenMP("a variable category in a default clause");
    return new SgOmpDefaultClause(defaultOption(payload.default_.kind),
                                  nullptr);
  case ROUP_OMP_CLAUSE_PAYLOAD_DEFAULTMAP:
    return new SgOmpDefaultmapClause(
        defaultmapBehavior(payload.defaultmap.behavior),
        defaultmapCategory(payload.defaultmap.category));
  case ROUP_OMP_CLAUSE_PAYLOAD_REDUCTION:
    return buildReduction(payload.reduction);
  case ROUP_OMP_CLAUSE_PAYLOAD_MAP:
    return buildMap(payload.map);
  case ROUP_OMP_CLAUSE_PAYLOAD_USE_DEVICE_PTR:
    return withVariables<SgOmpUseDevicePtrClause>(payload.use_device_ptr);
  case ROUP_OMP_CLAUSE_PAYLOAD_USE_DEVICE_ADDR:
    return withVariables<SgOmpUseDeviceAddrClause>(payload.use_device_addr);
  case ROUP_OMP_CLAUSE_PAYLOAD_IS_DEVICE_PTR:
    return withVariables<SgOmpIsDevicePtrClause>(payload.is_device_ptr);
  case ROUP_OMP_CLAUSE_PAYLOAD_HAS_DEVICE_ADDR:
    return withVariables<SgOmpHasDeviceAddrClause>(payload.has_device_addr);
  case ROUP_OMP_CLAUSE_PAYLOAD_DEPEND:
    return buildDepend(payload.depend);
  case ROUP_OMP_CLAUSE_PAYLOAD_DOACROSS:
    return buildDoacross(tree);
  case ROUP_OMP_CLAUSE_PAYLOAD_PRIORITY:
    return withExpression<SgOmpPriorityClause>(&payload.priority);
  case ROUP_OMP_CLAUSE_PAYLOAD_DETACH:
    return withExpression<SgOmpDetachClause>(&payload.detach);
  case ROUP_OMP_CLAUSE_PAYLOAD_AFFINITY:
    return buildAffinity(payload.affinity);
  case ROUP_OMP_CLAUSE_PAYLOAD_SCHEDULE: {
    const RoupOmpClausePayloadSchedule &schedule = payload.schedule;
    SgExpression *chunk_size = schedule.chunk_size != nullptr
                                   ? buildExpression(*schedule.chunk_size)
                                   : nullptr;
    auto *clause =
        new SgOmpScheduleClause(scheduleModifier(schedule.modifiers, 0),
                                scheduleModifier(schedule.modifiers, 1),
                                scheduleKind(schedule.kind), chunk_size);
    own(clause, chunk_size);
    return clause;
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_COLLAPSE:
    return withExpression<SgOmpCollapseClause>(&payload.collapse);
  case ROUP_OMP_CLAUSE_PAYLOAD_ORDERED:
    return withExpression<SgOmpOrderedClause>(payload.ordered);
  case ROUP_OMP_CLAUSE_PAYLOAD_LINEAR:
    return buildLinear(payload.linear);
  case ROUP_OMP_CLAUSE_PAYLOAD_ALIGNED: {
    SgExpression *alignment =
        payload.aligned.alignment != nullptr
            ? buildExpression(*payload.aligned.alignment)
            : nullptr;
    SgOmpClause *clause =
        withVariables<SgOmpAlignedClause>(payload.aligned.items, alignment);
    own(clause, alignment);
    return clause;
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_SAFELEN:
    return withExpression<SgOmpSafelenClause>(&payload.safelen);
  case ROUP_OMP_CLAUSE_PAYLOAD_SIMDLEN:
    return withExpression<SgOmpSimdlenClause>(&payload.simdlen);
  case ROUP_OMP_CLAUSE_PAYLOAD_IF:
    return withExpression<SgOmpIfClause>(
        &payload.if_, ifModifier(tree.directive_name_modifier));
  case ROUP_OMP_CLAUSE_PAYLOAD_THREADSET:
    return clauseOf<SgOmpThreadsetClause>(buildOpenMPName(
        payload.threadset == ROUP_THREADSET_KIND_OMP_POOL ? "omp_pool"
                                                          : "omp_team"));
  case ROUP_OMP_CLAUSE_PAYLOAD_MEMSCOPE:
    unsupportedInOpenMP("the memscope clause");
  case ROUP_OMP_CLAUSE_PAYLOAD_LOOPRANGE: {
    SgExprListExp *range = emptyList();
    range->append_expression(buildExpression(payload.looprange.first));
    range->append_expression(buildExpression(payload.looprange.count));
    return clauseOf<SgOmpLooprangeClause>(range);
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_GRAPH_RESET:
    return withExpression<SgOmpGraphResetClause>(payload.graph_reset);
  case ROUP_OMP_CLAUSE_PAYLOAD_PROC_BIND:
    switch (payload.proc_bind) {
    case ROUP_PROC_BIND_CLOSE:
      return new SgOmpProcBindClause(SgOmpClause::e_omp_proc_bind_policy_close);
    case ROUP_PROC_BIND_SPREAD:
      return new SgOmpProcBindClause(
          SgOmpClause::e_omp_proc_bind_policy_spread);
    case ROUP_PROC_BIND_PRIMARY:
      if (tree.syntax.source_alias == nullptr)
        unsupportedInOpenMP("proc_bind(primary)");
      return new SgOmpProcBindClause(
          SgOmpClause::e_omp_proc_bind_policy_master);
    }
    break;
  case ROUP_OMP_CLAUSE_PAYLOAD_BIND:
    switch (payload.bind) {
    case ROUP_BIND_MODIFIER_TEAMS:
      return new SgOmpBindClause(SgOmpClause::e_omp_bind_binding_teams);
    case ROUP_BIND_MODIFIER_PARALLEL:
      return new SgOmpBindClause(SgOmpClause::e_omp_bind_binding_parallel);
    case ROUP_BIND_MODIFIER_THREAD:
      return new SgOmpBindClause(SgOmpClause::e_omp_bind_binding_thread);
    }
    break;
  case ROUP_OMP_CLAUSE_PAYLOAD_NUM_THREADS:
    if (payload.num_threads.strict)
      unsupportedInOpenMP("the strict modifier of num_threads");
    if (payload.num_threads.nthreads.count != 1)
      unsupportedInOpenMP("num_threads with several numbers");
    return withExpression<SgOmpNumThreadsClause>(
        payload.num_threads.nthreads.items);
  case ROUP_OMP_CLAUSE_PAYLOAD_DEVICE: {
    auto modifier = SgOmpClause::e_omp_device_modifier_unspecified;
    if (payload.device.modifier != nullptr)
      modifier = *payload.device.modifier == ROUP_DEVICE_MODIFIER_ANCESTOR
                     ? SgOmpClause::e_omp_device_modifier_ancestor
                     : SgOmpClause::e_omp_device_modifier_device_num;
    return withExpression<SgOmpDeviceClause>(&payload.device.device_num,
                                             modifier);
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_ALL_DEVICES:
    return clauseOf<SgOmpDeviceClause>(
        buildOpenMPSource("*"), SgOmpClause::e_omp_device_modifier_unspecified);
  case ROUP_OMP_CLAUSE_PAYLOAD_DEVICE_TYPE:
    // A member of its directive
    break;
  case ROUP_OMP_CLAUSE_PAYLOAD_AT:
    return new SgOmpAtClause(payload.at == ROUP_AT_KIND_COMPILATION
                                 ? SgOmpClause::e_omp_at_compilation
                                 : SgOmpClause::e_omp_at_execution);
  case ROUP_OMP_CLAUSE_PAYLOAD_SEVERITY:
    return new SgOmpSeverityClause(payload.severity == ROUP_SEVERITY_KIND_FATAL
                                       ? SgOmpClause::e_omp_severity_fatal
                                       : SgOmpClause::e_omp_severity_warning);
  case ROUP_OMP_CLAUSE_PAYLOAD_INIT_INTEROP:
    return buildInterop(tree);
  case ROUP_OMP_CLAUSE_PAYLOAD_INIT_DEPOBJ:
    return buildDepobj(tree);
  case ROUP_OMP_CLAUSE_PAYLOAD_FAIL:
    return new SgOmpFailClause(failOrder(payload.fail));
  case ROUP_OMP_CLAUSE_PAYLOAD_MEMORY_ORDER:
    return buildMemoryOrder(payload.memory_order);
  case ROUP_OMP_CLAUSE_PAYLOAD_ATOMIC_OPERATION: {
    const RoupExpr *argument = payload.atomic_operation.use_semantics;
    switch (payload.atomic_operation.op) {
    case ROUP_ATOMIC_OP_READ:
      return withoutArgument<SgOmpReadClause>(argument, "read");
    case ROUP_ATOMIC_OP_WRITE:
      return withoutArgument<SgOmpWriteClause>(argument, "write");
    case ROUP_ATOMIC_OP_UPDATE:
      return withoutArgument<SgOmpUpdateClause>(argument, "update");
    }
    break;
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_EXTENDED_ATOMIC: {
    const RoupExpr *argument = payload.extended_atomic.use_semantics;
    switch (payload.extended_atomic.kind) {
    case ROUP_EXTENDED_ATOMIC_KIND_CAPTURE:
      return withoutArgument<SgOmpCaptureClause>(argument, "capture");
    case ROUP_EXTENDED_ATOMIC_KIND_COMPARE:
      return withoutArgument<SgOmpCompareClause>(argument, "compare");
    case ROUP_EXTENDED_ATOMIC_KIND_WEAK:
      return withoutArgument<SgOmpWeakClause>(argument, "weak");
    }
    break;
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_ORDER: {
    auto modifier = SgOmpClause::e_omp_order_modifier_unspecified;
    if (payload.order.modifier != nullptr)
      modifier = *payload.order.modifier == ROUP_ORDER_MODIFIER_REPRODUCIBLE
                     ? SgOmpClause::e_omp_order_modifier_reproducible
                     : SgOmpClause::e_omp_order_modifier_unconstrained;
    return new SgOmpOrderClause(SgOmpClause::e_omp_order_kind_concurrent,
                                modifier);
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_NUM_TEAMS:
    if (payload.num_teams.lower_bound != nullptr)
      unsupportedInOpenMP("a lower bound in num_teams");
    return withExpression<SgOmpNumTeamsClause>(&payload.num_teams.upper_bound);
  case ROUP_OMP_CLAUSE_PAYLOAD_THREAD_LIMIT:
    return withExpression<SgOmpThreadLimitClause>(&payload.thread_limit);
  case ROUP_OMP_CLAUSE_PAYLOAD_ALLOCATE:
    return buildAllocate(payload.allocate);
  case ROUP_OMP_CLAUSE_PAYLOAD_ALLOCATOR:
    return buildAllocator(payload.allocator);
  case ROUP_OMP_CLAUSE_PAYLOAD_COPYIN:
    return withVariables<SgOmpCopyinClause>(payload.copyin);
  case ROUP_OMP_CLAUSE_PAYLOAD_COPYPRIVATE:
    return withVariables<SgOmpCopyprivateClause>(payload.copyprivate);
  case ROUP_OMP_CLAUSE_PAYLOAD_DIST_SCHEDULE: {
    if (payload.dist_schedule.kind != ROUP_SCHEDULE_KIND_STATIC)
      unsupportedInOpenMP("this kind of dist_schedule");
    SgExpression *chunk_size =
        payload.dist_schedule.chunk_size != nullptr
            ? buildExpression(*payload.dist_schedule.chunk_size)
            : nullptr;
    auto *clause = new SgOmpDistScheduleClause(
        SgOmpClause::e_omp_dist_schedule_kind_static, chunk_size);
    own(clause, chunk_size);
    return clause;
  }
  case ROUP_OMP_CLAUSE_PAYLOAD_GRAINSIZE:
    return withExpression<SgOmpGrainsizeClause>(
        &payload.grainsize.grain,
        payload.grainsize.modifier != nullptr
            ? SgOmpClause::e_omp_grainsize_modifier_strict
            : SgOmpClause::e_omp_grainsize_modifier_unspecified);
  case ROUP_OMP_CLAUSE_PAYLOAD_NUM_TASKS:
    return withExpression<SgOmpNumTasksClause>(
        &payload.num_tasks.num,
        payload.num_tasks.modifier != nullptr
            ? SgOmpClause::e_omp_num_tasks_modifier_strict
            : SgOmpClause::e_omp_num_tasks_modifier_unspecified);
  case ROUP_OMP_CLAUSE_PAYLOAD_FILTER:
    return withExpression<SgOmpFilterClause>(&payload.filter);
  case ROUP_OMP_CLAUSE_PAYLOAD_USES_ALLOCATORS:
    return buildUsesAllocators(payload.uses_allocators);
  case ROUP_OMP_CLAUSE_PAYLOAD_REQUIREMENT:
    return buildRequirement(payload.requirement);
  case ROUP_OMP_CLAUSE_PAYLOAD_DEPOBJ_UPDATE:
    if (payload.depobj_update.variable != nullptr)
      unsupportedInOpenMP("a variable in an update clause");
    return new SgOmpDepobjUpdateClause(
        depobjModifier(payload.depobj_update.dependence));
  case ROUP_OMP_CLAUSE_PAYLOAD_METADIRECTIVE_SELECTOR:
    return buildVariants(tree);
  }
  ROSE_ABORT();
}

SgOmpClause *
OpenMPClauses::buildItems(const RoupOmpClausePayloadItemList &list) const {
  switch (list.kind) {
  case ROUP_OMP_CLAUSE_KIND_LINK:
    return withVariables<SgOmpLinkClause>(list.items);
  case ROUP_OMP_CLAUSE_KIND_LOCAL:
    return withVariables<SgOmpLocalClause>(list.items);
  case ROUP_OMP_CLAUSE_KIND_NONTEMPORAL:
    return withVariables<SgOmpNontemporalClause>(list.items);
  default:
    unsupportedInOpenMP("this list of variables");
  }
}

SgOmpClause *OpenMPClauses::buildAssumption(
    const RoupOmpClausePayloadAssumption &tree) const {
  switch (tree.kind) {
  case ROUP_OMP_CLAUSE_KIND_NO_OPENMP:
    return withoutArgument<SgOmpNoOpenmpClause>(tree.can_assume, "no_openmp");
  case ROUP_OMP_CLAUSE_KIND_NO_OPENMP_ROUTINES:
    return withoutArgument<SgOmpNoOpenmpRoutinesClause>(tree.can_assume,
                                                        "no_openmp_routines");
  case ROUP_OMP_CLAUSE_KIND_NO_PARALLELISM:
    return withoutArgument<SgOmpNoParallelismClause>(tree.can_assume,
                                                     "no_parallelism");
  case ROUP_OMP_CLAUSE_KIND_NO_OPENMP_CONSTRUCTS:
    return withExpression<SgOmpNoOpenmpConstructsClause>(tree.can_assume);
  default:
    unsupportedInOpenMP("this assumption");
  }
}

SgOmpClause *OpenMPClauses::buildMemoryOrder(
    const RoupOmpClausePayloadMemoryOrder &tree) const {
  switch (tree.order) {
  case ROUP_MEMORY_ORDER_SEQ_CST:
    return withoutArgument<SgOmpSeqCstClause>(tree.use_semantics, "seq_cst");
  case ROUP_MEMORY_ORDER_ACQ_REL:
    return withoutArgument<SgOmpAcqRelClause>(tree.use_semantics, "acq_rel");
  case ROUP_MEMORY_ORDER_RELEASE:
    return withoutArgument<SgOmpReleaseClause>(tree.use_semantics, "release");
  case ROUP_MEMORY_ORDER_ACQUIRE:
    return withoutArgument<SgOmpAcquireClause>(tree.use_semantics, "acquire");
  case ROUP_MEMORY_ORDER_RELAXED:
    return withoutArgument<SgOmpRelaxedClause>(tree.use_semantics, "relaxed");
  }
  ROSE_ABORT();
}

SgOmpClause *
OpenMPClauses::buildReduction(const RoupOmpClausePayloadReduction &tree) const {
  const ReductionOperator operation = reductionOperator(tree.operator_.tag);
  SgOmpNameExpression *name =
      tree.operator_.tag == ROUP_OMP_REDUCTION_IDENTIFIER_NAME
          ? buildOpenMPName(identifierOf(tree.operator_.name))
          : nullptr;
  SgOmpClause *clause = nullptr;
  if (tree.kind == ROUP_OMP_CLAUSE_KIND_REDUCTION) {
    clause = withVariables<SgOmpReductionClause>(
        tree.items, reductionModifier(tree.modifiers), operation.reduction,
        name);
  } else {
    if (tree.modifiers.count > 0)
      unsupportedInOpenMP("a modifier in this kind of reduction");
    clause = tree.kind == ROUP_OMP_CLAUSE_KIND_IN_REDUCTION
                 ? withVariables<SgOmpInReductionClause>(
                       tree.items, operation.in_reduction, name)
                 : withVariables<SgOmpTaskReductionClause>(
                       tree.items, operation.task_reduction, name);
  }
  own(clause, name);
  return clause;
}

SgOmpClause *
OpenMPClauses::buildLinear(const RoupOmpClausePayloadLinear &tree) const {
  auto modifier = SgOmpClause::e_omp_linear_modifier_unspecified;
  if (tree.modifier != nullptr)
    switch (*tree.modifier) {
    case ROUP_LINEAR_MODIFIER_VAL:
      modifier = SgOmpClause::e_omp_linear_modifier_val;
      break;
    case ROUP_LINEAR_MODIFIER_REF:
      modifier = SgOmpClause::e_omp_linear_modifier_ref;
      break;
    case ROUP_LINEAR_MODIFIER_UVAL:
      modifier = SgOmpClause::e_omp_linear_modifier_uval;
      break;
    }
  SgExpression *step =
      tree.step != nullptr ? buildExpression(*tree.step) : nullptr;
  SgOmpClause *clause =
      withVariables<SgOmpLinearClause>(tree.items, step, modifier);
  own(clause, step);
  return clause;
}

SgDeclarationScope *OpenMPClauses::buildIterators(
    const RoupDependIteratorList &trees,
    SgOmpIteratorDefinitionPtrList &definitions) const {
  if (trees.count == 0)
    return nullptr;
  SgDeclarationScope *scope = SageBuilder::buildDeclarationScope();
  SageBuilder::attachSemanticDeclarationScope(pragma_->get_scope(), scope);
  // The ranges can't refer to the iterators.
  for (size_t index = 0; index < trees.count; ++index) {
    const RoupDependIterator &tree = trees.items[index];
    SgTypeExpression *type = tree.type_name != nullptr
                                 ? SageBuilder::buildTypeExpression(
                                       expressions_.buildType(*tree.type_name))
                                 : nullptr;
    SgExpression *step =
        tree.step != nullptr ? buildExpression(*tree.step) : nullptr;
    auto *definition = positioned(new SgOmpIteratorDefinition(
        type, buildOpenMPName(stringOf(tree.name)),
        buildExpression(tree.start), buildExpression(tree.end), step));
    own(definition, type);
    own(definition, definition->get_iterator_name());
    own(definition, definition->get_begin());
    own(definition, definition->get_end());
    own(definition, step);
    definitions.push_back(definition);
  }
  for (SgOmpIteratorDefinition *definition : definitions) {
    SgTypeExpression *type = definition->get_iterator_type();
    SageBuilder::buildSemanticAuxiliaryVariableDeclaration(
        definition->get_iterator_name()->get_spelling(),
        type != nullptr ? type->get_represented_type()
                        : SageBuilder::buildIntType(),
        nullptr, scope);
  }
  return scope;
}

SgExpression *OpenMPClauses::buildLocator(const RoupOmpLocator &tree) const {
  switch (tree.tag) {
  case ROUP_OMP_LOCATOR_ALL_MEMORY:
    return buildOpenMPName("omp_all_memory");
  case ROUP_OMP_LOCATOR_L_VALUE:
    return expressions_.build(tree.l_value);
  case ROUP_OMP_LOCATOR_POTENTIAL_L_VALUE:
    return expressions_.build(tree.potential_l_value);
  case ROUP_OMP_LOCATOR_DISTRIBUTED:
    unsupportedInOpenMP("dist_data in this clause");
  case ROUP_OMP_LOCATOR_ARRAY_SHAPING:
    unsupportedInOpenMP("an array with a new shape");
  case ROUP_OMP_LOCATOR_FORTRAN_COMMON_BLOCK:
    unsupportedInOpenMP("a common block of Fortran");
  }
  ROSE_ABORT();
}

SgExprListExp *
OpenMPClauses::buildLocators(const RoupOmpLocatorList &trees) const {
  SgExprListExp *list = emptyList();
  for (size_t index = 0; index < trees.count; ++index)
    list->append_expression(buildLocator(trees.items[index]));
  return list;
}

template <typename Clause, typename Kind>
SgOmpClause *
OpenMPClauses::buildMotion(bool is_present, const RoupOmpMapperId *mapper,
                           const RoupDependIteratorList &iterators,
                           const RoupOmpLocatorList &locators, Kind no_modifier,
                           Kind with_present, Kind with_mapper,
                           Kind with_iterator) const {
  if (is_present + (mapper != nullptr) + (iterators.count > 0) > 1)
    unsupportedInOpenMP("a to or from clause with several modifiers");
  const Kind kind = is_present            ? with_present
                    : mapper != nullptr   ? with_mapper
                    : iterators.count > 0 ? with_iterator
                                          : no_modifier;
  SgOmpIteratorDefinitionPtrList definitions;
  SgDeclarationScope *scope = buildIterators(iterators, definitions);
  auto *clause = clauseOf<Clause>(within(scope).buildLocators(locators), kind);
  keepMacros(clause, pragma_, spansOf(locators));
  if (SgOmpNameExpression *name = mapperName(mapper)) {
    clause->set_mapper_identifier(name);
    own(clause, name);
  }
  return withIterators(clause, definitions);
}

SgOmpClause *
OpenMPClauses::buildAffinity(const RoupOmpClausePayloadAffinity &tree) const {
  SgOmpIteratorDefinitionPtrList definitions;
  SgDeclarationScope *scope = buildIterators(tree.iterators, definitions);
  auto *clause = clauseOf<SgOmpAffinityClause>(
      within(scope).buildLocators(tree.locators),
      definitions.empty() ? SgOmpClause::e_omp_affinity_modifier_unspecified
                          : SgOmpClause::e_omp_affinity_modifier_iterator);
  keepMacros(clause, pragma_, spansOf(tree.locators));
  return withIterators(clause, definitions);
}

SgOmpClause *
OpenMPClauses::buildDepend(const RoupOmpClausePayloadDepend &tree) const {
  SgOmpIteratorDefinitionPtrList definitions;
  const OpenMPClauses inner =
      within(buildIterators(tree.iterators, definitions));
  const auto modifier = definitions.empty()
                            ? SgOmpClause::e_omp_depend_modifier_unspecified
                            : SgOmpClause::e_omp_depend_modifier_iterator;
  const RoupOmpDependence &dependence = tree.dependence;
  const bool has_objects = dependence.tag == ROUP_OMP_DEPENDENCE_DEPOBJS;
  auto *clause = clauseOf<SgOmpDependClause>(
      has_objects ? inner.expressions_.buildList(dependence.depobjs)
                  : inner.buildLocators(dependence.locators.locators),
      modifier,
      has_objects ? SgOmpClause::e_omp_depend_depobj
                  : dependenceType(dependence.locators.kind));
  keepMacros(clause, pragma_,
             has_objects ? spansOf(dependence.depobjs)
                         : spansOf(dependence.locators.locators));
  return withIterators(clause, definitions);
}

SgExprListExp *
OpenMPClauses::buildVector(const RoupOmpDoacrossVectorItemList &trees) const {
  SgExprListExp *list = emptyList();
  for (size_t index = 0; index < trees.count; ++index)
    list->append_expression(expressions_.build(trees.items[index]));
  return list;
}

// Before OpenMP 5.2 this was "depend(source)" and "depend(sink: ...)".
SgOmpClause *OpenMPClauses::buildDoacross(const RoupOmpClause &tree) const {
  const RoupOmpClausePayloadDoacross &doacross = tree.payload.doacross;
  const RoupOmpDoacrossIteration &iteration = doacross.iteration;
  const bool is_source = doacross.kind == ROUP_DOACROSS_TYPE_SOURCE;
  const RoupOmpClauseSourceAlias *alias = tree.syntax.source_alias;
  SgExprListExp *vector = iteration.tag == ROUP_OMP_DOACROSS_ITERATION_VECTOR
                              ? buildVector(iteration.vector)
                              : emptyList();
  if (iteration.tag == ROUP_OMP_DOACROSS_ITERATION_PREVIOUS_CURRENT)
    vector->append_expression(buildOpenMPName("omp_cur_iteration - 1"));

  if (alias != nullptr &&
      *alias != ROUP_OMP_CLAUSE_SOURCE_ALIAS_DOACROSS_SOURCE_EMPTY) {
    if (*alias == ROUP_OMP_CLAUSE_SOURCE_ALIAS_DEPEND_SOURCE_CURRENT)
      unsupportedInOpenMP("depend(source: omp_cur_iteration)");
    auto *clause = clauseOf<SgOmpDependClause>(
        emptyList(), SgOmpClause::e_omp_depend_modifier_unspecified,
        is_source ? SgOmpClause::e_omp_depend_source
                  : SgOmpClause::e_omp_depend_sink);
    if (!is_source) {
      clause->set_sink_vectors(vector);
      own(clause, vector);
    }
    return clause;
  }

  if (is_source && alias == nullptr)
    vector->append_expression(buildOpenMPName("omp_cur_iteration"));
  auto *clause =
      new SgOmpDoacrossClause(is_source ? SgOmpClause::e_omp_doacross_source
                                        : SgOmpClause::e_omp_doacross_sink,
                              vector);
  own(clause, vector);
  return clause;
}

SgOmpClause *
OpenMPClauses::buildMap(const RoupOmpClausePayloadMap &tree) const {
  SgOmpIteratorDefinitionPtrList definitions;
  const OpenMPClauses inner =
      within(buildIterators(tree.iterators, definitions));
  SgExprListExp *items = emptyList();
  for (size_t index = 0; index < tree.locators.count; ++index) {
    const RoupOmpLocator &locator = tree.locators.items[index];
    const bool is_distributed = locator.tag == ROUP_OMP_LOCATOR_DISTRIBUTED;
    SgExpression *expression =
        is_distributed ? inner.expressions_.build(locator.distributed.base)
                       : inner.buildLocator(locator);
    auto *item = positioned(new SgOmpMapItem(expression));
    own(item, expression);
    if (is_distributed) {
      const RoupOmpDistDataPolicyList &policies = locator.distributed.policies;
      for (size_t policy = 0; policy < policies.count; ++policy) {
        const RoupExpr *size = policies.items[policy].size;
        SgExpression *argument =
            size != nullptr ? inner.buildExpression(*size) : nullptr;
        auto *node = positioned(new SgOmpMapDistDataPolicy(
            distributionPolicy(policies.items[policy].kind), argument));
        own(node, argument);
        item->get_policies().push_back(node);
        node->set_parent(item);
      }
    }
    items->append_expression(item);
  }
  auto *clause = clauseOf<SgOmpMapClause>(items, mapOperator(tree));
  keepMacros(clause, pragma_, spansOf(tree.locators));
  const std::vector<SgOmpClause::omp_map_modifier_enum> modifiers =
      mapModifiers(tree);
  clause->set_modifier1(modifiers[0]);
  clause->set_modifier2(modifiers[1]);
  clause->set_modifier3(modifiers[2]);
  if (SgOmpNameExpression *name = mapperName(tree.mapper)) {
    clause->set_mapper_identifier(name);
    own(clause, name);
  }
  return withIterators(clause, definitions);
}

SgOmpClause *
OpenMPClauses::buildAllocate(const RoupOmpClausePayloadAllocate &tree) const {
  auto kind = SgOmpClause::e_omp_allocate_modifier_unknown;
  SgExpression *allocator = nullptr;
  if (tree.allocator != nullptr) {
    if (tree.allocator->tag == ROUP_OMP_ALLOCATOR_PREDEFINED) {
      kind = predefinedAllocator(tree.allocator->predefined).allocate;
    } else {
      kind = SgOmpClause::e_omp_allocate_user_defined_modifier;
      allocator = buildExpression(tree.allocator->expression);
    }
  }
  auto *clause = clauseOf<SgOmpAllocateClause>(
      expressions_.buildList(tree.items), kind, allocator);
  keepMacros(clause, pragma_, spansOf(tree.items));
  own(clause, allocator);
  clause->set_uses_allocator_modifier_syntax(
      tree.allocator != nullptr &&
      tree.source_syntax == ROUP_ALLOCATE_SOURCE_SYNTAX_MODIFIERS);
  if (tree.alignment != nullptr) {
    clause->set_alignment(buildExpression(*tree.alignment));
    own(clause, clause->get_alignment());
  }
  return clause;
}

SgOmpClause *OpenMPClauses::buildAllocator(const RoupOmpAllocator &tree) const {
  if (tree.tag == ROUP_OMP_ALLOCATOR_PREDEFINED)
    return new SgOmpAllocatorClause(
        predefinedAllocator(tree.predefined).allocator, nullptr);
  SgExpression *allocator = buildExpression(tree.expression);
  auto *clause = new SgOmpAllocatorClause(
      SgOmpClause::e_omp_allocator_user_defined_modifier, allocator);
  own(clause, allocator);
  return clause;
}

SgOmpClause *OpenMPClauses::buildUsesAllocators(
    const RoupUsesAllocatorSpecList &trees) const {
  auto *clause = new SgOmpUsesAllocatorsClause();
  for (size_t index = 0; index < trees.count; ++index) {
    const RoupUsesAllocatorSpec &tree = trees.items[index];
    if (tree.memspace != nullptr)
      unsupportedInOpenMP("a memory space in uses_allocators");
    auto *definition = positioned(new SgOmpUsesAllocatorsDefination());
    if (tree.allocator.tag == ROUP_USES_ALLOCATOR_KIND_PREDEFINED) {
      definition->set_allocator(
          predefinedAllocator(tree.allocator.predefined).uses_allocators);
    } else {
      definition->set_allocator(
          // "traits(t): a" of OpenMP 5.2
          tree.traits != nullptr &&
                  tree.source_syntax ==
                      ROUP_USES_ALLOCATOR_SOURCE_SYNTAX_MODIFIER
              ? SgOmpClause::e_omp_uses_allocators_allocator_traits
              : SgOmpClause::e_omp_uses_allocators_allocator_user_defined);
      definition->set_user_defined_allocator(
          expressions_.buildName(tree.allocator.custom));
      own(definition, definition->get_user_defined_allocator());
    }
    if (tree.traits != nullptr) {
      definition->set_allocator_traits_array(buildExpression(*tree.traits));
      own(definition, definition->get_allocator_traits_array());
    }
    clause->get_uses_allocators_defination().push_back(definition);
    definition->set_parent(clause);
  }
  return clause;
}

SgOmpClause *OpenMPClauses::buildRequirement(
    const RoupOmpClausePayloadRequirement &tree) const {
  switch (tree.requirement.tag) {
  case ROUP_REQUIRE_MODIFIER_REVERSE_OFFLOAD:
    return withoutArgument<SgOmpReverseOffloadClause>(tree.required,
                                                      "reverse_offload");
  case ROUP_REQUIRE_MODIFIER_UNIFIED_ADDRESS:
    return withoutArgument<SgOmpUnifiedAddressClause>(tree.required,
                                                      "unified_address");
  case ROUP_REQUIRE_MODIFIER_UNIFIED_SHARED_MEMORY:
    return withoutArgument<SgOmpUnifiedSharedMemoryClause>(
        tree.required, "unified_shared_memory");
  case ROUP_REQUIRE_MODIFIER_DYNAMIC_ALLOCATORS:
    return withoutArgument<SgOmpDynamicAllocatorsClause>(tree.required,
                                                         "dynamic_allocators");
  case ROUP_REQUIRE_MODIFIER_SELF_MAPS:
    return withoutArgument<SgOmpSelfMapsClause>(tree.required, "self_maps");
  case ROUP_REQUIRE_MODIFIER_DEVICE_SAFESYNC:
    unsupportedInOpenMP("the device_safesync clause");
  case ROUP_REQUIRE_MODIFIER_ATOMIC_DEFAULT_MEM_ORDER:
    return new SgOmpAtomicDefaultMemOrderClause(
        defaultMemoryOrder(tree.requirement.atomic_default_mem_order));
  case ROUP_REQUIRE_MODIFIER_IMPLEMENTATION_DEFINED:
    return clauseOf<SgOmpExtImplementationDefinedRequirementClause>(
        buildOpenMPName(stringOf(tree.requirement.implementation_defined)));
  }
  ROSE_ABORT();
}

SgOmpClause *OpenMPClauses::buildAdjustArgs(
    const RoupOmpClausePayloadAdjustArgs &tree) const {
  auto operation = SgOmpClause::e_omp_adjust_args_modifier_unknown;
  switch (tree.operation) {
  case ROUP_ADJUST_ARGS_MODIFIER_NOTHING:
    operation = SgOmpClause::e_omp_adjust_args_modifier_nothing;
    break;
  case ROUP_ADJUST_ARGS_MODIFIER_NEED_DEVICE_PTR:
    operation = SgOmpClause::e_omp_adjust_args_modifier_need_device_ptr;
    break;
  case ROUP_ADJUST_ARGS_MODIFIER_NEED_DEVICE_ADDR:
    operation = SgOmpClause::e_omp_adjust_args_modifier_need_device_addr;
    break;
  }
  SgExprListExp *parameters = emptyList();
  for (size_t index = 0; index < tree.parameters.count; ++index) {
    const RoupOmpParameterListItem &item = tree.parameters.items[index];
    switch (item.tag) {
    case ROUP_OMP_PARAMETER_LIST_ITEM_NAMED:
      parameters->append_expression(expressions_.buildName(item.named));
      break;
    case ROUP_OMP_PARAMETER_LIST_ITEM_POSITION:
      parameters->append_expression(
          SageBuilder::buildIntVal(static_cast<int>(item.position)));
      break;
    case ROUP_OMP_PARAMETER_LIST_ITEM_RANGE:
      unsupportedInOpenMP("a range of parameters in adjust_args");
    }
  }
  return clauseOf<SgOmpAdjustArgsClause>(parameters, operation);
}

std::string
OpenMPClauses::spellingOf(const RoupOmpForeignRuntimeIdentifier &tree) const {
  if (tree.tag == ROUP_OMP_FOREIGN_RUNTIME_IDENTIFIER_STRING_LITERAL)
    return ::spellingOf(tree.string_literal);
  return expressions_.spelling(tree.constant_expression.span);
}

std::string
OpenMPClauses::spellingOf(const RoupOmpPreferenceSpecification &tree) const {
  if (tree.tag == ROUP_OMP_PREFERENCE_SPECIFICATION_FOREIGN_RUNTIME)
    return spellingOf(tree.foreign_runtime);
  std::string result = "{";
  for (size_t index = 0; index < tree.selectors.count; ++index) {
    const RoupOmpPreferenceSelector &selector = tree.selectors.items[index];
    result += index > 0 ? ", " : "";
    if (selector.tag == ROUP_OMP_PREFERENCE_SELECTOR_FOREIGN_RUNTIME) {
      result += "fr(" + spellingOf(selector.foreign_runtime) + ")";
      continue;
    }
    result += "attr(";
    for (size_t attribute = 0; attribute < selector.attributes.count;
         ++attribute)
      result += (attribute > 0 ? ", " : "") +
                ::spellingOf(selector.attributes.items[attribute]);
    result += ")";
  }
  return result + "}";
}

void OpenMPClauses::addInteropModifiers(
    SgOmpInitModifierList *list, const RoupOmpInteropTypeList &types,
    const RoupOmpPreferenceSpecificationList &preferences) const {
  if (preferences.count > 0) {
    std::string text;
    for (size_t index = 0; index < preferences.count; ++index)
      text += (index > 0 ? ", " : "") + spellingOf(preferences.items[index]);
    addModifier(list, SgOmpClause::e_omp_init_modifier_prefer_type,
                buildOpenMPSource(text));
  }
  for (size_t index = 0; index < types.count; ++index)
    addModifier(list, types.items[index] == ROUP_OMP_INTEROP_TYPE_TARGET
                          ? SgOmpClause::e_omp_init_modifier_target
                          : SgOmpClause::e_omp_init_modifier_targetsync);
}

SgOmpClause *
OpenMPClauses::buildAppendArgs(const RoupOmpAppendOperationList &trees) const {
  auto *clause = new SgOmpAppendArgsClause();
  for (size_t index = 0; index < trees.count; ++index) {
    const RoupOmpInteropInitModifiers &tree = trees.items[index].interop;
    SgOmpInitModifierList *modifiers = buildModifierList();
    addInteropModifiers(modifiers, tree.interop_types, tree.preferences);
    auto *operation = positioned(new SgOmpAppendArgsOperation(modifiers));
    modifiers->set_parent(operation);
    clause->get_interop_operations().push_back(operation);
    operation->set_parent(clause);
  }
  return clause;
}

SgOmpClause *OpenMPClauses::buildInit(SgOmpInitModifierList *modifiers,
                                      const RoupExpr &variable) const {
  SgExpression *operand = buildExpression(variable);
  auto *clause = new SgOmpInitClause(modifiers, operand);
  modifiers->set_parent(clause);
  own(clause, operand);
  return clause;
}

SgOmpClause *OpenMPClauses::buildInterop(const RoupOmpClause &tree) const {
  const RoupOmpClausePayloadInitInterop &interop = tree.payload.init_interop;
  SgOmpInitModifierList *modifiers = buildModifierList();
  if (tree.directive_name_modifier != nullptr)
    addModifier(modifiers, SgOmpClause::e_omp_init_modifier_interop);
  addInteropModifiers(modifiers, interop.interop_types, interop.preferences);
  return buildInit(modifiers, interop.variable);
}

SgOmpClause *OpenMPClauses::buildDepobj(const RoupOmpClause &tree) const {
  const RoupOmpClausePayloadInitDepobj &depobj = tree.payload.init_depobj;
  SgOmpInitModifierList *modifiers = buildModifierList();
  if (tree.directive_name_modifier != nullptr)
    addModifier(modifiers, SgOmpClause::e_omp_init_modifier_depobj);
  addModifier(modifiers, depinfoModifier(depobj.dependence),
              buildLocator(depobj.locator));
  return buildInit(modifiers, depobj.variable);
}

SgOmpClause *
OpenMPClauses::buildInduction(const RoupOmpClausePayloadInduction &tree) const {
  if (tree.modifier != nullptr)
    unsupportedInOpenMP("the strict or relaxed modifier of induction");
  std::string label;
  switch (tree.identifier.tag) {
  case ROUP_OMP_INDUCTION_IDENTIFIER_ADD:
    label = "+";
    break;
  case ROUP_OMP_INDUCTION_IDENTIFIER_MULTIPLY:
    label = "*";
    break;
  case ROUP_OMP_INDUCTION_IDENTIFIER_NAME:
    label = identifierOf(tree.identifier.name);
    break;
  case ROUP_OMP_INDUCTION_IDENTIFIER_DEFINED_OPERATOR:
    unsupportedInOpenMP("an operator of Fortran");
  }
  auto *clause = new SgOmpInductionClause();
  const auto add = [clause](SgOmpClause::omp_induction_item_kind_enum kind,
                            const std::string &name, SgExpression *expression) {
    auto *item = positioned(new SgOmpInductionItem(kind, name, expression));
    own(item, expression);
    clause->get_items().push_back(item);
    item->set_parent(clause);
  };
  add(SgOmpClause::e_omp_induction_item_step, "",
      buildExpression(tree.step));
  for (size_t index = 0; index < tree.items.count; ++index)
    add(index == 0 ? SgOmpClause::e_omp_induction_item_binding
                   : SgOmpClause::e_omp_induction_item_expression,
        index == 0 ? label : "",
        expressions_.build(tree.items.items[index].variable));
  return clause;
}

SgOmpApplyClause *
OpenMPClauses::buildApply(const RoupOmpClausePayloadApply &tree) const {
  auto *clause = positioned(new SgOmpApplyClause(
      tree.loop_modifier != nullptr ? spellingOfLoops(*tree.loop_modifier)
                                    : std::string()));
  const auto add = [clause](SgOmpClause::omp_apply_transform_kind_enum kind,
                            bool follows_directive, SgExpression *argument,
                            SgOmpApplyClause *nested) {
    const auto separator = clause->get_transformations().empty()
                               ? SgOmpClause::e_omp_clause_separator_none
                           : follows_directive
                               ? SgOmpClause::e_omp_clause_separator_space
                               : SgOmpClause::e_omp_clause_separator_comma;
    auto *item = positioned(
        new SgOmpApplyTransformation(kind, separator, "", argument, nested));
    own(item, argument);
    if (nested != nullptr)
      nested->set_parent(item);
    clause->get_transformations().push_back(item);
    item->set_parent(clause);
  };
  for (size_t index = 0; index < tree.applied_directives.count; ++index) {
    const RoupOmpDirective &directive = tree.applied_directives.items[index];
    auto kind = SgOmpClause::e_omp_apply_transform_unknown;
    switch (directive.kind) {
    case ROUP_OMP_DIRECTIVE_KIND_UNROLL:
      kind = SgOmpClause::e_omp_apply_transform_unroll;
      break;
    case ROUP_OMP_DIRECTIVE_KIND_REVERSE:
      kind = SgOmpClause::e_omp_apply_transform_reverse;
      break;
    case ROUP_OMP_DIRECTIVE_KIND_INTERCHANGE:
      kind = SgOmpClause::e_omp_apply_transform_interchange;
      break;
    case ROUP_OMP_DIRECTIVE_KIND_NOTHING:
      kind = SgOmpClause::e_omp_apply_transform_nothing;
      break;
    case ROUP_OMP_DIRECTIVE_KIND_TILE:
      kind = SgOmpClause::e_omp_apply_transform_tile_sizes;
      break;
    default:
      unsupportedInOpenMP("this directive in an apply clause");
    }
    SgExpression *argument = nullptr;
    std::vector<SgOmpApplyClause *> nested;
    for (size_t at = 0; at < directive.clauses.count; ++at) {
      const RoupOmpClausePayload &payload = directive.clauses.items[at].payload;
      switch (payload.tag) {
      case ROUP_OMP_CLAUSE_PAYLOAD_FULL:
        if (payload.full != nullptr)
          unsupportedInOpenMP("full with an argument");
        kind = SgOmpClause::e_omp_apply_transform_unroll_full;
        break;
      case ROUP_OMP_CLAUSE_PAYLOAD_PARTIAL:
        if (payload.partial == nullptr)
          unsupportedInOpenMP("partial without a factor in an apply clause");
        kind = SgOmpClause::e_omp_apply_transform_unroll_partial;
        argument = buildExpression(*payload.partial);
        break;
      case ROUP_OMP_CLAUSE_PAYLOAD_SIZES:
        argument = buildExpressions(payload.sizes);
        break;
      case ROUP_OMP_CLAUSE_PAYLOAD_APPLY:
        nested.push_back(buildApply(payload.apply));
        break;
      default:
        unsupportedInOpenMP("this clause in an apply clause");
      }
    }
    add(kind, false, argument, nullptr);
    for (SgOmpApplyClause *inner : nested)
      add(SgOmpClause::e_omp_apply_transform_nested_apply, true, nullptr,
          inner);
  }
  return clause;
}

SgOmpClause *OpenMPClauses::buildVariants(const RoupOmpClause &tree) const {
  const RoupOmpClausePayloadMetadirectiveSelector &variants =
      tree.payload.metadirective_selector;
  const RoupOmpSelector *selector = variants.selector;
  SgStatement *variant =
      selector != nullptr && selector->nested_directive != nullptr
          ? buildOpenMPVariant(*selector->nested_directive, *this)
          : nullptr;
  SgOmpClause *clause = nullptr;
  switch (variants.kind) {
  case ROUP_OMP_CLAUSE_KIND_WHEN: {
    auto *when = new SgOmpWhenClause(variant);
    when->get_context_selector_sets() =
        buildOpenMPSelectorSets(*selector, *this);
    for (SgOmpContextSelectorSet *set : when->get_context_selector_sets())
      set->set_parent(when);
    clause = when;
    break;
  }
  case ROUP_OMP_CLAUSE_KIND_MATCH: {
    auto *match = new SgOmpMatchClause();
    match->get_context_selector_sets() =
        buildOpenMPSelectorSets(*selector, *this);
    for (SgOmpContextSelectorSet *set : match->get_context_selector_sets())
      set->set_parent(match);
    clause = match;
    break;
  }
  case ROUP_OMP_CLAUSE_KIND_OTHERWISE:
    // It was called "default" before OpenMP 5.2.
    if (tree.syntax.source_alias != nullptr)
      clause =
          new SgOmpDefaultClause(SgOmpClause::e_omp_default_variant, variant);
    else
      clause = new SgOmpOtherwiseClause(variant);
    break;
  default:
    ROSE_ABORT();
  }
  if (variant != nullptr)
    variant->set_parent(clause);
  return clause;
}
