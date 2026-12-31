// Combined and composite directives

#include "sage3basic.h"

#include "omp_lowering.h"
#include "sageBuilder.h"

#include <algorithm>
#include <map>
#include <vector>

namespace {

using namespace OmpSupport;
using namespace SageBuilder;
using namespace SageInterface;

struct DirectiveKind {
  unsigned constructs;
  SgOmpClauseBodyStatement *(*build)();
};

template <class Directive>
std::pair<const VariantT, DirectiveKind> describe(unsigned constructs) {
  return {static_cast<VariantT>(Directive::static_variant),
          {constructs, []() -> SgOmpClauseBodyStatement * {
             return new Directive(nullptr, nullptr, new SgOmpClauseList());
           }}};
}

const std::map<VariantT, DirectiveKind> &directiveKinds() {
  constexpr unsigned kThreadLoop = kParallel | kFor;
  constexpr unsigned kTeamLoop = kDistribute | kThreadLoop;
  static const std::map<VariantT, DirectiveKind> kinds = {
      describe<SgOmpTargetStatement>(kTarget),
      describe<SgOmpTargetSimdStatement>(kTarget | kSimd),
      describe<SgOmpTargetParallelStatement>(kTarget | kParallel),
      describe<SgOmpTargetParallelForStatement>(kTarget | kThreadLoop),
      describe<SgOmpTargetParallelForSimdStatement>(kTarget | kThreadLoop |
                                                    kSimd),
      describe<SgOmpTargetParallelLoopStatement>(kTarget | kParallel | kLoop),
      describe<SgOmpTargetTeamsStatement>(kTarget | kTeams),
      describe<SgOmpTargetTeamsLoopStatement>(kTarget | kTeams | kLoop),
      describe<SgOmpTargetTeamsDistributeStatement>(kTarget | kTeams |
                                                    kDistribute),
      describe<SgOmpTargetTeamsDistributeSimdStatement>(kTarget | kTeams |
                                                        kDistribute | kSimd),
      describe<SgOmpTargetTeamsDistributeParallelForStatement>(
          kTarget | kTeams | kTeamLoop),
      describe<SgOmpTargetTeamsDistributeParallelForSimdStatement>(
          kTarget | kTeams | kTeamLoop | kSimd),
      describe<SgOmpTeamsStatement>(kTeams),
      describe<SgOmpTeamsLoopStatement>(kTeams | kLoop),
      describe<SgOmpTeamsDistributeStatement>(kTeams | kDistribute),
      describe<SgOmpTeamsDistributeSimdStatement>(kTeams | kDistribute | kSimd),
      describe<SgOmpTeamsDistributeParallelForStatement>(kTeams | kTeamLoop),
      describe<SgOmpTeamsDistributeParallelForSimdStatement>(kTeams |
                                                             kTeamLoop | kSimd),
      describe<SgOmpDistributeStatement>(kDistribute),
      describe<SgOmpDistributeSimdStatement>(kDistribute | kSimd),
      describe<SgOmpDistributeParallelForStatement>(kTeamLoop),
      describe<SgOmpDistributeParallelForSimdStatement>(kTeamLoop | kSimd),
      describe<SgOmpParallelStatement>(kParallel),
      describe<SgOmpParallelLoopStatement>(kParallel | kLoop),
      describe<SgOmpParallelMaskedStatement>(kParallel | kMasked),
      describe<SgOmpParallelMasterStatement>(kParallel | kMasked),
      describe<SgOmpParallelMasterTaskloopStatement>(kParallel | kMasked |
                                                     kTaskloop),
      describe<SgOmpParallelMasterTaskloopSimdStatement>(kParallel | kMasked |
                                                         kTaskloop | kSimd),
      describe<SgOmpForStatement>(kFor),
      describe<SgOmpForSimdStatement>(kFor | kSimd),
      describe<SgOmpMaskedStatement>(kMasked),
      describe<SgOmpMaskedTaskloopStatement>(kMasked | kTaskloop),
      describe<SgOmpMaskedTaskloopSimdStatement>(kMasked | kTaskloop | kSimd),
      describe<SgOmpMasterTaskloopStatement>(kMasked | kTaskloop),
      describe<SgOmpMasterTaskloopSimdStatement>(kMasked | kTaskloop | kSimd),
      describe<SgOmpTaskloopStatement>(kTaskloop),
      describe<SgOmpTaskloopSimdStatement>(kTaskloop | kSimd),
      describe<SgOmpSimdStatement>(kSimd),
      describe<SgOmpLoopStatement>(kLoop)};
  return kinds;
}

struct Part {
  unsigned constructs;
  SgOmpClauseBodyStatement *directive;
};

// The constructs that can have a clause. It belongs to the innermost one, or to
// several.
unsigned constructsWithClause(const SgOmpClause *clause) {
  switch (clause->variantT()) {
  case V_SgOmpDependClause:
  case V_SgOmpDefaultmapClause:
  case V_SgOmpDeviceClause:
  case V_SgOmpHasDeviceAddrClause:
  case V_SgOmpIsDevicePtrClause:
  case V_SgOmpMapClause:
  case V_SgOmpUsesAllocatorsClause:
    return kTarget;
  case V_SgOmpNumTeamsClause:
    return kTeams;
  case V_SgOmpThreadLimitClause:
    return kTarget | kTeams;
  case V_SgOmpDistScheduleClause:
    return kDistribute;
  case V_SgOmpCopyinClause:
  case V_SgOmpNumThreadsClause:
  case V_SgOmpProcBindClause:
    return kParallel;
  case V_SgOmpFilterClause:
    return kMasked;
  case V_SgOmpOrderedClause:
  case V_SgOmpScheduleClause:
    return kFor;
  case V_SgOmpNowaitClause:
    return kTarget | kFor;
  case V_SgOmpAlignedClause:
  case V_SgOmpNontemporalClause:
  case V_SgOmpSafelenClause:
  case V_SgOmpSimdlenClause:
    return kSimd;
  case V_SgOmpLinearClause:
    return kFor | kTaskloop | kSimd | kLoop;
  case V_SgOmpDefaultClause:
  case V_SgOmpSharedClause:
    return kTeams | kParallel | kTaskloop;
  case V_SgOmpFirstprivateClause:
    return ~(kMasked | kSimd | kLoop);
  case V_SgOmpLastprivateClause:
    return kDistribute | kFor | kTaskloop | kSimd | kLoop;
  case V_SgOmpReductionClause:
    // The teams of a loop construct can have copies, too.
    return kTeams | kDistribute | kParallel | kFor | kTaskloop | kSimd | kLoop;
  case V_SgOmpIfClause:
    switch (isSgOmpIfClause(clause)->get_modifier()) {
    case SgOmpClause::e_omp_if_target:
      return kTarget;
    case SgOmpClause::e_omp_if_teams:
      return kTeams;
    case SgOmpClause::e_omp_if_parallel:
      return kParallel;
    case SgOmpClause::e_omp_if_taskloop:
      return kTaskloop;
    case SgOmpClause::e_omp_if_simd:
      return kSimd;
    default:
      return kTarget | kTeams | kParallel | kTaskloop | kSimd;
    }
  case V_SgOmpBindClause:
    return 0;
  default:
    return ~kMasked;
  }
}

// The ones among these constructs that can have a clause
unsigned constructsWithClause(const SgOmpClause *clause, unsigned constructs) {
  constructs &= constructsWithClause(clause);
  // A distribute construct has a reduction only if no other construct does.
  if (isSgOmpReductionClause(clause) && constructs != kDistribute)
    constructs &= ~kDistribute;
  return constructs;
}

// Whether each of the constructs that can have the clause gets it, and not
// only the innermost one
unsigned constructsWithCopies(const SgOmpClause *clause) {
  switch (clause->variantT()) {
  case V_SgOmpIfClause:
    return ~0U;
  case V_SgOmpDefaultClause:
  case V_SgOmpSharedClause:
    return kTeams | kParallel;
  case V_SgOmpFirstprivateClause:
  case V_SgOmpLastprivateClause:
    return kDistribute;
  case V_SgOmpReductionClause:
    return kTeams;
  default:
    return 0;
  }
}

SgOmpClause *copyClause(SgOmpClause *clause) {
  SgTreeCopy copy;
  auto *result = isSgOmpClause(clause->copy(copy));
  ROSE_ASSERT(result != nullptr);
  return result;
}

// The innermost directive of the program around a statement
SgOmpExecStatement *getEnclosingDirective(SgStatement *statement) {
  return getEnclosingNode<SgOmpExecStatement>(statement);
}

unsigned innermostConstruct(unsigned constructs) {
  unsigned result = 0;
  for (; constructs != 0; constructs &= constructs - 1)
    result = constructs & (~constructs + 1);
  return result;
}

// The construct whose threads share the iterations of a loop construct, or
// kLoop if one thread runs all of them
unsigned findBinding(SgOmpClauseBodyStatement *loop) {
  const unsigned constructs = leafConstructs(loop);
  if ((constructs & (kTeams | kParallel)) != 0)
    return constructs & (kTeams | kParallel);
  for (SgOmpClause *clause : getClause(loop, V_SgOmpBindClause))
    switch (isSgOmpBindClause(clause)->get_binding()) {
    case SgOmpClause::e_omp_bind_binding_teams:
      return kTeams;
    case SgOmpClause::e_omp_bind_binding_parallel:
      return kParallel;
    default:
      return kLoop;
    }
  SgOmpExecStatement *region = getEnclosingDirective(loop);
  const unsigned binding =
      region != nullptr ? innermostConstruct(leafConstructs(region)) : 0;
  return binding == kTeams || binding == kParallel ? binding : kLoop;
}

bool containsParallelRegion(SgOmpClauseBodyStatement *directive) {
  for (SgNode *node : NodeQuery::querySubTree(directive->get_body(),
                                              V_SgOmpClauseBodyStatement)) {
    auto *nested = isSgOmpClauseBodyStatement(node);
    const unsigned constructs = leafConstructs(nested);
    if ((constructs & kParallel) != 0 ||
        ((constructs & kLoop) != 0 && findBinding(nested) == kParallel))
      return true;
  }
  return false;
}

// The constructs that implement a directive. The compiler of the generated
// program decides whether it vectorizes the loops of combined directives.
unsigned implementingConstructs(SgOmpClauseBodyStatement *directive) {
  unsigned constructs = leafConstructs(directive);
  if ((constructs & kLoop) != 0) {
    switch (findBinding(directive)) {
    case kTeams:
      constructs ^= kLoop | kDistribute;
      if (!containsParallelRegion(directive))
        constructs |= kParallel | kFor;
      break;
    case kParallel:
      constructs ^= kLoop | kFor;
      break;
    default:
      break;
    }
  }
  if (constructs != kSimd)
    return constructs & ~kSimd;
  return canUseVectors(directive) ? constructs : kLoop;
}

} // namespace

