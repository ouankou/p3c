#include "omp_lowering.h"
#include <functional>

#include "sage3basic.h"

using namespace std;
using namespace SageBuilder;
using namespace SageInterface;

namespace OmpSupport {

bool isOmpContextSelectorMetadataDirective(const SgNode *node) {
  for (const SgNode *owner = node; owner != nullptr;
       owner = owner->get_parent()) {
    if (isSgOmpContextSelector(owner) != nullptr) {
      return true;
    }
  }
  return false;
}

namespace {
bool shouldSkipImplicitDataSharingVar(const SgInitializedName *init_var) {
  ASSERT_not_null(init_var);
  return init_var->get_is_predefined_identifier();
}

bool scheduleKindUsesImplicitChunkOne(
    SgOmpClause::omp_schedule_kind_enum schedule_kind) {
  return schedule_kind == SgOmpClause::e_omp_schedule_kind_dynamic ||
         schedule_kind == SgOmpClause::e_omp_schedule_kind_guided;
}
} // namespace

void analyzeOmpMetadirective(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpMetadirectiveStatement *target = isSgOmpMetadirectiveStatement(node);

  ROSE_ASSERT(target != NULL);

  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);
  AttachedPreprocessingInfoType save_buf1, save_buf2, save_buf_inside;
  cutPreprocessingInfo(target, PreprocessingInfo::before, save_buf1);
  cutPreprocessingInfo(target, PreprocessingInfo::after, save_buf2);

  cutPreprocessingInfo(target, PreprocessingInfo::inside, save_buf_inside);

  SgIfStmt *root_if_statement = NULL;
  SgStatement *variant_directive;
  SgStatement *variant_body = copyStatement(body);
  ROSE_ASSERT(variant_body != NULL);
  SgIfStmt *if_stmt = NULL;
  SgIfStmt *previous_if_stmt = NULL;
  auto requireRuntimeCondition = [](SgOmpWhenClause *when_clause) {
    if (when_clause == nullptr) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[metadirective]: null when "
                   "clause\n";
      ROSE_ABORT();
    }
    SgExpression *condition = nullptr;
    const SgOmpContextSelectorSetPtrList &sets =
        when_clause->get_context_selector_sets();
    if (sets.size() != 1) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[metadirective]: when clause "
                   "must own exactly one selector set\n";
      ROSE_ABORT();
    }
    for (SgOmpContextSelectorSet *set : sets) {
      if (set == nullptr ||
          set->get_set_kind() != SgOmpClause::e_omp_context_selector_set_user) {
        std::cerr << "REX_OMP_LOWERING_UNSUPPORTED[metadirective]: lowering "
                     "requires a sole user condition selector\n";
        ROSE_ABORT();
      }
      const SgOmpContextSelectorPtrList &selectors = set->get_selectors();
      SgOmpContextSelector *selector =
          selectors.size() == 1 ? selectors.front() : nullptr;
      const SgOmpContextSelectorPropertyPtrList *properties =
          selector != nullptr ? &selector->get_properties() : nullptr;
      SgOmpContextSelectorProperty *property =
          properties != nullptr && properties->size() == 1 ? properties->front()
                                                           : nullptr;
      if (selector == nullptr || selector->get_parent() != set ||
          selector->get_selector_kind() !=
              SgOmpClause::e_omp_context_trait_condition ||
          selector->get_score() != nullptr ||
          selector->get_construct_directive() != nullptr ||
          !selector->get_implementation_defined_name().is_null() ||
          property == nullptr || property->get_parent() != selector ||
          property->get_expression() == nullptr ||
          property->get_expression()->get_parent() != property ||
          property->get_context_kind() !=
              SgOmpClause::e_omp_when_context_kind_unknown ||
          property->get_context_vendor() !=
              SgOmpClause::e_omp_when_context_vendor_unspecified ||
          property->get_atomic_default_mem_order() !=
              SgOmpClause::e_omp_atomic_default_mem_order_kind_unspecified ||
          condition != nullptr) {
        std::cerr << "REX_OMP_LOWERING_UNSUPPORTED[metadirective]: user set "
                     "must contain one unscored condition\n";
        ROSE_ABORT();
      }
      condition = property->get_expression();
    }
    if (condition == nullptr) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[metadirective]: user condition "
                   "is absent\n";
      ROSE_ABORT();
    }
    SgExpression *copied_condition = SageInterface::copyExpression(condition);
    if (copied_condition == nullptr || copied_condition == condition ||
        copied_condition->get_parent() != nullptr) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[metadirective]: condition "
                   "copy is not a detached expression\n";
      ROSE_ABORT();
    }
    return copied_condition;
  };
  if (hasClause(target, V_SgOmpWhenClause)) {
    Rose_STL_Container<SgOmpClause *> clauses =
        getClause(target, V_SgOmpWhenClause);
    SgOmpWhenClause *when_clause = isSgOmpWhenClause(clauses[0]);
    SgExpression *condition_expression = requireRuntimeCondition(when_clause);
    SgExprStatement *condition_statement =
        buildExprStatement(condition_expression);
    variant_directive = when_clause->get_variant_directive();
    if (variant_directive) {
      SgOmpBodyStatement *variant_body_statement =
          isSgOmpBodyStatement(variant_directive);
      if (variant_body_statement == nullptr) {
        std::cerr << "REX_OMP_LOWERING_INVARIANT[metadirective]: variant "
                     "directive cannot own a body\n";
        ROSE_ABORT();
      }
      variant_body_statement->set_body(variant_body);
      setOneSourcePositionForTransformation(variant_directive);
      variant_body->set_parent(variant_directive);
      if_stmt = buildIfStmt(condition_statement, variant_directive, body);
    } else {
      if_stmt = buildIfStmt(condition_statement, variant_body, body);
    }
    root_if_statement = if_stmt;
    for (unsigned int i = 1; i < clauses.size(); i++) {
      previous_if_stmt = if_stmt;
      when_clause = isSgOmpWhenClause(clauses[i]);
      condition_expression = requireRuntimeCondition(when_clause);
      condition_statement = buildExprStatement(condition_expression);
      variant_directive = when_clause->get_variant_directive();
      variant_body = copyStatement(body);
      ROSE_ASSERT(variant_body != NULL);
      if (variant_directive) {
        SgOmpBodyStatement *variant_body_statement =
            isSgOmpBodyStatement(variant_directive);
        if (variant_body_statement == nullptr) {
          std::cerr << "REX_OMP_LOWERING_INVARIANT[metadirective]: variant "
                       "directive cannot own a body\n";
          ROSE_ABORT();
        }
        variant_directive->set_parent(target->get_parent());
        variant_body_statement->set_body(variant_body);
        setOneSourcePositionForTransformation(variant_directive);
        variant_body->set_parent(variant_directive);
        if_stmt = buildIfStmt(condition_statement, variant_directive, NULL);
      } else {
        if_stmt = buildIfStmt(condition_statement, body, NULL);
      }
      previous_if_stmt->set_false_body(if_stmt);
    }
  }

  SageInterface::replaceStatement(target, root_if_statement, true);
  pastePreprocessingInfo(root_if_statement, PreprocessingInfo::after,
                         save_buf2);
  pastePreprocessingInfo(root_if_statement, PreprocessingInfo::before,
                         save_buf1);
} // end analyze omp metadirective

