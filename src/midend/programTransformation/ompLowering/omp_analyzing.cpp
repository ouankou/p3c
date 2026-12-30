#include "omp_lowering.h"
#include <functional>

#include "sage3basic.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "Outliner.hh"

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
    if (isSharedByDefaultInOrphanedConstruct(init_var)) {
      set<SgInitializedName *> tp_vars = collectThreadprivateVariables();
      if (tp_vars.find(init_var) != tp_vars.end())
        result = false; // is threadprivate
      else
        result = true; // otherwise
    } else {
      // Parameters and variables of the function are private to its dynamically
      // (non-lexically) nested parallel regions.  A lambda can also use those
      // of the functions around it.
      SgFunctionDefinition *function =
          getEnclosingFunctionDefinition(start_stmt);
      while (function != nullptr &&
             !isSgFunctionParameterList(init_var->get_parent()) &&
             !isAncestor(function, var_scope))
        function = getEnclosingFunctionDefinition(function);
      ROSE_ASSERT(function != nullptr);
      result = false;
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
static void
visitImplicitVariables(SgOmpClauseBodyStatement *target,
                       const std::vector<VariantT> &clauses,
                       const std::function<void(SgVariableSymbol *)> &visit) {
  const VariantVector explicit_clauses = toVariantVector(clauses);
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
    visit(symbol);
  }
}

static void visitImplicitVariables(
    SgFile *file, const std::vector<VariantT> &directives,
    const std::vector<VariantT> &clauses,
    const std::function<void(SgOmpClauseBodyStatement *, SgVariableSymbol *)>
        &visit) {
  for (SgOmpClauseBodyStatement *target : collectDirectives(file, directives))
    visitImplicitVariables(target, clauses, [&](SgVariableSymbol *symbol) {
      visit(target, symbol);
    });
}

// Adds variables to clauses of target directives that map them in one way. The
// clauses of the source keep their variables, since they can have modifiers.
class ImplicitMapClauses {
public:
  // A variable without a clause
  void add(SgOmpClauseBodyStatement *target, SgInitializedName *variable,
           SgExpression *locator, SgOmpClause::omp_map_operator_enum map_type) {
    addItem(target, locator, map_type);
    markImplicitTargetMapVariable(target, variable);
  }

