// Metadirectives
//
//   #pragma omp metadirective when(user = {condition(n > 100)} : parallel for)
//   \
//       when(device = {kind(nohost)} : simd) otherwise(nothing)
//
// The place of a metadirective tells which variants are possible, and the
// program chooses one of these when it gets there:
//
//   if (n > 100) {
//   #pragma omp parallel for
//     ...
//   } else
//     ...
#include "sage3basic.h"

#include "../partialRedundancyElimination/expressionTreeEqual.h"
#include "omp_lowering.h"
#include "sageBuilder.h"

#include <algorithm>
#include <map>
#include <vector>

namespace {

using namespace OmpSupport;
using namespace SageBuilder;
using namespace SageInterface;

struct Context {
  SgOmpMetadirectiveStatement *directive;
  // The constructs around it up to a target construct, the outer ones first.
  // Those that no selector can name are 0.
  std::vector<unsigned> constructs;
  SgOmpClauseBodyStatement *target = nullptr;
};

struct Candidate {
  // Null for a nothing directive
  SgStatement *variant = nullptr;
  std::vector<SgOmpContextSelector *> selectors;
  unsigned __int128 score = 0;
  // What the program has to find out: whether an expression is true, and
  // whether a device is one of those that match
  SgExpression *condition = nullptr;
  SgOmpContextSelectorSet *device = nullptr;
  bool matches_host = false;
  bool matches_others = false;