void normalizeOmpLoop(SgStatement *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);
  switch (node->variantT()) {
  case V_SgOmpForStatement:
  case V_SgOmpTargetParallelForStatement:
  case V_SgOmpTargetTeamsDistributeParallelForStatement:
    break;
  default:
    return;
  }

  SgScopeStatement *p_scope = target->get_scope();
  ROSE_ASSERT(p_scope != NULL);
  SgStatement *loop = target->get_body();
  ROSE_ASSERT(loop != NULL);
  ROSE_ASSERT(isSgForStatement(loop) != NULL);

  Rose_STL_Container<SgOmpClause *> clauses =
      getClause(target, V_SgOmpScheduleClause);
  if (clauses.size() != 0) {
    ROSE_ASSERT(clauses.size() == 1);
    SgOmpScheduleClause *s_clause = isSgOmpScheduleClause(clauses[0]);
    ROSE_ASSERT(s_clause);
    SgOmpClause::omp_schedule_kind_enum sg_kind = s_clause->get_kind();
    if (!s_clause->get_chunk_size() &&
        scheduleKindUsesImplicitChunkOne(sg_kind)) {
      SgExpression *chunk_size = buildIntVal(1);
      s_clause->set_chunk_size(chunk_size);
      chunk_size->set_parent(s_clause);
      SageInterface::publishGeneratedSubtreeOutputOwner(chunk_size, s_clause);
    }
  } else {
    SgOmpClause::omp_schedule_modifier_enum sg_modifier1 =
        SgOmpClause::e_omp_schedule_modifier_unspecified;
    SgOmpClause::omp_schedule_modifier_enum sg_modifier2 =
        SgOmpClause::e_omp_schedule_modifier_unspecified;
    SgOmpClause::omp_schedule_kind_enum sg_kind =
        SgOmpClause::e_omp_schedule_kind_static;
    SgExpression *chunk_size = NULL;
    SgOmpScheduleClause *sg_clause = new SgOmpScheduleClause(
        sg_modifier1, sg_modifier2, sg_kind, chunk_size);

    ROSE_ASSERT(sg_clause);
    setOneSourcePositionForTransformation(sg_clause);
    addGeneratedOmpClause(target, sg_clause);
    SageInterface::publishGeneratedSubtreeOutputOwner(sg_clause, target);
  }
}