unsigned OmpSupport::leafConstructs(const SgNode *directive) {
  const auto kind = directiveKinds().find(directive->variantT());
  return kind != directiveKinds().end() ? kind->second.constructs : 0;
}

SgOmpClauseBodyStatement *OmpSupport::buildDirective(unsigned constructs) {
  for (const auto &kind : directiveKinds())
    if (kind.second.constructs == constructs)
      return kind.second.build();
  return nullptr;
}

void OmpSupport::separateClauses(
    SgOmpClauseBodyStatement *source,
    const std::vector<SgOmpClauseBodyStatement *> &parts) {
  unsigned remaining = 0;
  for (SgOmpClauseBodyStatement *part : parts)
    remaining |= leafConstructs(part);
  for (SgOmpClause *clause :
       SgOmpClausePtrList(getOmpClauseList(source)->get_clauses()))
    if (constructsWithClause(clause, remaining) == 0) {
      removeOmpClause(source, clause);
      discardAST(clause);
    }
  for (SgOmpClause *clause :
       SgOmpClausePtrList(getOmpClauseList(source)->get_clauses())) {
    const unsigned possible = constructsWithClause(clause, remaining);
    const unsigned copies = constructsWithCopies(clause);
    std::vector<SgOmpClauseBodyStatement *> owners;
    for (auto part = parts.rbegin(); part != parts.rend(); ++part) {
      const unsigned constructs = leafConstructs(*part) & possible;
      if (constructs != 0 && (owners.empty() || (constructs & copies) != 0))
        owners.push_back(*part);
    }
    // The outer constructs share the variables that the inner ones copy.
    if (auto *variables = isSgOmpVariablesClause(clause);
        variables != nullptr && !isSgOmpPrivateClause(clause) &&
        !isSgOmpSharedClause(clause) && !isSgOmpMapClause(clause))
      for (SgOmpClauseBodyStatement *part : parts) {
        if (part == owners.front())
          break;
        if ((leafConstructs(part) & (kTeams | kParallel)) == 0 ||
            std::find(owners.begin(), owners.end(), part) != owners.end())
          continue;
        for (SgInitializedName *variable :
             collectClauseVariables(source, clause->variantT()))
          addClauseVariable(variable, part, V_SgOmpSharedClause);
      }
    for (size_t i = 1; i < owners.size(); ++i) {
      SgOmpClause *copy = copyClause(clause);
      getOmpClauseList(owners[i])->append_clause(copy);
      copy->set_parent(getOmpClauseList(owners[i]));
    }
    getOmpClauseList(source)->remove_clause(clause);
    getOmpClauseList(owners.front())->append_clause(clause);
  }
}