  void addItem(SgOmpClauseBodyStatement *target, SgExpression *locator,
               SgOmpClause::omp_map_operator_enum map_type) {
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
      isPointerType(type)    ? SgOmpClause::e_omp_defaultmap_category_pointer
      : isScalarOrEnum(type) ? SgOmpClause::e_omp_defaultmap_category_scalar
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

// Whether a target region gets a copy of a variable of this type if no clause
// says something else.  Other variables are copied back, too.
static bool isCopiedIntoTarget(SgType *type) {
  return isPointerType(type) || isScalarOrEnum(type);
}

unsigned leafConstructs(const SgNode *directive) {
  switch (directive->variantT()) {
  case V_SgOmpTargetStatement:
    return kTarget;
  case V_SgOmpTargetTeamsStatement:
    return kTarget | kTeams;
  case V_SgOmpTargetTeamsDistributeStatement:
    return kTarget | kTeams | kDistribute;
  case V_SgOmpTargetTeamsDistributeParallelForStatement:
    return kTarget | kTeams | kDistribute | kParallel | kFor;
  case V_SgOmpTargetParallelStatement:
    return kTarget | kParallel;
  case V_SgOmpTargetParallelForStatement:
    return kTarget | kParallel | kFor;
  case V_SgOmpTeamsStatement:
    return kTeams;
  case V_SgOmpTeamsDistributeStatement:
    return kTeams | kDistribute;
  case V_SgOmpTeamsDistributeParallelForStatement:
    return kTeams | kDistribute | kParallel | kFor;
  case V_SgOmpDistributeStatement:
    return kDistribute;
  case V_SgOmpDistributeParallelForStatement:
    return kDistribute | kParallel | kFor;
  case V_SgOmpParallelStatement:
    return kParallel;
  case V_SgOmpForStatement:
    return kFor;
  default:
    return 0;
  }
}

// The directive for a combination of constructs that becomes one kernel, or
// null
static SgOmpClauseBodyStatement *buildTargetDirective(unsigned constructs) {
  switch (constructs) {
  case kTarget | kTeams:
    return new SgOmpTargetTeamsStatement(nullptr, nullptr,
                                         new SgOmpClauseList());
  case kTarget | kTeams | kDistribute:
    return new SgOmpTargetTeamsDistributeStatement(nullptr, nullptr,
                                                   new SgOmpClauseList());
  case kTarget | kTeams | kDistribute | kParallel | kFor:
    return new SgOmpTargetTeamsDistributeParallelForStatement(
        nullptr, nullptr, new SgOmpClauseList());
  case kTarget | kParallel:
    return new SgOmpTargetParallelStatement(nullptr, nullptr,
                                            new SgOmpClauseList());
  case kTarget | kParallel | kFor:
    return new SgOmpTargetParallelForStatement(nullptr, nullptr,
                                               new SgOmpClauseList());
  default:
    return nullptr;
  }
}

// An if clause without a modifier applies to all constructs of its directive.
static void nameConstructOfIfClause(SgOmpClauseBodyStatement *directive,
                                    SgOmpClause::omp_if_modifier_enum name) {
  for (SgOmpClause *clause : getClause(directive, V_SgOmpIfClause))
    if (isSgOmpIfClause(clause)->get_modifier() ==
        SgOmpClause::e_omp_if_modifier_unknown)
      isSgOmpIfClause(clause)->set_modifier(name);
}

static void removeClauseVariable(SgOmpClauseBodyStatement *directive,
                                 VariantT kind, SgInitializedName *variable) {
  for (SgOmpClause *clause : getClause(directive, kind)) {
    SgExpressionPtrList &items =
        isSgOmpVariablesClause(clause)->get_variables()->get_expressions();
    for (auto item = items.begin(); item != items.end();) {
      SgVarRefExp *reference = isSgVarRefExp(*item);
      if (reference != nullptr &&
          reference->get_symbol()->get_declaration() == variable) {
        item = items.erase(item);
        reference->set_parent(nullptr);
        SageInterface::discardAST(reference);
      } else {
        ++item;
      }
    }
    if (items.empty()) {
      removeOmpClause(directive, clause);
      SageInterface::discardAST(clause);
    }
  }
}

static void moveClauses(SgOmpClauseBodyStatement *source,
                        SgOmpClauseBodyStatement *destination) {
  SgOmpClauseList *clauses = getOmpClauseList(source);
  while (!clauses->get_clauses().empty()) {
    SgOmpClause *clause = clauses->get_clauses().front();
    clauses->remove_clause(clause);
    getOmpClauseList(destination)->append_clause(clause);
  }
}

void initializeDirective(SgOmpClauseBodyStatement *directive, SgStatement *body,
                         const SgOmpClauseBodyStatement *source) {
  directive->set_body(body);
  body->set_parent(directive);
  getOmpClauseList(directive)->set_parent(directive);
  Sg_File_Info *start = new Sg_File_Info(*source->get_startOfConstruct());
  Sg_File_Info *end = new Sg_File_Info(*source->get_endOfConstruct());
  directive->set_startOfConstruct(start);
  directive->set_file_info(start);
  directive->set_endOfConstruct(end);
  start->set_parent(directive);
  end->set_parent(directive);
}

static SgStatement *takeBody(SgOmpClauseBodyStatement *directive) {
  SgStatement *body = directive->get_body();
  directive->set_body(nullptr);
  body->set_parent(nullptr);
  return body;
}

static bool hasSimdConstruct(const SgNode *directive) {
  return isSgOmpForSimdStatement(directive) ||
         isSgOmpTaskloopSimdStatement(directive) ||
         isSgOmpMasterTaskloopSimdStatement(directive) ||
         isSgOmpMaskedTaskloopSimdStatement(directive) ||
         isSgOmpParallelMasterTaskloopSimdStatement(directive);
}

// Replace a combined directive with one directive for each of its constructs:
// `parallel master taskloop` with a parallel region that has a masked construct
// with a taskloop. Vectorization is left to the compiler of the generated
// program.
static void separateConstructs(SgOmpClauseBodyStatement *directive) {
  if (hasSimdConstruct(directive))
    for (VariantT kind : {V_SgOmpSafelenClause, V_SgOmpSimdlenClause,
                          V_SgOmpAlignedClause, V_SgOmpNontemporalClause})
      removeClause(directive, kind);

  const bool is_worksharing = isSgOmpForSimdStatement(directive) != nullptr;
  const bool has_no_loop = isSgOmpParallelMaskedStatement(directive) ||
                           isSgOmpParallelMasterStatement(directive);
  SgOmpClauseBodyStatement *loop = nullptr;
  SgOmpClauseBodyStatement *masked = nullptr;
  SgOmpClauseBodyStatement *parallel = nullptr;
  if (is_worksharing)
    loop = new SgOmpForStatement(nullptr, nullptr, new SgOmpClauseList());
  else if (!has_no_loop)
    loop = new SgOmpTaskloopStatement(nullptr, nullptr, new SgOmpClauseList());
  if (!is_worksharing && !isSgOmpTaskloopSimdStatement(directive))
    masked = new SgOmpMaskedStatement(nullptr, nullptr, new SgOmpClauseList());
  if (has_no_loop || isSgOmpParallelMasterTaskloopStatement(directive) ||
      isSgOmpParallelMasterTaskloopSimdStatement(directive))
    parallel =
        new SgOmpParallelStatement(nullptr, nullptr, new SgOmpClauseList());

  SgStatement *region = takeBody(directive);
  for (SgOmpClauseBodyStatement *construct : {loop, masked, parallel}) {
    if (construct == nullptr)
      continue;
    initializeDirective(construct, region, directive);
    region = construct;
  }

  for (SgOmpClause *clause :
       SgOmpClausePtrList(getOmpClauseList(directive)->get_clauses())) {
    getOmpClauseList(directive)->remove_clause(clause);
    SgOmpClauseBodyStatement *owner = loop != nullptr ? loop : parallel;
    switch (clause->variantT()) {
    case V_SgOmpFilterClause:
      owner = masked;
      break;
    case V_SgOmpNumThreadsClause:
    case V_SgOmpProcBindClause:
    case V_SgOmpCopyinClause:
    case V_SgOmpDefaultClause:
    case V_SgOmpSharedClause:
      if (parallel != nullptr)
        owner = parallel;
      break;
    case V_SgOmpIfClause: {
      // A clause without the name of a construct applies to all of them.
      auto *condition = isSgOmpIfClause(clause);
      const SgOmpClause::omp_if_modifier_enum name = condition->get_modifier();
      if (name == SgOmpClause::e_omp_if_simd ||
          (name == SgOmpClause::e_omp_if_modifier_unknown && is_worksharing))
        owner = nullptr;
      else if (parallel != nullptr && name != SgOmpClause::e_omp_if_taskloop) {
        owner = parallel;
        if (loop != nullptr && name == SgOmpClause::e_omp_if_modifier_unknown) {
          auto *copy = new SgOmpIfClause(
              copyExpression(condition->get_expression()), name);
          copy->get_expression()->set_parent(copy);
          setOneSourcePositionForTransformation(copy);
          addGeneratedOmpClause(loop, copy);
        }
      }
      break;
    }
    default:
      break;
    }
    if (owner != nullptr)
      getOmpClauseList(owner)->append_clause(clause);
    else
      SageInterface::discardAST(clause);
  }
  replaceStatement(directive, isSgStatement(region), true);
  retireConsumedOmpDirective(directive);
}

// Return whether a target directive copies a variable back.
static bool isMappedBack(SgOmpClauseBodyStatement *target,
                         SgInitializedName *variable) {
  auto copies_back = [](SgOmpClause::omp_map_operator_enum map_type) {
    return map_type != SgOmpClause::e_omp_map_to &&
           map_type != SgOmpClause::e_omp_map_alloc &&
           map_type != SgOmpClause::e_omp_map_storage;
  };
  for (SgOmpClause *clause : getClause(target, V_SgOmpMapClause)) {
    SgOmpMapClause *map = isSgOmpMapClause(clause);
    for (SgExpression *item : map->get_variables()->get_expressions()) {
      SgVarRefExp *reference =
          isSgVarRefExp(isSgOmpMapItem(item)->get_expression());
      if (reference != nullptr &&
          reference->get_symbol()->get_declaration() == variable)
        return copies_back(map->get_operation());
    }
  }
  SgType *type = variable->get_type()->stripType(SgType::STRIP_MODIFIER_TYPE |
                                                 SgType::STRIP_TYPEDEF_TYPE |
                                                 SgType::STRIP_REFERENCE_TYPE);
  const auto behavior = defaultmapBehavior(target, type);
  return behavior == SgOmpClause::e_omp_defaultmap_behavior_from ||
         behavior == SgOmpClause::e_omp_defaultmap_behavior_tofrom ||
         (behavior == SgOmpClause::e_omp_defaultmap_behavior_default &&
          !isCopiedIntoTarget(type));
}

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

bool mayChange(SgStatement *region, SgInitializedName *variable) {
  // The indices of the loops that a directive divides are private.
  std::set<SgNode *> private_regions;
  for (SgNode *loop : NodeQuery::querySubTree(region, V_SgForStatement)) {
    if (SageInterface::getLoopIndexVariable(loop) != variable)
      continue;
    SgNode *const outermost =
        region->get_parent() != nullptr ? region->get_parent() : region;
    for (SgNode *node = loop; node != outermost;) {
      node = node->get_parent();
      if (isSgOmpSimdStatement(node) != nullptr ||
          (leafConstructs(node) & (kDistribute | kFor)) != 0)
        private_regions.insert(node);
    }
  }
  const VariantVector updates = toVariantVector(
      {V_SgOmpReductionClause, V_SgOmpLastprivateClause, V_SgOmpLinearClause});
  for (SgNode *node : NodeQuery::querySubTree(region, V_SgVarRefExp)) {
    auto *reference = isSgVarRefExp(node);
    if (reference->get_symbol()->get_declaration() != variable ||
        std::any_of(private_regions.begin(), private_regions.end(),
                    [&](SgNode *directive) {
                      return SageInterface::isAncestor(directive, reference);
                    }))
      continue;
    if (SageInterface::isUseByAddressVariableRef(reference))
      return true;
    if (auto *clause = SageInterface::getEnclosingNode<SgOmpClause>(reference))
      if (std::find(updates.begin(), updates.end(), clause->variantT()) !=
          updates.end())
        return true;
    // Look at the part of the variable that the program uses.
    SgExpression *object = reference;
    while (auto *access = isSgBinaryOp(object->get_parent())) {
      const bool is_part =
          access->get_lhs_operand() == object &&
          (isSgDotExp(access) != nullptr ||
           (isSgPntrArrRefExp(access) != nullptr &&
            isSgArrayType(Rose::AST::referencedType(object->get_type())
                              ->stripTypedefsAndModifiers()) != nullptr));
      if (!is_part)
        break;
      object = access;
    }
    if (object->isUsedAsLValue() ||
        isSgArrayType(Rose::AST::referencedType(object->get_type())
                          ->stripTypedefsAndModifiers()) != nullptr)
      return true;
  }
  return false;
}

// Give the program a copy of a variable for a target directive.
static SgInitializedName *copyForTarget(SgOmpClauseBodyStatement *target,
                                        SgBasicBlock *block,
                                        SgInitializedName *variable,
                                        bool has_value) {
  SgType *type = Rose::AST::referencedType(variable->get_type());
  const bool is_array =
      isSgArrayType(type->stripTypedefsAndModifiers()) != nullptr;
  const std::string name = "__" + variable->get_name().getString() +
                           "_on_target" +
                           SageInterface::generateUniqueVariableName(block, "");
  SgVariableDeclaration *copy = buildVariableDeclaration(
      name, type,
      has_value && !is_array
          ? buildAssignInitializer(buildVarRefExp(variable), type)
          : nullptr,
      block);
  SageInterface::insertStatementBefore(target, copy);
  if (has_value && is_array)
    SageInterface::insertStatementBefore(
        target,
        buildFunctionCallStmt(
            "__builtin_memcpy", buildPointerType(buildVoidType()),
            buildExprListExp(buildVarRefExp(copy), buildVarRefExp(variable),
                             buildSizeOfOp(buildVarRefExp(copy),
                                           requireTargetSizeType(block))),
            block));
  replaceVariableReferences(
      target, isSgVariableSymbol(variable->get_symbol_from_symbol_table()),
      getFirstVarSym(copy));
  return getFirstVarSym(copy)->get_declaration();
}

// The clauses that give a construct its own copy of a variable
static const VariantVector own_variable_clauses = toVariantVector(
    {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause, V_SgOmpReductionClause,
     V_SgOmpLastprivateClause, V_SgOmpLinearClause});

// The variables that threads or teams of a nested construct share and can
// change although they are private to the target region:
//   #pragma omp target firstprivate(x)
//   #pragma omp parallel
//   #pragma omp atomic
//   x++;
static std::vector<SgInitializedName *>
findChangedCopies(SgOmpClauseBodyStatement *target,
                  SgOmpClauseBodyStatement *nested) {
  std::vector<SgInitializedName *> copies = collectClauseVariables(
      target,
      toVariantVector({V_SgOmpPrivateClause, V_SgOmpFirstprivateClause}));
  visitImplicitVariables(
      target,
      {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause, V_SgOmpReductionClause,
       V_SgOmpMapClause},
      [&](SgVariableSymbol *symbol) {
        SgInitializedName *variable = symbol->get_declaration();
        SgType *type = Rose::AST::referencedType(variable->get_type())
                           ->stripTypedefsAndModifiers();
        const auto behavior = defaultmapBehavior(target, type);
        if (std::find(copies.begin(), copies.end(), variable) == copies.end() &&
            (behavior == SgOmpClause::e_omp_defaultmap_behavior_firstprivate ||
             (behavior == SgOmpClause::e_omp_defaultmap_behavior_default &&
              isCopiedIntoTarget(type))))
          copies.push_back(variable);
      });
  auto is_shared = [&](SgInitializedName *variable) {
    if (isInClauseVariableList(variable, nested, V_SgOmpSharedClause))
      return true;
    return !isInClauseVariableList(variable, nested, own_variable_clauses) &&
           implicitDataSharingClause(nested, variable) == V_SgOmpSharedClause;
  };
  copies.erase(std::remove_if(copies.begin(), copies.end(),
                              [&](SgInitializedName *variable) {
                                return !is_shared(variable) ||
                                       !mayChange(nested->get_body(), variable);
                              }),
               copies.end());
  return copies;
}

// Many programs nest the constructs that one kernel implements:
//   #pragma omp target
//   #pragma omp teams distribute parallel for
//   for (...)
// Combine them if a construct is the whole region of the one around it.
static void combineTargetDirectives(SgSourceFile *file) {
  for (SgOmpClauseBodyStatement *target :
       collectDirectives(file, target_directives)) {
    // Variables that a nested construct updates, but not for the host
    std::vector<SgInitializedName *> local_results;
    // Copies in the target region that the threads of a nested construct share
    // and can change
    std::vector<SgInitializedName *> shared_copies;
    // Those of both that have no value at the beginning
    std::set<SgInitializedName *> private_copies;
    while (true) {
      SgStatement *region = target->get_body();
      while (SgBasicBlock *block = isSgBasicBlock(region)) {
        if (block->get_statements().size() != 1)
          break;
        region = block->get_statements().front();
      }
      SgOmpClauseBodyStatement *nested = isSgOmpClauseBodyStatement(region);
      const unsigned outer = leafConstructs(target);
      const unsigned inner = nested != nullptr ? leafConstructs(nested) : 0;
      // The outermost construct of the nested directive follows the innermost
      // one of the target directive.
      if (inner == 0 || (inner & (~inner + 1)) <= outer)
        break;

      std::vector<SgInitializedName *> changed_copies;
      if ((inner & (kTeams | kParallel)) != 0)
        changed_copies = findChangedCopies(target, nested);
      // There is no object for each team.
      const VariantVector copies =
          toVariantVector({V_SgOmpPrivateClause, V_SgOmpFirstprivateClause});
      if (outer != kTarget &&
          std::any_of(changed_copies.begin(), changed_copies.end(),
                      [&](SgInitializedName *variable) {
                        return isInClauseVariableList(variable, target, copies);
                      }))
        break;
      SgOmpClauseBodyStatement *combined = buildTargetDirective(outer | inner);
      if (combined == nullptr)
        break;

      for (SgInitializedName *variable : changed_copies) {
        if (isInClauseVariableList(variable, target, V_SgOmpPrivateClause))
          private_copies.insert(variable);
        for (VariantT kind : {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause})
          removeClauseVariable(target, kind, variable);
        shared_copies.push_back(variable);
      }

      if ((inner & kParallel) != 0) {
        nameConstructOfIfClause(target, SgOmpClause::e_omp_if_target);
        nameConstructOfIfClause(nested, SgOmpClause::e_omp_if_parallel);
      }
      // The barrier at the end of the loop is the one of the parallel region.
      removeClause(nested, V_SgOmpNowaitClause);
      const VariantVector results =
          toVariantVector({V_SgOmpReductionClause, V_SgOmpLastprivateClause,
                           V_SgOmpLinearClause});
      for (SgInitializedName *variable :
           collectClauseVariables(nested, results)) {
        if (!isInClauseVariableList(variable, target, V_SgOmpReductionClause) &&
            (std::find(shared_copies.begin(), shared_copies.end(), variable) !=
                 shared_copies.end() ||
             isInClauseVariableList(variable, target, V_SgOmpPrivateClause) ||
             isInClauseVariableList(variable, target,
                                    V_SgOmpFirstprivateClause) ||
             !isMappedBack(target, variable))) {
          if (std::find(local_results.begin(), local_results.end(), variable) ==
              local_results.end())
            local_results.push_back(variable);
          if (isInClauseVariableList(variable, target, V_SgOmpPrivateClause))
            private_copies.insert(variable);
        }
      }
      // The clauses of the inner construct decide about its variables.
      for (SgInitializedName *variable :
           collectClauseVariables(nested, own_variable_clauses)) {
        for (VariantT kind : {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause,
                              V_SgOmpSharedClause, V_SgOmpReductionClause})
          removeClauseVariable(target, kind, variable);
        shared_copies.erase(
            std::remove(shared_copies.begin(), shared_copies.end(), variable),
            shared_copies.end());
      }

      initializeDirective(combined, takeBody(nested), target);
      moveClauses(target, combined);
      moveClauses(nested, combined);
      SageInterface::movePreprocessingInfo(nested, target);
      replaceStatement(target, combined, true);
      retireConsumedOmpDirective(target);
      target = combined;
    }

    if (local_results.empty() && shared_copies.empty())
      continue;
    SgBasicBlock *block = replaceByBlock(target);
    for (SgInitializedName *variable : local_results)
      copyForTarget(target, block, variable,
                    private_copies.count(variable) == 0);
    ImplicitMapClauses map_clauses;
    for (SgInitializedName *variable : shared_copies) {
      const bool has_value = private_copies.count(variable) == 0;
      map_clauses.addItem(
          target,
          buildVarRefExp(copyForTarget(target, block, variable, has_value)),
          has_value ? SgOmpClause::e_omp_map_to : SgOmpClause::e_omp_map_alloc);
    }
  }
}

// The host only runs the one team that lowerTargetConditions creates.
static void requireTeamsInTargetRegions(SgSourceFile *file) {
  for (SgOmpClauseBodyStatement *teams : collectDirectives(
           file, {V_SgOmpTeamsStatement, V_SgOmpTeamsDistributeStatement,
                  V_SgOmpTeamsDistributeParallelForStatement})) {
    SgStatement *region = teams;
    while (region != nullptr && (leafConstructs(region) & kTarget) == 0)
      region = SageInterface::getEnclosingNode<SgOmpExecStatement>(region);
    if (region == nullptr)
      failUnsupportedClause(teams,
                            "a teams construct outside of a target region");
  }
}

// Turn a target region into code for the host. It has one team, and one thread
// if its condition does not hold for a parallel construct either:
//   #pragma omp parallel for num_threads(1) ...
// A region without a parallel construct becomes a teams region.
static void buildHostVersion(SgOmpClauseBodyStatement *target,
                             const SgOmpClauseBodyStatement *source,
                             bool is_parallel) {
  const bool is_loop = (leafConstructs(target) & (kDistribute | kFor)) != 0;
  const bool has_threads = (leafConstructs(target) & kParallel) != 0;
  if (has_threads && !is_parallel) {
    removeClause(target, V_SgOmpNumThreadsClause);
    SgOmpNumThreadsClause *threads = new SgOmpNumThreadsClause(buildIntVal(1));
    threads->get_expression()->set_parent(threads);
    setOneSourcePositionForTransformation(threads);
    addGeneratedOmpClause(target, threads);
  }
  SgOmpClauseBodyStatement *region = nullptr;
  if (has_threads)
    region =
        new SgOmpParallelStatement(nullptr, nullptr, new SgOmpClauseList());
  else
    region = new SgOmpTeamsStatement(nullptr, nullptr, new SgOmpClauseList());
  SgOmpForStatement *loop =
      is_loop ? new SgOmpForStatement(nullptr, nullptr, new SgOmpClauseList())
              : nullptr;
  SgStatement *body = takeBody(target);
  if (loop != nullptr) {
    initializeDirective(loop, body, source);
    body = buildBasicBlock(loop);
    // The loop reads or updates these variables of the region.
    for (SgInitializedName *variable : collectClauseVariables(
             target,
             toVariantVector({V_SgOmpFirstprivateClause, V_SgOmpReductionClause,
                              V_SgOmpLastprivateClause, V_SgOmpLinearClause})))
      addClauseVariable(variable, target, V_SgOmpSharedClause);
  }
  initializeDirective(region, body, source);
  for (SgOmpClause *clause :
       SgOmpClausePtrList(getOmpClauseList(target)->get_clauses())) {
    SgOmpClauseBodyStatement *owner = nullptr;
    switch (clause->variantT()) {
    case V_SgOmpPrivateClause:
    case V_SgOmpFirstprivateClause:
    case V_SgOmpLastprivateClause:
    case V_SgOmpLinearClause:
    case V_SgOmpReductionClause:
    case V_SgOmpCollapseClause:
    case V_SgOmpScheduleClause:
    case V_SgOmpOrderClause:
      owner = region;
      if (loop != nullptr)
        owner = loop;
      break;
    case V_SgOmpNumThreadsClause:
    case V_SgOmpIfClause:
    case V_SgOmpProcBindClause:
    case V_SgOmpDefaultClause:
    case V_SgOmpSharedClause:
      owner = region;
      break;
    default:
      // The others are about devices and teams.
      continue;
    }
    getOmpClauseList(target)->remove_clause(clause);
    getOmpClauseList(owner)->append_clause(clause);
  }
  replaceStatement(target, region);
  retireConsumedOmpDirective(target);
}

// Choose between two versions of a target region that has a condition:
//   if (condition)
//     #pragma omp target ...
//   else
//     <version for the host>
static void lowerTargetConditions(SgSourceFile *file) {
  // The directives for the host, the ones for the device, and whether a team of
  // threads runs the version for the host
  std::map<SgOmpClauseBodyStatement *,
           std::pair<SgOmpClauseBodyStatement *, bool>>
      host_versions;
  for (SgOmpClauseBodyStatement *target :
       collectDirectives(file, target_directives)) {
    SgExpression *condition = nullptr;
    bool is_parallel = (leafConstructs(target) & kParallel) != 0;
    for (SgOmpClause *clause : getClause(target, V_SgOmpIfClause)) {
      SgOmpIfClause *if_clause = isSgOmpIfClause(clause);
      if (if_clause->get_modifier() == SgOmpClause::e_omp_if_parallel)
        continue;
      condition = copyExpression(if_clause->get_expression());
      is_parallel = is_parallel &&
                    if_clause->get_modifier() == SgOmpClause::e_omp_if_target;
      removeOmpClause(target, clause);
      SageInterface::discardAST(clause);
    }
    if (condition == nullptr)
      continue;
    waitForDependences(target);
    removeClause(target, V_SgOmpDependClause);
    for (SgNode *node :
         NodeQuery::querySubTree(target->get_body(), V_SgOmpExecStatement))
      preserveSourceContext(isSgOmpExecStatement(node));
    SgOmpClauseBodyStatement *host =
        isSgOmpClauseBodyStatement(copyStatement(target));
    SgBasicBlock *device_block = buildBasicBlock();
    SgIfStmt *choice = buildIfStmt(buildExprStatement(condition), device_block,
                                   buildBasicBlock(host));
    replaceStatement(target, choice, true);
    appendStatement(target, device_block);
    host_versions[host] = {target, is_parallel};
  }

  // A target region has its own copies of these variables.
  auto add_copies = [&](SgOmpClauseBodyStatement *target,
                        SgVariableSymbol *symbol) {
    SgType *type = symbol->get_type()->stripType(SgType::STRIP_MODIFIER_TYPE |
                                                 SgType::STRIP_TYPEDEF_TYPE |
                                                 SgType::STRIP_REFERENCE_TYPE);
    const auto behavior = defaultmapBehavior(target, type);
    if (host_versions.count(target) != 0 &&
        (behavior == SgOmpClause::e_omp_defaultmap_behavior_firstprivate ||
         (behavior == SgOmpClause::e_omp_defaultmap_behavior_default &&
          isCopiedIntoTarget(type))))
      addClauseVariable(symbol->get_declaration(), target,
                        V_SgOmpFirstprivateClause);
  };
  visitImplicitVariables(file, target_directives,
                         {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause,
                          V_SgOmpReductionClause, V_SgOmpLastprivateClause,
                          V_SgOmpLinearClause, V_SgOmpMapClause},
                         add_copies);
  for (const auto &[host, version] : host_versions)
    buildHostVersion(host, version.first, version.second);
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
        isCopiedIntoTarget(type) || isConstant(variable)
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
              buildIntVal(0),
              SageInterface::isIntegralConstantExpression(array_length)
                  ? copyExpression(array_length)
                  : buildNullExpression(
                        SgNullExpression::e_null_expression_syntactic_absence),
              buildIntVal(1)),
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
void createOmpStatementTree(const std::vector<SgNode *> &directives) {
  std::vector<SgNode *> node_list;
  for (SgNode *node : directives)
    if (isSgOmpExecStatement(node) != nullptr &&
        !isOmpContextSelectorMetadataDirective(node))
      node_list.push_back(node);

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

// The parts of a combined directive that become functions have their own nodes
// already.
static void useConstantValues(SgSourceFile *file) {
  std::vector<SgStatement *> regions;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgOmpExecStatement))
    if ((leafConstructs(node) & (kTarget | kTeams | kParallel)) != 0 ||
        isSgOmpTaskStatement(node) != nullptr ||
        isSgOmpTaskloopStatement(node) != nullptr)
      regions.push_back(isSgStatement(node));
  Outliner::useConstantValues(regions);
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

  if (!file->get_openmp_analyzing())
    lowerUtilityDirectives(file);

  requireTeamsInTargetRegions(file);

  nameClauseMembers(file);

  for (SgOmpClauseBodyStatement *directive : collectDirectives(
           file,
           {V_SgOmpParallelMaskedStatement, V_SgOmpParallelMasterStatement,
            V_SgOmpForSimdStatement, V_SgOmpTaskloopSimdStatement,
            V_SgOmpMasterTaskloopStatement, V_SgOmpMasterTaskloopSimdStatement,
            V_SgOmpMaskedTaskloopStatement, V_SgOmpMaskedTaskloopSimdStatement,
            V_SgOmpParallelMasterTaskloopStatement,
            V_SgOmpParallelMasterTaskloopSimdStatement}))
    if (!hasAuxiliaryOwner(directive))
      separateConstructs(directive);

  useConstantValues(file);

  combineTargetDirectives(file);

  lowerTargetConditions(file);

  for (SgOmpClauseBodyStatement *target :
       collectDirectives(file, target_directives))
    flattenVariableArrays(target);

  normalizeAssociatedLoops(file);

  transformAssociatedLoops(file);

  for (SgOmpClauseBodyStatement *taskloop :
       collectDirectives(file, {V_SgOmpTaskloopStatement}))
    if (!hasAuxiliaryOwner(taskloop))
      createLoopTasks(isSgOmpTaskloopStatement(taskloop));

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
  OmpSupport::createOmpStatementTree(
      NodeQuery::querySubTree(file, V_SgOmpExecStatement));
  // Normalize num_teams and num_threads in the target region.
  OmpSupport::normalizeOmpTargetOffloadingUnits(file);
}

} // namespace OmpSupport