//! Collect threadprivate variables within the current project, return a set
//! to avoid duplicated elements
std::set<SgInitializedName *> collectThreadprivateVariables() {
  std::set<SgInitializedName *> result;
  for (SgOmpThreadprivateStatement *directive :
       getSgNodeListFromMemoryPool<SgOmpThreadprivateStatement>()) {
    for (SgExpression *item : directive->get_variables()) {
      SgVarRefExp *reference = isSgVarRefExp(item);
      if (reference == nullptr || reference->get_symbol() == nullptr ||
          reference->get_symbol()->get_declaration() == nullptr) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[threadprivate-collection]: "
                "item=%p is %s instead of one exact variable reference\n",
                static_cast<void *>(item),
                item != nullptr ? item->sage_class_name() : "null");
        ROSE_ABORT();
      }
      result.insert(reference->get_symbol()->get_declaration());
    }
  }
  return result;
}

// Check if a variable that is determined to be shared in all enclosing
// constructs, up to and including the innermost enclosing parallel construct,
// is shared start_stmt is the start point to find enclosing OpenMP
// constructs. It is excluded as an enclosing construct for itself.
// TODO: we only check if it is shared to the innermost enclosing parallel
// construct for now
static bool isSharedInEnclosingConstructs(SgInitializedName *init_var,
                                          SgStatement *start_stmt) {
  bool result = false;
  ROSE_ASSERT(init_var != NULL);
  ROSE_ASSERT(start_stmt != NULL);
  if (shouldSkipImplicitDataSharingVar(init_var))
    return true;
  SgScopeStatement *var_scope = init_var->get_scope();
  SgOmpParallelStatement *enclosing_par_stmt =
      getEnclosingNode<SgOmpParallelStatement>(start_stmt, false);
  // Lexically nested within a parallel region
  if (enclosing_par_stmt) {
    // locally declared variables are private to enclosing_par_stmt
    SgScopeStatement *enclosing_construct_scope =
        enclosing_par_stmt->get_scope();
    ROSE_ASSERT(enclosing_construct_scope != NULL);
    if (isAncestor(enclosing_construct_scope, var_scope))
      return false;

    // Explicitly declared as a shared variable
    if (isInClauseVariableList(init_var, enclosing_par_stmt,
                               V_SgOmpSharedClause))
      result = true;
    else { // shared by default
      VariantVector vv(V_SgOmpPrivateClause);
      vv.push_back(V_SgOmpFirstprivateClause);
      vv.push_back(V_SgOmpCopyinClause);
      vv.push_back(V_SgOmpReductionClause);
      if (isInClauseVariableList(init_var, enclosing_par_stmt, vv))
        result = false;
      else
        result = true;
    }
  } else
  // the variable is in an orphaned construct
  // The variable could be
  // 1. a function parameter: it is private to its enclosing parallel region
  // 2. a global variable: either a threadprivate variable or shared by
  // default
  // 3. is a variable declared within an orphaned function: it is private to
  // its enclosing parallel region
  // ?? any other cases?? TODO
  {
    SgFunctionDefinition *func_def = getEnclosingFunctionDefinition(start_stmt);
    ROSE_ASSERT(func_def != NULL);
    if (isSharedByDefaultInOrphanedConstruct(init_var)) {
      set<SgInitializedName *> tp_vars = collectThreadprivateVariables();
      if (tp_vars.find(init_var) != tp_vars.end())
        result = false; // is threadprivate
      else
        result = true; // otherwise
    } else if (isSgFunctionParameterList(init_var->get_parent())) {
      // function parameters are private to its dynamically (non-lexically)
      // nested parallel regions.
      result = false;
    } else if (isAncestor(func_def, var_scope)) {
      // declared within an orphaned function, should be private
      result = false;
    } else {
      cerr << "Error: OmpSupport::isSharedInEnclosingConstructs() \n "
              "Unhandled "
              "variables within an orphaned construct:"
           << endl;
      cerr << "SgInitializedName name = " << init_var->get_name().getString()
           << endl;
      dumpInfo(init_var);
      init_var->get_file_info()->display("tttt");
      ROSE_ABORT();
    }
  }
  return result;
} // end isSharedInEnclosingConstructs()

static const std::vector<VariantT> target_directives = {
    V_SgOmpTargetStatement,
    V_SgOmpTargetTeamsStatement,
    V_SgOmpTargetParallelStatement,
    V_SgOmpTargetTeamsDistributeParallelForStatement,
    V_SgOmpTargetTeamsDistributeStatement,
    V_SgOmpTargetParallelForStatement};

static VariantVector toVariantVector(const std::vector<VariantT> &variants) {
  VariantVector result;
  for (VariantT variant : variants)
    result.push_back(variant);
  return result;
}