// Replace a directive with others for these constructs, the outer ones first.
// Returns the outermost one.
static SgOmpClauseBodyStatement *
replaceDirective(SgOmpClauseBodyStatement *directive,
                 const std::vector<unsigned> &constructs) {
  std::vector<SgOmpClauseBodyStatement *> parts;
  for (unsigned part : constructs) {
    parts.push_back(buildDirective(part));
    ROSE_ASSERT(parts.back() != nullptr);
  }
  SgStatement *region = takeBody(directive);
  for (auto part = parts.rbegin(); part != parts.rend(); ++part) {
    initializeDirective(*part, region, directive);
    region = *part;
  }
  separateClauses(directive, parts);
  replaceStatement(directive, region, true);
  retireConsumedOmpDirective(directive);
  return parts.front();
}

void OmpSupport::chooseConstructs(SgSourceFile *file) {
  // The constructs that implement a loop construct could have more clauses.
  for (SgNode *node :
       NodeQuery::querySubTree(file, V_SgOmpClauseBodyStatement)) {
    auto *directive = isSgOmpClauseBodyStatement(node);
    const unsigned constructs = leafConstructs(directive);
    if ((constructs & kLoop) != 0 && constructs != kLoop &&
        (constructs & kTarget) == 0 &&
        !isOmpContextSelectorMetadataDirective(directive) &&
        !hasAuxiliaryOwner(directive))
      replaceDirective(directive, {constructs & ~kLoop, kLoop});
  }
  // What a loop construct means depends on the directives around it.
  std::vector<std::pair<SgOmpClauseBodyStatement *, unsigned>> replacements;
  for (SgNode *node :
       NodeQuery::querySubTree(file, V_SgOmpClauseBodyStatement)) {
    auto *directive = isSgOmpClauseBodyStatement(node);
    if (isOmpContextSelectorMetadataDirective(directive) ||
        hasAuxiliaryOwner(directive))
      continue;
    const unsigned constructs = implementingConstructs(directive);
    if (constructs != leafConstructs(directive))
      replacements.push_back({directive, constructs});
  }
  for (const auto &[directive, constructs] : replacements) {
    if (leafConstructs(directive) != (kTarget | kSimd)) {
      if (leafConstructs(directive) == kSimd)
        returnIndices(directive);
      replaceDirective(directive, {constructs});
      continue;
    }
    // One thread runs the loop. Its results are those of the target region.
    VariantVector clauses(V_SgOmpReductionClause);
    clauses.push_back(V_SgOmpLastprivateClause);
    const SgInitializedNamePtrList results =
        collectClauseVariables(directive, clauses);
    mapVariables(replaceDirective(directive, {kTarget, kLoop}), results);
  }
}

