// tps (01/14/2010) : Switching from rose.h to sage3.
#include "ompSupport.h"

#include "sage3basic.h"

#include "sageBuilder.h"

#include <algorithm>

#include <iostream>

#include <sstream>

#include <string>

using namespace std;
using namespace SageInterface;
using namespace SageBuilder;

namespace OmpSupport {
omp_construct_enum cur_omp_directive;

// OmpSupport::toString()
string toString(omp_construct_enum omp_type) {
  string result;
  switch (omp_type) {
  /*
     case e_: result = ""; break;
     */
  // directives
  case e_unknown:
    result = "unknown";
    break;
  case e_parallel:
    result = "parallel";
    break;
  case e_for:
    result = "for";
    break;
  case e_for_simd:
    result = "for simd";
    break;
  case e_sections:
    result = "sections";
    break;
  case e_section:
    result = "section";
    break;
  case e_single:
    result = "single";
    break;

  case e_master:
    result = "master";
    break;
  case e_critical:
    result = "critical";
    break;
  case e_barrier:
    result = "barrier";
    break;
  case e_atomic:
    result = "atomic";
    break;
  case e_flush:
    result = "flush";
    break;

  case e_threadprivate:
    result = "threadprivate";
    break;
  case e_parallel_for:
    result = "parallel for";
    break;
  case e_parallel_for_simd:
    result = "parallel for simd";
    break;
  case e_parallel_sections:
    result = "parallel sections";
    break;
  case e_task:
    result = "task";
    break;
  case e_taskwait:
    result = "taskwait";
    break;
  case e_ordered_directive:
    result = "ordered";
    break;

  case e_target:
    result = "target";
    break;
  case e_target_declare:
    result = "target declare";
    break;
  case e_target_data:
    result = "target data";
    break;
  case e_target_update:
    result = "target update";
    break;

  // clauses
  case e_default:
    result = "default";
    break;
  case e_shared:
    result = "shared";
    break;
  case e_private:
    result = "private";
    break;
  case e_firstprivate:
    result = "firstprivate";
    break;
  case e_lastprivate:
    result = "lastprivate";
    break;
  case e_copyin:
    result = "copyin";
    break;
  case e_copyprivate:
    result = "copyprivate";
    break;
  case e_proc_bind:
    result = "proc_bind";
    break;
  case e_atomic_clause:
    result = "atomic_clause";
    break; // TODO

  case e_if:
    result = "if";
    break;
  case e_num_threads:
    result = "num_threads";
    break;
  case e_nowait:
    result = "nowait";
    break;
  case e_ordered_clause:
    result = "ordered";
    break;
  case e_reduction:
    result = "reduction";
    break;
  case e_schedule:
    result = "schedule";
    break;
  case e_collapse:
    result = "collapse";
    break;
  case e_untied:
    result = "untied";
    break;
  case e_mergeable:
    result = "mergeable";
    break;

  case e_map:
    result = "map";
    break;
  case e_device:
    result = "device";
    break;

    // values
  case e_default_none:
    result = "none";
    break;
  case e_default_shared:
    result = "shared";
    break;
  case e_default_private:
    result = "private";
    break;
  case e_default_firstprivate:
    result = "firstprivate";
    break;

  case e_proc_bind_master:
    result = "master";
    break;
  case e_proc_bind_close:
    result = "close";
    break;
  case e_proc_bind_spread:
    result = "spread";
    break;

  case e_atomic_read:
    result = "read";
    break;
  case e_atomic_write:
    result = "write";
    break;
  case e_atomic_update:
    result = "update";
    break;
  case e_atomic_capture:
    result = "capture";
    break;

  case e_reduction_plus:
    result = "+";
    break;
  case e_reduction_minus:
    result = "-";
    break;
  case e_reduction_mul:
    result = "*";
    break;
  case e_reduction_bitand:
    result = "&";
    break;
  case e_reduction_bitor:
    result = "|";
    break;

  case e_reduction_bitxor:
    result = "^";
    break;
  case e_reduction_logand:
    result = "&&";
    break;
  case e_reduction_logor:
    result = "||";
    break;

  case e_reduction_min:
    result = "min";
    break;
  case e_reduction_max:
    result = "max";
    break;

  case e_schedule_none:
    result = "not-specified";
    break;
  case e_schedule_static:
    result = "static";
    break;
  case e_schedule_dynamic:
    result = "dynamic";
    break;
  case e_schedule_guided:
    result = "guided";
    break;
  case e_schedule_auto:
    result = "auto";
    break;
  case e_schedule_runtime:
    result = "runtime";
    break;

  case e_map_alloc:
    result = "alloc";
    break;
  case e_map_to:
    result = "to";
    break;
  case e_map_from:
    result = "from";
    break;
  case e_map_tofrom:
    result = "tofrom";
    break;

  case e_dist_data:
    result = "dist_data";
    break;
  case e_duplicate:
    result = "duplicate";
    break;
  case e_cyclic:
    result = "cyclic";
    break;
  case e_block:
    result = "block";
    break;

  case e_simd:
    result = "simd";
    break;
  case e_declare_simd:
    result = "declare simd";
    break;
  case e_safelen:
    result = "safelen";
    break;
  case e_simdlen:
    result = "simdlen";
    break;
  case e_linear:
    result = "linear";
    break;
  case e_uniform:
    result = "uniform";
    break;
  case e_aligned:
    result = "aligned";
    break;

  case e_begin:
    result = "begin";
    break;
  case e_end:
    result = "end";
    break;

  case e_inbranch:
    result = "inbranch";
    break;
  case e_notinbranch:
    result = "notinbranch";
    break;

  case e_depend:
    result = "depend";
    break;
  case e_depend_in:
    result = "int";
    break;
  case e_depend_out:
    result = "out";
    break;
  case e_depend_inout:
    result = "inout";
    break;

  case e_final:
    result = "final";
    break;
  case e_priority:
    result = "priority";
    break;

  case e_allocate:
    result = "allocate";
    break;

  case e_not_omp:
    result = "not_omp";
    break;
  default: {
    cerr << "OmpSupport::toString(): unrecognized enumerate value:" << omp_type
         << endl;
    ROSE_ABORT();
  }
  }
  return result;
}
bool isDirective(omp_construct_enum omp_type) {
  bool result = false;
  switch (omp_type) { // 16 directives as OpenMP 3.0
  case e_parallel:
  case e_for:
  case e_for_simd:
  case e_sections:
  case e_section:
  case e_single:

  case e_master:
  case e_critical:
  case e_barrier:
  case e_atomic:
  case e_flush:

  case e_threadprivate:
  case e_parallel_for:
  case e_parallel_for_simd:
  case e_parallel_sections:
  case e_task:
  case e_taskwait:

  case e_ordered_directive:

  // Experimental OpenMP Accelerator directives
  case e_target:
  case e_target_declare:
  case e_target_data:
  case e_target_update: // TODO more later
  case e_simd:
  case e_declare_simd:

    result = true;
    break;
  default:
    result = false;
    break;
  }
  return result;
}

//! Check if an OpenMP directive has a structured body
bool isDirectiveWithBody(omp_construct_enum omp_type) {
  bool result = false;
  ROSE_ASSERT(isDirective(omp_type));
  switch (omp_type) { // 16 directives as OpenMP 3.0
  case e_parallel:
  case e_for:
  case e_for_simd:
  case e_sections:
  case e_section:
  case e_single:

  case e_target:
  case e_target_data:

  case e_master:
  case e_critical:
  case e_barrier:
  case e_atomic:
    //    case e_flush:

    //      case e_threadprivate:
  case e_parallel_for:
  case e_parallel_for_simd:
  case e_parallel_sections:
  case e_task:
    //      case e_taskwait:

  case e_ordered_directive:

  case e_simd:

    result = true;
    break;
  default:
    result = false;
    break;
  }
  return result;
}

bool isClause(omp_construct_enum clause_type) {
  bool result = false;

  switch (clause_type) { // total 15 possible clauses as OpenMP 3.0
  case e_default:
  case e_shared:
  case e_private:
  case e_firstprivate:
  case e_lastprivate:

  case e_copyin:
  case e_copyprivate:
  case e_if:
  case e_num_threads:
  case e_nowait:

  case e_ordered_clause:
  case e_reduction:

  case e_schedule:
  case e_collapse:
  case e_untied:
  case e_mergeable:

  case e_proc_bind:
  case e_atomic_clause:

    // experimental accelerator clauses
  case e_map:
  case e_dist_data:
  case e_device:
    // experimental ones for SPMD begin/end
  case e_begin:
  case e_end:

  case e_safelen:
  case e_simdlen:
  case e_linear:
  case e_uniform:
  case e_aligned:

  case e_final:
  case e_priority:
  case e_inbranch:
  case e_notinbranch:

  case e_depend:
  // OpenMP 5.0 new clause
  case e_allocate:
    result = true;
    break;
  default:
    result = false;
    break;
  }
  return result;
}

bool isReductionOperator(omp_construct_enum omp_type) {
  bool result = false;
  switch (omp_type) {
  case e_reduction_plus:
  case e_reduction_minus:
  case e_reduction_mul:
  case e_reduction_bitand:
  case e_reduction_bitor:

  case e_reduction_bitxor:
  case e_reduction_logand:
  case e_reduction_logor:
  case e_reduction_min: //?
  case e_reduction_max:
    result = true;
    break;
  default:
    result = false;
    break;
  }
  return result;
}

bool isDependenceType(omp_construct_enum omp_type) {
  bool result = false;
  switch (omp_type) {
  case e_depend_in:
  case e_depend_out:
  case e_depend_inout:
    result = true;
    break;
  default:
    result = false;
    break;
  }
  return result;
}

SgOmpClauseList *getOmpClauseList(SgStatement *node) {
  SgOmpClauseList *list = NULL;
  if (SgOmpClauseStatement *stmt = isSgOmpClauseStatement(node)) {
    list = stmt->get_clause_list();
  } else if (SgOmpClauseBodyStatement *stmt =
                 isSgOmpClauseBodyStatement(node)) {
    list = stmt->get_clause_list();
  } else if (SgOmpGroupprivateStatement *stmt =
                 isSgOmpGroupprivateStatement(node)) {
    list = stmt->get_clause_list();
  }
  if (list == NULL || list->get_parent() != node) {
    fprintf(stderr,
            "REX_AST_INVARIANT[openmp-clause-list]: statement=%p type=%s has "
            "no valid structural clause-list owner\n",
            static_cast<void *>(node),
            node != NULL ? node->class_name().c_str() : "<null>");
    ROSE_ABORT();
  }
  return list;
}

SgStatement *getVariant(SgOmpClause *clause) {
  if (auto *when = isSgOmpWhenClause(clause))
    return when->get_variant_directive();
  if (auto *otherwise = isSgOmpOtherwiseClause(clause))
    return otherwise->get_variant_directive();
  // The old name of the otherwise clause
  auto *otherwise = isSgOmpDefaultClause(clause);
  ROSE_ASSERT(otherwise != nullptr);
  return otherwise->get_variant_directive();
}

SgOmpBodyStatement *findRegionOwner(SgStatement *variant) {
  auto *directive = isSgOmpBodyStatement(variant);
  // The parts of a combined directive are nested.
  while (directive != nullptr && directive->get_body() != nullptr)
    directive = isSgOmpBodyStatement(directive->get_body());
  return directive;
}

bool hasRegion(SgOmpMetadirectiveStatement *directive) {
  const SgOmpClausePtrList &clauses =
      getOmpClauseList(directive)->get_clauses();
  return std::any_of(clauses.begin(), clauses.end(), [](SgOmpClause *clause) {
    return findRegionOwner(getVariant(clause)) != nullptr;
  });
}

void addOmpClause(SgStatement *node, SgOmpClause *clause) {
  if (node == NULL || clause == NULL) {
    fprintf(stderr,
            "REX_AST_INVARIANT[openmp-clause-list]: cannot attach clause=%p "
            "to statement=%p\n",
            static_cast<void *>(clause), static_cast<void *>(node));
    ROSE_ABORT();
  }

  const auto append_direct_clause = [node,
                                     clause](SgOmpClausePtrList &clauses) {
    if (clause->get_parent() != NULL ||
        std::find(clauses.begin(), clauses.end(), clause) != clauses.end()) {
      fprintf(stderr,
              "REX_AST_INVARIANT[openmp-clause-list]: statement=%p "
              "type=%s cannot attach an already-owned or duplicate "
              "clause=%p\n",
              static_cast<void *>(node), node->class_name().c_str(),
              static_cast<void *>(clause));
      ROSE_ABORT();
    }
    clauses.push_back(clause);
    clause->set_parent(node);
  };

  if (isSgOmpClauseStatement(node) || isSgOmpClauseBodyStatement(node) ||
      isSgOmpGroupprivateStatement(node)) {
    getOmpClauseList(node)->append_clause(clause);
  } else if (isSgOmpDeclareSimdStatement(node)) {
    append_direct_clause(((SgOmpDeclareSimdStatement *)node)->get_clauses());
  } else if (isSgOmpRequiresStatement(node)) {
    append_direct_clause(((SgOmpRequiresStatement *)node)->get_clauses());
  } else if (isSgOmpTaskwaitStatement(node)) {
    append_direct_clause(((SgOmpTaskwaitStatement *)node)->get_clauses());
  } else if (isSgOmpDeclareVariantStatement(node)) {
    append_direct_clause(((SgOmpDeclareVariantStatement *)node)->get_clauses());
  } else if (isSgOmpBeginDeclareVariantStatement(node)) {
    append_direct_clause(
        ((SgOmpBeginDeclareVariantStatement *)node)->get_clauses());
  } else if (isSgOmpDeclareMapperStatement(node)) {
    append_direct_clause(((SgOmpDeclareMapperStatement *)node)->get_clauses());
  } else if (isSgOmpDeclareTargetStatement(node)) {
    append_direct_clause(((SgOmpDeclareTargetStatement *)node)->get_clauses());
  } else if (isSgOmpAssumesStatement(node)) {
    append_direct_clause(((SgOmpAssumesStatement *)node)->get_clauses());
  } else if (isSgOmpBeginAssumesStatement(node)) {
    append_direct_clause(((SgOmpBeginAssumesStatement *)node)->get_clauses());
  } else {
    fprintf(stderr,
            "REX_AST_INVARIANT[openmp-clause-list]: statement=%p type=%s "
            "cannot own OpenMP clauses\n",
            static_cast<void *>(node),
            node != NULL ? node->class_name().c_str() : "<null>");
    ROSE_ABORT();
  }
}

// Return the combined directive that a statement is the outer or inner part of.
static SgOmpBodyStatement *getCombinedDirective(SgStatement *node) {
  SgOmpBodyStatement *part = isSgOmpBodyStatement(node);
  if (part == nullptr || part->get_source_form_is_combined())
    return part;
  SgOmpBodyStatement *parent = isSgOmpBodyStatement(part->get_parent());
  return parent != nullptr && parent->get_source_form_is_combined() &&
                 parent->get_body() == part
             ? parent
             : nullptr;
}

bool isDeclarativeDirective(const SgNode *node) {
  ROSE_ASSERT(node != nullptr);
  switch (node->variantT()) {
  case V_SgOmpThreadprivateStatement:
  case V_SgOmpGroupprivateStatement:
  case V_SgOmpRequiresStatement:
  case V_SgOmpDeclareSimdStatement:
  case V_SgOmpDeclareMapperStatement:
  case V_SgOmpDeclareVariantStatement:
  case V_SgOmpBeginDeclareVariantStatement:
  case V_SgOmpEndDeclareVariantStatement:
  case V_SgOmpDeclareTargetStatement:
  case V_SgOmpBeginDeclareTargetStatement:
  case V_SgOmpEndDeclareTargetStatement:
  case V_SgOmpAssumesStatement:
  case V_SgOmpBeginAssumesStatement:
  case V_SgOmpEndAssumesStatement:
  case V_SgAccRoutineStatement:
    return true;
  default:
    return false;
  }
}

bool isThreadLocal(const SgInitializedName *variable) {
  ROSE_ASSERT(variable != nullptr);
  const auto *declaration =
      isSgVariableDeclaration(variable->get_declaration());
  return declaration != nullptr && (declaration->get_is_thread_local() ||
                                    declaration->get_declarationModifier()
                                        .get_storageModifier()
                                        .get_thread_local_storage());
}

void addGeneratedOmpClause(SgStatement *node, SgOmpClause *clause) {
  if (node == NULL || clause == NULL || clause->get_parent() != NULL) {
    fprintf(stderr,
            "REX_AST_INVARIANT[generated-openmp-clause]: generated clause=%p "
            "must be detached before attaching to statement=%p\n",
            static_cast<void *>(clause), static_cast<void *>(node));
    ROSE_ABORT();
  }

  SgOmpBodyStatement *combined_outer = getCombinedDirective(node);
  if (combined_outer == NULL) {
    if (clause->get_combined_source_order().has_value()) {
      fprintf(stderr,
              "REX_AST_INVARIANT[generated-openmp-clause]: non-combined "
              "generated clause already owns combined source provenance\n");
      ROSE_ABORT();
    }
    addOmpClause(node, clause);
    return;
  }

  SgOmpClauseBodyStatement *outer_clause_owner =
      isSgOmpClauseBodyStatement(combined_outer);
  SgOmpClauseBodyStatement *inner_clause_owner =
      isSgOmpClauseBodyStatement(combined_outer->get_body());
  if (isSgOmpParallelStatement(combined_outer) == NULL ||
      outer_clause_owner == NULL || inner_clause_owner == NULL ||
      inner_clause_owner->get_parent() != combined_outer) {
    fprintf(stderr,
            "REX_AST_INVARIANT[generated-openmp-clause]: combined directive "
            "has no exact outer-parallel/inner-component shape\n");
    ROSE_ABORT();
  }

  std::vector<SgOmpClause *> existing;
  const auto collect = [&existing](SgOmpClauseBodyStatement *statement) {
    SgOmpClauseList *list = getOmpClauseList(statement);
    for (SgOmpClause *existing_clause : list->get_clauses()) {
      if (existing_clause == NULL || existing_clause->get_parent() != list) {
        fprintf(stderr, "REX_AST_INVARIANT[generated-openmp-clause]: combined "
                        "component contains a null or misowned clause\n");
        ROSE_ABORT();
      }
      existing.push_back(existing_clause);
    }
  };
  collect(outer_clause_owner);
  collect(inner_clause_owner);

  std::vector<bool> seen(existing.size(), false);
  for (SgOmpClause *existing_clause : existing) {
    const std::optional<std::size_t> &source_order =
        existing_clause->get_combined_source_order();
    if (!source_order.has_value() || *source_order >= existing.size() ||
        seen[*source_order]) {
      fprintf(stderr,
              "REX_AST_INVARIANT[generated-openmp-clause]: existing combined "
              "clause provenance is not unique and contiguous\n");
      ROSE_ABORT();
    }
    seen[*source_order] = true;
  }

  if (clause->get_combined_source_order().has_value()) {
    fprintf(stderr,
            "REX_AST_INVARIANT[generated-openmp-clause]: new generated clause "
            "already owns combined source provenance\n");
    ROSE_ABORT();
  }
  clause->initialize_combined_source_order(existing.size());
  addOmpClause(node, clause);
}

void removeOmpClause(SgStatement *node, SgOmpClause *clause) {
  getOmpClauseList(node)->remove_clause(clause);
  if (!clause->get_combined_source_order().has_value())
    return;
  // The other part of the directive may have been lowered already.
  SgOmpBodyStatement *directive = getCombinedDirective(node);
  if (directive == nullptr)
    return;
  for (SgStatement *part : {isSgStatement(directive), directive->get_body()})
    for (SgOmpClause *other : getOmpClauseList(part)->get_clauses())
      other->closeCombinedSourceOrder(*clause->get_combined_source_order());
}

} // end namespace OmpSupport