static std::vector<SgOmpClauseBodyStatement *>
collectDirectives(SgFile *file, const std::vector<VariantT> &variants) {
  ROSE_ASSERT(file != NULL);
  std::vector<SgOmpClauseBodyStatement *> directives;
  for (SgNode *node :
       NodeQuery::querySubTree(file, toVariantVector(variants))) {
    if (!isOmpContextSelectorMetadataDirective(node))
      directives.push_back(isSgOmpClauseBodyStatement(node));
  }
  return directives;
}

//! Patch up private variables for omp for. The reason is that loop indices
//! should be private by default and this function will make this explicit.
//! This should happen before the actual translation is done.
void patchUpPrivateVariables(SgFile *file) {
  for (SgOmpClauseBodyStatement *loop : collectDirectives(
           file, {V_SgOmpForStatement, V_SgOmpTargetTeamsDistributeStatement,
                  V_SgOmpTargetParallelForStatement,
                  V_SgOmpTargetTeamsDistributeParallelForStatement}))
    patchUpPrivateVariables(loop);
}

// Visit the uses of variables that a directive has no clause for although they
// are declared outside of its region.
static void visitImplicitVariables(
    SgFile *file, const std::vector<VariantT> &directives,
    const std::vector<VariantT> &clauses,
    const std::function<void(SgOmpClauseBodyStatement *, SgVariableSymbol *)>
        &visit) {
  const VariantVector explicit_clauses = toVariantVector(clauses);
  for (SgOmpClauseBodyStatement *target : collectDirectives(file, directives)) {
    SgScopeStatement *directive_scope = target->get_scope();
    ROSE_ASSERT(target->get_body() != NULL);
    for (SgNode *node :
         NodeQuery::querySubTree(target->get_body(), V_SgVarRefExp)) {
      SgVariableSymbol *symbol = isSgVarRefExp(node)->get_symbol();
      ROSE_ASSERT(symbol != NULL);
      SgInitializedName *variable = symbol->get_declaration();
      ROSE_ASSERT(variable != NULL);
      if (shouldSkipImplicitDataSharingVar(variable))
        continue;
      SgScopeStatement *scope = variable->get_scope();
      ROSE_ASSERT(scope != NULL);

      // Variables with automatic storage duration that are declared in
      // a scope inside the construct are private.
      if (isAncestor(directive_scope, scope))
        continue;
      if (isInClauseVariableList(variable, target, explicit_clauses))
        continue;
      // Members of a class or structure are part of another variable.
      if (isSgClassDefinition(scope))
        continue;
      visit(target, symbol);
    }
  }
}

// Adds variables to clauses of target directives that map them in one way. The
// clauses of the source keep their variables, since they can have modifiers.
class ImplicitMapClauses {
public:
  void add(SgOmpClauseBodyStatement *target, SgInitializedName *variable,
           SgExpression *locator, SgOmpClause::omp_map_operator_enum map_type) {
    SgOmpMapClause *&clause = clauses[{target, map_type}];
    if (clause == nullptr) {
      SgExprListExp *items = buildExprListExp();
      clause = new SgOmpMapClause(items, map_type);
      items->set_parent(clause);
      setOneSourcePositionForTransformation(clause);
      addGeneratedOmpClause(target, clause);
    }

    setSourcePositionForTransformation(locator);
    SgOmpMapItem *item = new SgOmpMapItem(locator);
    locator->set_parent(item);
    setOneSourcePositionForTransformation(item);
    clause->get_variables()->append_expression(item);
    markImplicitTargetMapVariable(target, variable);
  }

private:
  std::map<
      std::pair<SgOmpClauseBodyStatement *, SgOmpClause::omp_map_operator_enum>,
      SgOmpMapClause *>
      clauses;
};

// What the defaultmap clauses of a directive say about the variables of a type
static SgOmpClause::omp_defaultmap_behavior_enum
defaultmapBehavior(SgOmpClauseBodyStatement *target, SgType *type) {
  const SgOmpClause::omp_defaultmap_category_enum category =
      isPointerType(type) ? SgOmpClause::e_omp_defaultmap_category_pointer
      : SageInterface::isScalarType(type)
          ? SgOmpClause::e_omp_defaultmap_category_scalar
          : SgOmpClause::e_omp_defaultmap_category_aggregate;
  for (SgOmpClause *clause : getClause(target, V_SgOmpDefaultmapClause)) {
    SgOmpDefaultmapClause *defaultmap = isSgOmpDefaultmapClause(clause);
    if (defaultmap->get_category() == category ||
        defaultmap->get_category() ==
            SgOmpClause::e_omp_defaultmap_category_unspecified)
      return defaultmap->get_behavior();
  }
  return SgOmpClause::e_omp_defaultmap_behavior_default;
}