void OmpSupport::separateConstructs(SgSourceFile *file) {
  for (SgNode *node :
       NodeQuery::querySubTree(file, V_SgOmpClauseBodyStatement)) {
    auto *directive = isSgOmpClauseBodyStatement(node);
    const unsigned constructs = leafConstructs(directive);
    if (isOmpContextSelectorMetadataDirective(directive) ||
        hasAuxiliaryOwner(directive) || (constructs & kTarget) != 0)
      continue;
    // A team could read the variable after another one has set it.
    if ((constructs & kDistribute) != 0)
      for (SgInitializedName *variable :
           collectClauseVariables(directive, V_SgOmpFirstprivateClause))
        if (isInClauseVariableList(variable, directive,
                                   V_SgOmpLastprivateClause))
          failUnsupportedClause(directive, "a firstprivate and lastprivate "
                                           "variable of a distributed loop");
    std::vector<unsigned> parts;
    unsigned rest = constructs;
    // A team distributes a loop before its threads share their part of it.
    for (unsigned part : {unsigned(kTeams), kDistribute | kParallel | kFor,
                          unsigned(kMasked), unsigned(kTaskloop)}) {
      if ((constructs & kDistribute) == 0 && (part & kDistribute) != 0) {
        for (unsigned single : {kParallel, kFor})
          if ((rest & single) != 0)
            parts.push_back(single);
      } else if ((rest & part) != 0) {
        parts.push_back(rest & part);
      }
      rest &= ~part;
    }
    if (parts.size() > 1)
      replaceDirective(directive, parts);
  }
}

void OmpSupport::shareAmongThreads(
    SgOmpDistributeParallelForStatement *distribute, SgForStatement *part) {
  SgOmpClauseBodyStatement *region = buildDirective(kParallel);
  SgOmpClauseBodyStatement *loop = buildDirective(kFor);
  SgBasicBlock *block = buildBasicBlock();
  replaceStatement(part, block, true);
  initializeDirective(loop, part, distribute);
  initializeDirective(region, loop, distribute);
  appendStatement(region, block);
  separateClauses(distribute, {distribute, region, loop});
  addClauseVariable(getLoopIndexVariable(part), region, V_SgOmpPrivateClause);
}