  bool isStatic() const { return condition == nullptr && device == nullptr; }
};

std::vector<unsigned> separate(unsigned constructs) {
  std::vector<unsigned> result;
  for (; constructs != 0; constructs &= constructs - 1)
    result.push_back(constructs & (~constructs + 1));
  return result;
}

Context readContext(SgOmpMetadirectiveStatement *directive) {
  Context context{directive, {}};
  for (SgNode *node = directive->get_parent();
       node != nullptr && context.target == nullptr;
       node = node->get_parent()) {
    if (isSgOmpBodyStatement(node) == nullptr ||
        isSgOmpSectionStatement(node) != nullptr)
      continue;
    const unsigned constructs = leafConstructs(node);
    std::vector<unsigned> outer = separate(constructs);
    if (outer.empty())
      outer.push_back(0);
    context.constructs.insert(context.constructs.begin(), outer.begin(),
                              outer.end());
    if ((constructs & kTarget) != 0)
      context.target = isSgOmpClauseBodyStatement(node);
  }
  return context;
}

SgOmpClause::omp_context_selector_set_kind_enum
setOf(const SgOmpContextSelector *selector) {
  return isSgOmpContextSelectorSet(selector->get_parent())->get_set_kind();
}

std::vector<unsigned> constructsOf(const SgOmpContextSelector *selector) {
  std::vector<unsigned> result;
  for (SgStatement *construct = selector->get_construct_directive();
       construct != nullptr;) {
    const std::vector<unsigned> inner = separate(leafConstructs(construct));
    result.insert(result.end(), inner.begin(), inner.end());
    auto *directive = isSgOmpBodyStatement(construct);
    construct = directive != nullptr ? directive->get_body() : nullptr;
  }
  return result;
}

// The name of a property, which can be an identifier or a string
std::string nameOf(const SgOmpContextSelectorProperty *property) {
  SgExpression *expression = property->get_expression();
  if (auto *name = isSgOmpNameExpression(expression))
    return name->get_spelling();
  auto *text = isSgOmpSourceExpression(expression);
  ROSE_ASSERT(text != nullptr);
  const std::string source = text->get_spelling();
  ROSE_ASSERT(source.size() >= 2 && source.front() == '"' &&
              source.back() == '"');
  return source.substr(1, source.size() - 2);
}

// The architectures that no host has, and whether kernels run on them
const std::map<std::string, bool> &deviceArchitectures() {
  static const std::map<std::string, bool> architectures = {
      {"nvptx", true},  {"nvptx64", true},  {"amdgcn", false}, {"gcn", false},
      {"spirv", false}, {"spirv32", false}, {"spirv64", false}};
  return architectures;
}

// Whether the host, or a device, has the trait that a selector asks for
bool isActive(const Context &context, const SgOmpContextSelector *selector,
              bool on_device) {
  const SgOmpContextSelectorPropertyPtrList &properties =
      selector->get_properties();
  switch (selector->get_selector_kind()) {
  case SgOmpClause::e_omp_context_trait_kind:
    return std::all_of(properties.begin(), properties.end(),
                       [&](const SgOmpContextSelectorProperty *property) {
                         switch (property->get_context_kind()) {
                         case SgOmpClause::e_omp_when_context_kind_any:
                           return true;
                         case SgOmpClause::e_omp_when_context_kind_host:
                         case SgOmpClause::e_omp_when_context_kind_cpu:
                           return !on_device;
                         case SgOmpClause::e_omp_when_context_kind_nohost:
                         case SgOmpClause::e_omp_when_context_kind_gpu:
                           return on_device;
                         case SgOmpClause::e_omp_when_context_kind_fpga:
                           return false;
                         default:
                           failUnsupportedClause(
                               context.directive,
                               "a selector with this kind of a device");
                         }
                       });
  case SgOmpClause::e_omp_context_trait_arch:
    return std::all_of(
        properties.begin(), properties.end(),
        [&](const SgOmpContextSelectorProperty *property) {
          const auto device = deviceArchitectures().find(nameOf(property));
          if (on_device)
            return device != deviceArchitectures().end() && device->second;
          if (device == deviceArchitectures().end())
            failUnsupportedClause(
                context.directive,
                "a selector with an architecture that the host can have");
          return false;
        });
  default:
    failUnsupportedClause(context.directive, "this selector for a device");
  }
}

bool hasClauses(SgStatement *directive) {
  return (isSgOmpClauseStatement(directive) != nullptr ||
          isSgOmpClauseBodyStatement(directive) != nullptr) &&
         !getOmpClauseList(directive)->get_clauses().empty();
}

// Whether a selector can be compatible with the context. What only the running
// program knows goes to the candidate.
bool isCompatible(const Context &context, SgOmpContextSelectorSet *set,
                  Candidate &candidate) {
  const SgOmpContextSelectorPtrList &selectors = set->get_selectors();
  switch (set->get_set_kind()) {
  case SgOmpClause::e_omp_context_selector_set_construct: {
    // The innermost constructs have the highest scores.
    std::vector<unsigned> wanted;
    for (const SgOmpContextSelector *selector : selectors) {
      const std::vector<unsigned> constructs = constructsOf(selector);
      if (constructs.empty() || !selector->get_properties().empty() ||
          hasClauses(selector->get_construct_directive()))
        failUnsupportedClause(context.directive,
                              "a selector with this construct");
      wanted.insert(wanted.end(), constructs.begin(), constructs.end());
    }
    size_t position = context.constructs.size();
    for (; !wanted.empty() && position > 0; --position)
      if (context.constructs[position - 1] == wanted.back()) {
        candidate.score += static_cast<unsigned __int128>(1) << (position - 1);
        wanted.pop_back();
      }
    return wanted.empty();
  }
  case SgOmpClause::e_omp_context_selector_set_device:
    for (const SgOmpContextSelector *selector : selectors) {
      if (context.target != nullptr &&
          hasClause(context.target, V_SgOmpIfClause))
        failUnsupportedClause(context.directive,
                              "a selector for the device in a target region "
                              "that can run on the host");
      if (!isActive(context, selector, context.target != nullptr))
        return false;
    }
    return true;
  case SgOmpClause::e_omp_context_selector_set_target_device: {
    if (context.target != nullptr)
      failUnsupportedClause(
          context.directive,
          "a selector for a target device in a target region");
    candidate.device = set;
    candidate.matches_host = true;
    candidate.matches_others = true;
    for (const SgOmpContextSelector *selector : selectors)
      if (selector->get_selector_kind() !=
          SgOmpClause::e_omp_context_trait_device_num) {
        candidate.matches_others =
            candidate.matches_others && isActive(context, selector, true);
        candidate.matches_host =
            candidate.matches_host && isActive(context, selector, false);
      }
    return candidate.matches_host || candidate.matches_others;
  }
  case SgOmpClause::e_omp_context_selector_set_implementation:
    // The lowered program is for LLVM's compiler and its runtime library.
    for (const SgOmpContextSelector *selector : selectors) {
      if (selector->get_selector_kind() !=
          SgOmpClause::e_omp_context_trait_vendor)
        failUnsupportedClause(context.directive,
                              "this selector for an implementation");
      for (const SgOmpContextSelectorProperty *property :
           selector->get_properties())
        if (property->get_context_vendor() !=
            SgOmpClause::e_omp_when_context_vendor_llvm)
          return false;
    }
    return true;
  case SgOmpClause::e_omp_context_selector_set_user: {
    ROSE_ASSERT(selectors.size() == 1 &&
                selectors.front()->get_properties().size() == 1);
    SgExpression *condition =
        selectors.front()->get_properties().front()->get_expression();
    const auto value = evaluateConstIntegerExpression(condition);
    if (!value.hasValue_)
      candidate.condition = condition;
    return !value.hasValue_ || value.value_ != 0;
  }
  default:
    ROSE_ABORT();
  }
}

// What the traits of a device and explicit scores add to the score of a
// candidate
unsigned __int128 scoreOf(const Context &context,
                          const SgOmpContextSelector *selector) {
  if (selector->get_score() != nullptr) {
    const auto score = evaluateConstIntegerExpression(selector->get_score());
    ROSE_ASSERT(score.hasValue_);
    return score.value_;
  }
  if (setOf(selector) != SgOmpClause::e_omp_context_selector_set_device &&
      setOf(selector) != SgOmpClause::e_omp_context_selector_set_target_device)
    return 0;
  const auto &properties = selector->get_properties();
  const unsigned __int128 first = static_cast<unsigned __int128>(1)
                                  << context.constructs.size();
  switch (selector->get_selector_kind()) {
  case SgOmpClause::e_omp_context_trait_kind:
    return properties.front()->get_context_kind() ==
                   SgOmpClause::e_omp_when_context_kind_any
               ? 0
               : first;
  case SgOmpClause::e_omp_context_trait_arch:
    return first * 2;
  default:
    return 0;
  }
}

bool isSameProperty(const SgOmpContextSelector *selector,
                    const SgOmpContextSelectorProperty *left,
                    const SgOmpContextSelectorProperty *right) {
  if (left->get_context_kind() != right->get_context_kind() ||
      left->get_context_vendor() != right->get_context_vendor())
    return false;
  if (selector->get_selector_kind() == SgOmpClause::e_omp_context_trait_arch)
    return nameOf(left) == nameOf(right);
  return left->get_expression() == nullptr ||
         isSameStorage(left->get_expression(), right->get_expression());
}

// Whether a candidate asks for everything that another one asks for
bool includes(const Candidate &candidate, const Candidate &other) {
  const auto covers = [](const SgOmpContextSelector *left,
                         const SgOmpContextSelector *right) {
    return setOf(left) == setOf(right) &&
           left->get_selector_kind() == right->get_selector_kind() &&
           constructsOf(left) == constructsOf(right) &&
           std::all_of(right->get_properties().begin(),
                       right->get_properties().end(),
                       [&](const SgOmpContextSelectorProperty *property) {
                         return std::any_of(
                             left->get_properties().begin(),
                             left->get_properties().end(),
                             [&](const SgOmpContextSelectorProperty *own) {
                               return isSameProperty(left, own, property);
                             });
                       });
  };
  return std::all_of(other.selectors.begin(), other.selectors.end(),
                     [&](const SgOmpContextSelector *selector) {
                       return std::any_of(candidate.selectors.begin(),
                                          candidate.selectors.end(),
                                          [&](const SgOmpContextSelector *own) {
                                            return covers(own, selector);
                                          });
                     });
}

// The variants that the program can choose from. It takes the first one whose
// condition is true. The last one has none.
std::vector<Candidate> findCandidates(const Context &context) {
  std::vector<Candidate> candidates;
  // Without an otherwise clause, there is a nothing directive.
  Candidate last;
  for (SgOmpClause *clause :
       getOmpClauseList(context.directive)->get_clauses()) {
    auto *when = isSgOmpWhenClause(clause);
    if (when == nullptr) {
      last.variant = getVariant(clause);
      continue;
    }
    Candidate candidate;
    candidate.variant = getVariant(when);
    candidate.score = 1;
    const auto &sets = when->get_context_selector_sets();
    if (!std::all_of(sets.begin(), sets.end(),
                     [&](SgOmpContextSelectorSet *set) {
                       return isCompatible(context, set, candidate);
                     }))
      continue;
    for (const SgOmpContextSelectorSet *set : sets)
      for (SgOmpContextSelector *selector : set->get_selectors()) {
        candidate.selectors.push_back(selector);
        candidate.score += scoreOf(context, selector);
      }
    candidates.push_back(candidate);
  }
  std::vector<Candidate> sorted = candidates;
  for (Candidate &candidate : sorted)
    if (std::any_of(
            candidates.begin(), candidates.end(), [&](const Candidate &other) {
              return includes(other, candidate) && !includes(candidate, other);
            }))
      candidate.score = 0;
  std::stable_sort(sorted.begin(), sorted.end(),
                   [](const Candidate &left, const Candidate &right) {
                     if (left.score != right.score)
                       return left.score > right.score;
                     return left.variant != nullptr && right.variant == nullptr;
                   });
  sorted.push_back(last);
  sorted.erase(std::find_if(sorted.begin(), sorted.end(),
                            [](const Candidate &candidate) {
                              return candidate.isStatic();
                            }) +
                   1,
               sorted.end());
  for (Candidate &candidate : sorted) {
    if (isSgOmpNothingStatement(candidate.variant) != nullptr)
      candidate.variant = nullptr;
    if (candidate.variant != nullptr &&
        isSgOmpExecStatement(candidate.variant) == nullptr)
      failUnsupportedClause(context.directive,
                            "a declarative directive as a variant");
  }
  return sorted;
}

SgExpression *buildCondition(const Candidate &candidate,
                             SgScopeStatement *scope) {
  SgExpression *condition = nullptr;
  if (candidate.device != nullptr) {
    SgExpression *number = nullptr;
    for (const SgOmpContextSelector *selector :
         candidate.device->get_selectors())
      if (selector->get_selector_kind() ==
          SgOmpClause::e_omp_context_trait_device_num)
        number = copyExpression(
            selector->get_properties().front()->get_expression());
    if (number == nullptr)
      number = buildFunctionCallExp("__rex_real_omp_get_default_device",
                                    buildIntType(), buildExprListExp(), scope);
    condition = buildFunctionCallExp(
        "rex_omp_matches_device", buildIntType(),
        buildExprListExp(number, buildIntVal(candidate.matches_host),
                         buildIntVal(candidate.matches_others)),
        scope);
  }
  if (candidate.condition == nullptr)
    return condition;
  SgExpression *user = copyExpression(candidate.condition);
  return condition == nullptr
             ? user
             : buildAndOp(condition, user, exactLogicalResultType());
}

SgStatement *takeVariant(SgStatement *variant) {
  SgNode *clause = variant->get_parent();
  if (auto *when = isSgOmpWhenClause(clause))
    when->set_variant_directive(nullptr);
  else if (auto *otherwise = isSgOmpOtherwiseClause(clause))
    otherwise->set_variant_directive(nullptr);
  else
    isSgOmpDefaultClause(clause)->set_variant_directive(nullptr);
  variant->set_parent(nullptr);
  return variant;
}

// The region of a variant, or null if there is none. The statement can be
// missing if no variant needs it.
SgStatement *buildRegion(const Candidate &candidate, SgStatement *statement) {
  if (candidate.variant == nullptr)
    return statement;
  SgStatement *variant = takeVariant(candidate.variant);
  SgOmpBodyStatement *owner = findRegionOwner(variant);
  if (owner == nullptr)
    return statement != nullptr ? buildBasicBlock(variant, statement) : variant;
  owner->set_body(statement);
  statement->set_parent(owner);
  return variant;
}

// Each variant has its own copy of the statement.
void requireCopyable(const Context &context) {
  SgStatement *statement = context.directive->get_body();
  if (!NodeQuery::querySubTree(statement, V_SgLabelStatement).empty())
    failUnsupportedClause(context.directive,
                          "a label in the statement of several variants");
  for (SgNode *node :
       NodeQuery::querySubTree(statement, V_SgVariableDeclaration)) {
    auto *declaration = isSgVariableDeclaration(node);
    if (isStatic(declaration) ||
        isThreadLocal(getFirstInitializedName(declaration)))
      failUnsupportedClause(
          context.directive,
          "a static variable in the statement of several variants");
  }
  for (SgNode *node : NodeQuery::querySubTree(statement, V_SgOmpExecStatement))
    preserveSourceContext(isSgOmpExecStatement(node));
}

void replaceMetadirective(SgOmpMetadirectiveStatement *directive) {
  const Context context = readContext(directive);
  const std::vector<Candidate> candidates = findCandidates(context);
  const bool needs_statement = std::any_of(
      candidates.begin(), candidates.end(), [](const Candidate &candidate) {
        return findRegionOwner(candidate.variant) != nullptr;
      });
  if (needs_statement && candidates.size() > 1)
    requireCopyable(context);

  SgStatement *statement =
      directive->get_body() != nullptr ? takeBody(directive) : nullptr;
  SgStatement *chosen = nullptr;
  for (auto candidate = candidates.rbegin(); candidate != candidates.rend();
       ++candidate) {
    SgStatement *part = nullptr;
    if (needs_statement)
      part = std::next(candidate) != candidates.rend()
                 ? copyStatement(statement)
                 : statement;
    SgStatement *region = buildRegion(*candidate, part);
    if (region == nullptr && chosen == nullptr)
      continue;
    if (region == nullptr)
      region = buildBasicBlock();
    else if (candidates.size() > 1 && isSgBasicBlock(region) == nullptr)
      region = buildBasicBlock(region);
    chosen = candidate == candidates.rbegin()
                 ? region
                 : buildIfStmt(buildExprStatement(buildCondition(
                                   *candidate, directive->get_scope())),
                               region, chosen);
  }
  // Variants without a region stand in front of the statement.
  if (!needs_statement && statement != nullptr) {
    if (chosen == nullptr) {
      chosen = statement;
    } else if (isSgBasicBlock(directive->get_parent()) != nullptr) {
      insertStatementBefore(directive, chosen);
      chosen = statement;
    } else {
      chosen = buildBasicBlock(chosen, statement);
    }
  }
  if (chosen == nullptr) {
    removeStatement(directive);
    retireConsumedOmpDirective(directive);
    return;
  }
  directive->set_body(chosen);
  chosen->set_parent(directive);
  replaceOmpDirectiveWithBody(directive, "metadirective");
}

} // namespace

void OmpSupport::replaceMetadirectives(SgSourceFile *file) {
  // The variant of an outer directive is a part of the context of the ones in
  // its statement.
  for (;;) {
    std::vector<SgOmpMetadirectiveStatement *> directives;
    for (SgNode *node :
         NodeQuery::querySubTree(file, V_SgOmpMetadirectiveStatement))
      if (!hasAuxiliaryOwner(node) &&
          getEnclosingNode<SgOmpMetadirectiveStatement>(node) == nullptr)
        directives.push_back(isSgOmpMetadirectiveStatement(node));
    if (directives.empty())
      return;
    for (SgOmpMetadirectiveStatement *directive : directives)
      replaceMetadirective(directive);
  }
}