// Map the variables that a target region uses although the directive has no
// clause for them.
static void patchUpImplicitMappingVariables(SgFile *file,
                                            ImplicitMapClauses &map_clauses) {
  auto map_variable = [&](SgOmpClauseBodyStatement *target,
                          SgVariableSymbol *symbol) {
    SgInitializedName *variable = symbol->get_declaration();
    SgType *type = symbol->get_type()->stripType(SgType::STRIP_MODIFIER_TYPE |
                                                 SgType::STRIP_TYPEDEF_TYPE |
                                                 SgType::STRIP_REFERENCE_TYPE);
    SgArrayType *array_type = isSgArrayType(type);
    // Scalars and pointers are copied to the device, aggregates back too.
    SgOmpClause::omp_map_operator_enum map_type =
        isPointerType(type) || SageInterface::isScalarType(type) ||
                isConstType(array_type != nullptr
                                ? SageInterface::getArrayElementType(array_type)
                                : symbol->get_type())
            ? SgOmpClause::e_omp_map_to
            : SgOmpClause::e_omp_map_tofrom;
    switch (defaultmapBehavior(target, type)) {
    case SgOmpClause::e_omp_defaultmap_behavior_alloc:
      map_type = SgOmpClause::e_omp_map_alloc;
      break;
    case SgOmpClause::e_omp_defaultmap_behavior_to:
      map_type = SgOmpClause::e_omp_map_to;
      break;
    case SgOmpClause::e_omp_defaultmap_behavior_from:
      map_type = SgOmpClause::e_omp_map_from;
      break;
    case SgOmpClause::e_omp_defaultmap_behavior_tofrom:
      map_type = SgOmpClause::e_omp_map_tofrom;
      break;
    case SgOmpClause::e_omp_defaultmap_behavior_firstprivate:
      addClauseVariable(variable, target, V_SgOmpFirstprivateClause);
      return;
    default:
      break;
    }
    // The other parts of a combined directive update the variable.
    if (isInClauseVariableList(
            variable, target,
            toVariantVector({V_SgOmpLastprivateClause, V_SgOmpLinearClause})))
      map_type = SgOmpClause::e_omp_map_tofrom;

    SgExpression *locator = buildVarRefExp(symbol);
    if (array_type != nullptr) {
      SgExpression *array_length = array_type->get_index();
      if (array_length == nullptr ||
          isSgNullExpression(array_length) != nullptr) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[implicit-map-array-bound]: array=%s "
                "has no exact outer bound\n",
                symbol->get_name().getString().c_str());
        ROSE_ABORT();
      }
      locator = buildPntrArrRefExp(
          locator,
          buildSubscriptExpression_nfi(
              buildIntVal(0), copyExpression(array_length), buildIntVal(1)),
          array_type->get_base_type());
    }
    map_clauses.add(target, variable, locator, map_type);
  };
  // The result of a reduction has its own way back from the device.
  visitImplicitVariables(file, target_directives,
                         {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause,
                          V_SgOmpReductionClause, V_SgOmpMapClause},
                         map_variable);
} // end patchUpImplicitMappingVariables()

// The clause for a variable that a parallel or teams region uses without naming
// it in a clause
static VariantT implicitDataSharingClause(SgOmpClauseBodyStatement *target,
                                          SgInitializedName *variable) {
  const auto defaults = getClause(target, V_SgOmpDefaultClause);
  if (defaults.empty())
    return V_SgOmpSharedClause;
  VariantT clause = V_SgOmpSharedClause;
  switch (isSgOmpDefaultClause(defaults.front())->get_data_sharing()) {
  case SgOmpClause::e_omp_default_firstprivate:
    clause = V_SgOmpFirstprivateClause;
    break;
  case SgOmpClause::e_omp_default_private:
    clause = V_SgOmpPrivateClause;
    break;
  default:
    return clause;
  }
  // The other parts of a combined directive update the variable of the region
  // with these clauses.
  VariantVector updates(V_SgOmpLastprivateClause);
  updates.push_back(V_SgOmpReductionClause);
  updates.push_back(V_SgOmpLinearClause);
  for (SgOmpClauseBodyStatement *part = target;
       part != nullptr && part->get_source_form_is_combined();) {
    part = isSgOmpClauseBodyStatement(part->get_body());
    if (part != nullptr && isInClauseVariableList(variable, part, updates))
      return V_SgOmpSharedClause;
  }
  return clause;
}

static void patchUpImplicitSharedVariables(SgFile *file) {
  auto add_clause = [&](SgOmpClauseBodyStatement *target,
                        SgVariableSymbol *symbol) {
    if (isThreadprivate(symbol))
      return;
    SgInitializedName *variable = symbol->get_declaration();
    const VariantT clause = implicitDataSharingClause(target, variable);
    // Skip variables which are shared in enclosing constructs
    if (clause == V_SgOmpSharedClause && !isSgGlobal(variable->get_scope()) &&
        isSharedInEnclosingConstructs(variable, target))
      return;
    addClauseVariable(variable, target, clause);
  };
  visitImplicitVariables(file,
                         {V_SgOmpParallelStatement, V_SgOmpTeamsStatement,
                          V_SgOmpTeamsDistributeParallelForStatement,
                          V_SgOmpTeamsDistributeStatement},
                         {V_SgOmpPrivateClause, V_SgOmpSharedClause,
                          V_SgOmpFirstprivateClause, V_SgOmpCopyinClause,
                          V_SgOmpReductionClause},
                         add_clause);
} // end patchUpImplicitSharedVariables()

// Copy firstprivate variables of target directives to the device.
static void mapFirstprivateVariables(SgFile *file,
                                     ImplicitMapClauses &map_clauses) {
  for (SgOmpClauseBodyStatement *target :
       collectDirectives(file, target_directives)) {
    for (SgInitializedName *variable :
         collectClauseVariables(target, V_SgOmpFirstprivateClause)) {
      if (!isInClauseVariableList(variable, target, V_SgOmpMapClause))
        map_clauses.add(target, variable, buildVarRefExp(variable),
                        SgOmpClause::e_omp_map_to);
    }
  }
}

bool isInOmpTargetRegion(SgStatement *node) {
  SgOmpExecStatement *target = isSgOmpExecStatement(node);
  ROSE_ASSERT(target);
  SgOmpExecStatement *parent = NULL;
  do {
    parent = isSgOmpExecStatement(target->get_omp_parent());
    if (parent != NULL) {
      switch (parent->variantT()) {
      case V_SgOmpTargetStatement:
      case V_SgOmpTargetTeamsStatement:
      case V_SgOmpTargetTeamsDistributeStatement:
        return true;
      default:
        target = parent;
      }
    }
  } while (parent != NULL);
  return false;
}

// set the parent and children of a given OpenMP executable directive node
void setOmpRelationship(SgStatement *parent, SgStatement *child) {
  SgOmpExecStatement *omp_parent = isSgOmpExecStatement(parent);
  SgOmpExecStatement *omp_child = isSgOmpExecStatement(child);
  if (omp_parent == NULL || omp_child == NULL || omp_parent == omp_child ||
      getOmpParent(child) != parent || omp_child->get_omp_parent() != NULL) {
    fprintf(stderr,
            "REX_OMP_INVARIANT[statement-tree-edge]: parent=%p/%s "
            "child=%p/%s structural-parent=%p semantic-parent=%p does not "
            "identify one fresh exact OpenMP relationship\n",
            static_cast<void *>(parent),
            parent != NULL ? parent->class_name().c_str() : "<null>",
            static_cast<void *>(child),
            child != NULL ? child->class_name().c_str() : "<null>",
            static_cast<void *>(child != NULL ? getOmpParent(child) : NULL),
            static_cast<void *>(omp_child != NULL ? omp_child->get_omp_parent()
                                                  : NULL));
    ROSE_ABORT();
  }
  SgStatementPtrList &children = omp_parent->get_omp_children();
  if (std::find(children.begin(), children.end(), child) != children.end()) {
    fprintf(stderr,
            "REX_OMP_INVARIANT[statement-tree-edge]: parent=%p child=%p "
            "already has a semantic child edge\n",
            static_cast<void *>(parent), static_cast<void *>(child));
    ROSE_ABORT();
  }
  children.push_back(child);
  omp_child->set_omp_parent(parent);
}

// search the OpenMP parent of a given OpenMP executable directive node, not
// its SgNode parent.
SgStatement *getOmpParent(SgStatement *node) {
  SgStatement *parent = isSgStatement(node->get_parent());
  while (parent != NULL) {
    if (isSgOmpExecStatement(parent))
      return parent;
    parent = isSgStatement(parent->get_parent());
  }
  return NULL;
}

// traverse the SgNode AST and fill the information of OpenMP executable
// directive parent and children.
void createOmpStatementTree(SgSourceFile *file) {
  if (file == NULL) {
    fprintf(stderr,
            "REX_OMP_INVARIANT[statement-tree-root]: null source file\n");
    ROSE_ABORT();
  }
  Rose_STL_Container<SgNode *> node_list =
      NodeQuery::querySubTree(file, V_SgOmpExecStatement);
  node_list.erase(std::remove_if(node_list.begin(), node_list.end(),
                                 [](const SgNode *node) {
                                   return isOmpContextSelectorMetadataDirective(
                                       node);
                                 }),
                  node_list.end());

  // This routine is the sole producer of the semantic OpenMP tree. Detach both
  // sides of every prior relationship before rebuilding from structural
  // ownership. Some former semantic parents can already be detached from the
  // project after lowering moved their bodies, so clearing only the attached
  // children's back-pointers would leave stale reverse edges in those parents.
  for (SgNode *raw_node : node_list) {
    SgOmpExecStatement *node = isSgOmpExecStatement(raw_node);
    if (node == NULL) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[statement-tree-node]: query returned a "
              "non-OpenMP executable node=%p\n",
              static_cast<void *>(raw_node));
      ROSE_ABORT();
    }
    SgStatement *old_parent = node->get_omp_parent();
    if (old_parent != NULL) {
      SgOmpExecStatement *old_parent_exec = isSgOmpExecStatement(old_parent);
      if (old_parent_exec == NULL || !SgNode::isLiveNode(old_parent_exec) ||
          std::count(old_parent_exec->get_omp_children().begin(),
                     old_parent_exec->get_omp_children().end(), node) != 1) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[statement-tree-detach]: node=%p has "
                "malformed prior semantic parent=%p\n",
                static_cast<void *>(node), static_cast<void *>(old_parent));
        ROSE_ABORT();
      }
      SgStatementPtrList &old_siblings = old_parent_exec->get_omp_children();
      old_siblings.erase(
          std::find(old_siblings.begin(), old_siblings.end(), node));
      node->set_omp_parent(NULL);
    }
  }

  for (SgNode *raw_node : node_list) {
    SgOmpExecStatement *node = isSgOmpExecStatement(raw_node);
    ROSE_ASSERT(node != NULL);
    for (SgStatement *old_child : node->get_omp_children()) {
      SgOmpExecStatement *old_child_exec = isSgOmpExecStatement(old_child);
      if (old_child_exec == NULL || !SgNode::isLiveNode(old_child_exec) ||
          old_child_exec->get_omp_parent() != node) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[statement-tree-detach]: node=%p has "
                "malformed prior semantic child=%p\n",
                static_cast<void *>(node), static_cast<void *>(old_child));
        ROSE_ABORT();
      }
      old_child_exec->set_omp_parent(NULL);
    }
    node->get_omp_children().clear();
  }

  Rose_STL_Container<SgNode *>::reverse_iterator node_list_iterator;
  for (node_list_iterator = node_list.rbegin();
       node_list_iterator != node_list.rend(); node_list_iterator++) {
    SgOmpExecStatement *node = isSgOmpExecStatement(*node_list_iterator);
    SgStatement *parent = getOmpParent(node);
    if (parent != NULL) {
      setOmpRelationship(parent, node);
    } else {
      node->set_omp_parent(parent);
    }
  }

  for (SgNode *raw_node : node_list) {
    SgOmpExecStatement *node = isSgOmpExecStatement(raw_node);
    ROSE_ASSERT(node != NULL);
    SgStatement *expected_parent = getOmpParent(node);
    if (node->get_omp_parent() != expected_parent) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[statement-tree-validation]: node=%p "
              "expected-parent=%p semantic-parent=%p\n",
              static_cast<void *>(node), static_cast<void *>(expected_parent),
              static_cast<void *>(node->get_omp_parent()));
      ROSE_ABORT();
    }
    if (expected_parent != NULL) {
      SgOmpExecStatement *omp_parent = isSgOmpExecStatement(expected_parent);
      ROSE_ASSERT(omp_parent != NULL);
      if (std::count(omp_parent->get_omp_children().begin(),
                     omp_parent->get_omp_children().end(), node) != 1) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[statement-tree-validation]: node=%p "
                "does not have one exact reverse child edge in parent=%p\n",
                static_cast<void *>(node),
                static_cast<void *>(expected_parent));
        ROSE_ABORT();
      }
    }
    for (SgStatement *child : node->get_omp_children()) {
      SgOmpExecStatement *omp_child = isSgOmpExecStatement(child);
      if (omp_child == NULL || omp_child->get_omp_parent() != node ||
          getOmpParent(child) != node) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[statement-tree-validation]: parent=%p "
                "contains malformed child=%p\n",
                static_cast<void *>(node), static_cast<void *>(child));
        ROSE_ABORT();
      }
    }
  }
}

void setOmpNumTeams(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);

  SgExpression *num_teams_expression = NULL;
  SgOmpNumTeamsClause *num_teams_clause = NULL;
  if (hasClause(target, V_SgOmpNumTeamsClause)) {
    Rose_STL_Container<SgOmpClause *> num_teams_clauses =
        getClause(target, V_SgOmpNumTeamsClause);
    ROSE_ASSERT(num_teams_clauses.size() ==
                1); // should only have one num_teams()
    num_teams_clause = isSgOmpNumTeamsClause(num_teams_clauses[0]);
    ROSE_ASSERT(num_teams_clause->get_expression() != NULL);
  } else {
    num_teams_expression = buildIntVal(256);
    num_teams_clause = new SgOmpNumTeamsClause(num_teams_expression);
    num_teams_expression->set_parent(num_teams_clause);
    setOneSourcePositionForTransformation(num_teams_clause);
    addGeneratedOmpClause(target, num_teams_clause);
    SageInterface::publishGeneratedSubtreeOutputOwner(num_teams_clause, target);
  }
}

void setOmpNumThreads(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);

  SgExpression *num_threads_expression = NULL;
  SgOmpNumThreadsClause *num_threads_clause = NULL;
  if (hasClause(target, V_SgOmpNumThreadsClause)) {
    Rose_STL_Container<SgOmpClause *> num_threads_clauses =
        getClause(target, V_SgOmpNumThreadsClause);
    ROSE_ASSERT(num_threads_clauses.size() ==
                1); // should only have one num_threads()
    num_threads_clause = isSgOmpNumThreadsClause(num_threads_clauses[0]);
    ROSE_ASSERT(num_threads_clause->get_expression() != NULL);
  } else {
    num_threads_expression = buildIntVal(128);
    num_threads_clause = new SgOmpNumThreadsClause(num_threads_expression);
    num_threads_expression->set_parent(num_threads_clause);
    setOneSourcePositionForTransformation(num_threads_clause);
    addGeneratedOmpClause(target, num_threads_clause);
    SageInterface::publishGeneratedSubtreeOutputOwner(num_threads_clause,
                                                      target);
  }
}

void normalizeOmpTargetOffloadingUnits(SgFile *file) {
  ROSE_ASSERT(file != NULL);
  Rose_STL_Container<SgNode *> omp_nodes =
      NodeQuery::querySubTree(file, V_SgOmpExecStatement);
  Rose_STL_Container<SgNode *>::iterator iter;
  SgOmpExecStatement *parent = NULL;
  for (iter = omp_nodes.begin(); iter != omp_nodes.end(); iter++) {
    if (isOmpContextSelectorMetadataDirective(*iter)) {
      continue;
    }
    SgOmpExecStatement *node = isSgOmpExecStatement(*iter);
    ROSE_ASSERT(node != NULL);
    // It doesn't need to check whether the directive is a variant because
    // metadirective has been lowered at this point.
    switch (node->variantT()) {
    case V_SgOmpTargetTeamsStatement:
    case V_SgOmpTargetTeamsDistributeStatement:
      setOmpNumTeams(node);
      break;
    case V_SgOmpTargetParallelForStatement:
    case V_SgOmpTargetParallelStatement:
      setOmpNumThreads(node);
      break;
    case V_SgOmpTargetTeamsDistributeParallelForStatement:
      setOmpNumTeams(node);
      setOmpNumThreads(node);
      break;
    // Check whether parallel/parallel for is in a target region.
    // case V_SgOmpParallelForStatement:
    case V_SgOmpParallelStatement:
      if (isInOmpTargetRegion(node))
        setOmpNumThreads(node);
      break;
    // Check whether teams/teams distribute is in a target region.
    case V_SgOmpTeamsStatement:
    case V_SgOmpTeamsDistributeStatement:
      if (isInOmpTargetRegion(node))
        setOmpNumTeams(node);
      break;
    // Check whether teams distribute parallel for is in a target region.
    case V_SgOmpTeamsDistributeParallelForStatement:
      if (isInOmpTargetRegion(node)) {
        setOmpNumTeams(node);
        setOmpNumThreads(node);
      }
      break;
    default:;
    }
  }
}

void analyze_omp(SgSourceFile *file) {
  clearImplicitTargetMapVariables();

  // Transform omp metadirective to multiple variants.
  Rose_STL_Container<SgNode *> variant_directives =
      NodeQuery::querySubTree(file, V_SgOmpMetadirectiveStatement);
  Rose_STL_Container<SgNode *>::iterator node_list_iterator;
  for (node_list_iterator = variant_directives.begin();
       node_list_iterator != variant_directives.end(); node_list_iterator++) {
    SgStatement *node = isSgStatement(*node_list_iterator);
    ROSE_ASSERT(node != NULL);
    analyzeOmpMetadirective(node);
  }

  normalizeAssociatedLoops(file);

  transformAssociatedLoops(file);

  patchUpPrivateVariables(file);

  patchUpImplicitSharedVariables(file);

  // Only map clauses transfer data.
  ImplicitMapClauses map_clauses;
  patchUpImplicitMappingVariables(file, map_clauses);
  mapFirstprivateVariables(file, map_clauses);

  VariantVector loop_directive_vv = VariantVector(V_SgOmpForStatement);
  loop_directive_vv.push_back(V_SgOmpTargetParallelForStatement);
  loop_directive_vv.push_back(V_SgOmpTargetTeamsDistributeParallelForStatement);
  Rose_STL_Container<SgNode *> node_list =
      NodeQuery::querySubTree(file, loop_directive_vv);
  for (node_list_iterator = node_list.begin();
       node_list_iterator != node_list.end(); node_list_iterator++) {
    if (isOmpContextSelectorMetadataDirective(*node_list_iterator)) {
      continue;
    }
    SgStatement *node = isSgStatement(*node_list_iterator);
    ROSE_ASSERT(node != NULL);
    normalizeOmpLoop(node);
  }

  // Add the information of OpenMP directive parent and children.
  OmpSupport::createOmpStatementTree(file);
  // Normalize num_teams and num_threads in the target region.
  OmpSupport::normalizeOmpTargetOffloadingUnits(file);
}

} // namespace OmpSupport
