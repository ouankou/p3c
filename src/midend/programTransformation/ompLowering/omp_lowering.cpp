// tps (01/14/2010) : Switching from rose.h to sage3.
#include "omp_lowering.h"
#include "../partialRedundancyElimination/expressionTreeEqual.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "Outliner.hh"

#include "RoseAst.h"

#include "rex_llvm.h"

#include "sage3basic.h"

#include "abiStuff.h"

#include "sageBuilder.h"
#include "fixupCopy.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cfloat>
#include <climits>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

using namespace std;
using namespace Rose;
using namespace SageInterface;
using namespace SageBuilder;
using namespace OmpSupport;

std::string OmpSupport::getKmpcRuntimeFunctionName(const std::string &abiName) {
  static const std::string prefix = "__kmpc_";
  if (abiName.rfind(prefix, 0) != 0 || abiName.size() == prefix.size()) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-runtime-name]: '" << abiName
              << "' is not one exact LLVM OpenMP runtime name\n";
    ROSE_ABORT();
  }
  return abiName;
}

static std::string trimCopy(const std::string &input) {
  const std::string::size_type first = input.find_first_not_of(" \t\r\n");
  if (first == std::string::npos)
    return std::string();
  const std::string::size_type last = input.find_last_not_of(" \t\r\n");
  return input.substr(first, last - first + 1);
}

SgType *OmpSupport::exactLogicalResultType() {
  if (SageInterface::is_C_language())
    return SageBuilder::buildIntType();
  return SageBuilder::buildBoolType();
}

namespace {
std::map<const SgOmpClauseBodyStatement *, std::set<const SgInitializedName *>>
    implicit_target_map_variables;

SgAddressOfOp *buildExactAddressOfOp(SgExpression *operand) {
  SgType *operand_type = operand != nullptr ? operand->get_type() : nullptr;
  SgType *addressed_type = operand_type;
  if (SgReferenceType *reference = isSgReferenceType(addressed_type))
    addressed_type = reference->get_base_type();
  else if (SgRvalueReferenceType *reference =
               isSgRvalueReferenceType(addressed_type))
    addressed_type = reference->get_base_type();
  SgPointerType *result_type =
      addressed_type != nullptr ? SageBuilder::buildPointerType(addressed_type)
                                : nullptr;
  if (operand == nullptr || operand->get_parent() != nullptr ||
      operand_type == nullptr || addressed_type == nullptr ||
      result_type == nullptr ||
      !isTypeOrCopy(addressed_type, result_type->get_base_type())) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[address-of-type]: operand=%p "
            "parent=%p type=%p result=%p base=%p does not identify one exact "
            "detached typed address operation\n",
            static_cast<void *>(operand),
            static_cast<void *>(operand != nullptr ? operand->get_parent()
                                                   : nullptr),
            static_cast<void *>(operand_type), static_cast<void *>(result_type),
            static_cast<void *>(result_type != nullptr
                                    ? result_type->get_base_type()
                                    : nullptr));
    ROSE_ABORT();
  }
  SgAddressOfOp *result = SageBuilder::buildAddressOfOp(
      operand, result_type, SgAddressOfOp::e_address_operand_object);
  if (result == nullptr || result->get_operand_i() != operand ||
      operand->get_parent() != result || result->get_type() != result_type) {
    fprintf(
        stderr,
        "REX_OMP_LOWERING_INVARIANT[address-of-publication]: operand=%p "
        "result=%p owned-operand=%p parent=%p type=%p expected-type=%p "
        "did not publish one exact address operation\n",
        static_cast<void *>(operand), static_cast<void *>(result),
        static_cast<void *>(result != nullptr ? result->get_operand_i()
                                              : nullptr),
        static_cast<void *>(operand->get_parent()),
        static_cast<void *>(result != nullptr ? result->get_type() : nullptr),
        static_cast<void *>(result_type));
    ROSE_ABORT();
  }
  return result;
}

SgClassDeclaration *
getOrBuildRuntimeStructDeclaration(SgGlobal *globalScope,
                                   const SgName &runtimeTypeName) {
  if (globalScope == nullptr || runtimeTypeName.is_null()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[runtime-struct-input]: scope=%p "
            "name='%s' does not identify one exact runtime structure\n",
            static_cast<void *>(globalScope),
            runtimeTypeName.getString().c_str());
    ROSE_ABORT();
  }

  SgSymbolTable *symbols = globalScope->get_symbol_table();
  SgClassSymbol *symbol = symbols != nullptr
                              ? symbols->find_class(runtimeTypeName, nullptr)
                              : nullptr;
  if (symbol == nullptr) {
    (void)buildStructDeclaration(declaration_ownership::semanticAuxiliary(),
                                 runtimeTypeName, globalScope);
    symbol = symbols != nullptr ? symbols->find_class(runtimeTypeName, nullptr)
                                : nullptr;
  }

  SgClassDeclaration *canonical =
      symbol != nullptr ? symbol->get_declaration() : nullptr;
  SgClassDeclaration *defining =
      canonical != nullptr
          ? isSgClassDeclaration(canonical->get_definingDeclaration())
          : nullptr;
  SgClassDefinition *definition =
      defining != nullptr ? defining->get_definition() : nullptr;
  SgAuxiliaryDeclarationList *container =
      globalScope->get_auxiliary_declarations();
  const SgDeclarationStatementPtrList *auxiliaryDeclarations =
      container != nullptr ? &container->get_declarations() : nullptr;
  const size_t canonicalEdges =
      auxiliaryDeclarations != nullptr
          ? static_cast<size_t>(std::count(auxiliaryDeclarations->begin(),
                                           auxiliaryDeclarations->end(),
                                           canonical))
          : 0;
  const size_t definingEdges =
      auxiliaryDeclarations != nullptr
          ? static_cast<size_t>(std::count(auxiliaryDeclarations->begin(),
                                           auxiliaryDeclarations->end(),
                                           defining))
          : 0;
  SgClassType *type = canonical != nullptr ? canonical->get_type() : nullptr;
  if (symbol == nullptr || canonical == nullptr || defining == nullptr ||
      definition == nullptr || container == nullptr ||
      container->get_parent() != globalScope ||
      symbol->get_declaration() != canonical || symbols == nullptr ||
      symbols->find_class(runtimeTypeName, nullptr) != symbol ||
      canonical->get_name() != runtimeTypeName ||
      defining->get_name() != runtimeTypeName ||
      canonical->get_class_type() != SgClassDeclaration::e_struct ||
      defining->get_class_type() != SgClassDeclaration::e_struct ||
      canonical->get_scope() != globalScope ||
      defining->get_scope() != globalScope ||
      canonical->get_parent() != container ||
      defining->get_parent() != container || canonicalEdges != 1 ||
      definingEdges != 1 || globalScope->statementExistsInScope(canonical) ||
      globalScope->statementExistsInScope(defining) ||
      canonical->get_firstNondefiningDeclaration() != canonical ||
      canonical->get_definingDeclaration() != defining ||
      canonical->get_definition() != nullptr ||
      defining->get_firstNondefiningDeclaration() != canonical ||
      defining->get_definingDeclaration() != defining ||
      definition->get_declaration() != defining ||
      definition->get_parent() != defining || type == nullptr ||
      defining->get_type() != type || type->get_declaration() != canonical) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[runtime-struct-identity]: scope=%p "
            "name='%s' symbol=%p canonical=%p defining=%p definition=%p "
            "container=%p edges=%zu/%zu does not identify one exact "
            "auxiliary runtime structure\n",
            static_cast<void *>(globalScope),
            runtimeTypeName.getString().c_str(), static_cast<void *>(symbol),
            static_cast<void *>(canonical), static_cast<void *>(defining),
            static_cast<void *>(definition), static_cast<void *>(container),
            canonicalEdges, definingEdges);
    ROSE_ABORT();
  }
  return defining;
}

void rebindTransformedVariableReference(SgVarRefExp *reference,
                                        SgVariableSymbol *expected_source,
                                        SgVariableSymbol *target,
                                        const char *contract) {
  SgInitializedName *target_name =
      target != nullptr ? target->get_declaration() : nullptr;
  SgScopeStatement *target_scope =
      target_name != nullptr ? target_name->get_scope() : nullptr;
  SgSymbolTable *target_table =
      target_scope != nullptr ? target_scope->get_symbol_table() : nullptr;
  if (reference == nullptr || expected_source == nullptr || target == nullptr ||
      contract == nullptr || reference->get_symbol() != expected_source ||
      target_name == nullptr || target_name->get_type() == nullptr ||
      target->get_symbol_basis() != target_name || target_scope == nullptr ||
      target_table == nullptr || target->get_parent() != target_table ||
      !target_table->exists(target) ||
      target_scope->find_symbol_from_declaration(target_name) != target) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[variable-reference-rebind]: "
            "contract=%s reference=%p current=%p expected=%p target=%p "
            "declaration=%p scope=%p table=%p has no exact rebind "
            "transaction\n",
            contract != nullptr ? contract : "<null>",
            static_cast<void *>(reference),
            static_cast<void *>(reference != nullptr ? reference->get_symbol()
                                                     : nullptr),
            static_cast<void *>(expected_source), static_cast<void *>(target),
            static_cast<void *>(target_name), static_cast<void *>(target_scope),
            static_cast<void *>(target_table));
    ROSE_ABORT();
  }

  std::vector<SgMacroExpansionExp *> invalidated_macro_surfaces;
  for (SgNode *owner = reference->get_parent(); owner != nullptr;
       owner = owner->get_parent()) {
    if (SgMacroExpansionExp *macro = isSgMacroExpansionExp(owner)) {
      invalidated_macro_surfaces.push_back(macro);
    }
    if (isSgStatement(owner) != nullptr) {
      break;
    }
  }
  for (SgMacroExpansionExp *macro : invalidated_macro_surfaces) {
    SgExpression *expanded = macro->get_expanded_expression_checked();
    SgNode *macro_owner = macro->get_parent();
    size_t exact_edges = 0;
    for (SgNode *edge : macro->get_traversalSuccessorContainer()) {
      if (edge == expanded) {
        ++exact_edges;
      }
    }
    if (macro_owner == nullptr || expanded->get_parent() != macro ||
        exact_edges != 1) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[variable-reference-rebind]: "
              "contract=%s macro=%p owner=%p expanded=%p edges=%zu has no "
              "exact source-surface retirement transaction\n",
              contract, static_cast<void *>(macro),
              static_cast<void *>(macro_owner), static_cast<void *>(expanded),
              exact_edges);
      ROSE_ABORT();
    }
    macro->set_expanded_expression(nullptr);
    SageInterface::replaceExpression(macro, expanded, true);
    if (macro->get_parent() != nullptr ||
        expanded->get_parent() != macro_owner) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[variable-reference-rebind]: "
              "contract=%s macro=%p was not retired in favor of semantic "
              "expression=%p under owner=%p\n",
              contract, static_cast<void *>(macro),
              static_cast<void *>(expanded), static_cast<void *>(macro_owner));
      ROSE_ABORT();
    }
    SageInterface::discardAST(macro);
  }

  if (SgExpression *source = reference->get_originalExpressionTree()) {
    size_t exact_edges = 0;
    for (const std::pair<SgNode *, std::string> &edge :
         reference->returnDataMemberPointers()) {
      if (edge.second == "originalExpressionTree" && edge.first == source) {
        ++exact_edges;
      }
    }
    if (source == reference || source->get_parent() != reference ||
        exact_edges != 1 || source->get_originalExpressionTree() != nullptr) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[variable-reference-rebind]: "
              "contract=%s reference=%p source=%p edges=%zu has malformed "
              "source-spelling ownership\n",
              contract, static_cast<void *>(reference),
              static_cast<void *>(source), exact_edges);
      ROSE_ABORT();
    }
    reference->set_originalExpressionTree(nullptr);
    source->set_parent(nullptr);
    SageInterface::discardAST(source);
  }

  reference->set_symbol(target);
  SageInterface::setOneSourcePositionForTransformation(reference);
  if (reference->get_symbol() != target ||
      reference->get_symbol()->get_declaration() != target_name ||
      reference->get_originalExpressionTree() != nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[variable-reference-rebind]: "
            "contract=%s reference=%p did not publish target=%p "
            "declaration=%p without stale source spelling\n",
            contract, static_cast<void *>(reference),
            static_cast<void *>(target), static_cast<void *>(target_name));
    ROSE_ABORT();
  }
}

SgVariableSymbol *extractClauseVariableSymbol(SgExpression *expr) {
  if (expr == nullptr) {
    return nullptr;
  }

  if (SgOmpMapItem *item = isSgOmpMapItem(expr)) {
    return extractClauseVariableSymbol(item->get_expression());
  }

  if (SgVarRefExp *vref = isSgVarRefExp(expr)) {
    return isSgVariableSymbol(vref->get_symbol());
  }
  if (SgPntrArrRefExp *aref = isSgPntrArrRefExp(expr)) {
    return extractClauseVariableSymbol(aref->get_lhs_operand());
  }
  if (SgDotExp *dot = isSgDotExp(expr)) {
    if (SgVariableSymbol *lhs =
            extractClauseVariableSymbol(dot->get_lhs_operand())) {
      return lhs;
    }
    return extractClauseVariableSymbol(dot->get_rhs_operand());
  }
  if (SgArrowExp *arrow = isSgArrowExp(expr)) {
    if (SgVariableSymbol *lhs =
            extractClauseVariableSymbol(arrow->get_lhs_operand())) {
      return lhs;
    }
    return extractClauseVariableSymbol(arrow->get_rhs_operand());
  }
  if (SgPointerDerefExp *deref = isSgPointerDerefExp(expr)) {
    return extractClauseVariableSymbol(deref->get_operand());
  }
  if (SgAddressOfOp *addr = isSgAddressOfOp(expr)) {
    return extractClauseVariableSymbol(addr->get_operand());
  }
  if (SgCastExp *cast = isSgCastExp(expr)) {
    return extractClauseVariableSymbol(cast->get_operand());
  }
  if (SgCommaOpExp *comma = isSgCommaOpExp(expr)) {
    if (SgVariableSymbol *rhs =
            extractClauseVariableSymbol(comma->get_rhs_operand())) {
      return rhs;
    }
    return extractClauseVariableSymbol(comma->get_lhs_operand());
  }
  if (SgExprListExp *list = isSgExprListExp(expr)) {
    for (SgExpression *elem : list->get_expressions()) {
      if (SgVariableSymbol *sym = extractClauseVariableSymbol(elem)) {
        return sym;
      }
    }
  }
  if (SgUnaryOp *unary = isSgUnaryOp(expr)) {
    return extractClauseVariableSymbol(unary->get_operand());
  }
  return nullptr;
}

struct ExactLoweringRootOrder {
  size_t tree_index;
  std::vector<size_t> structural_path;
};

ExactLoweringRootOrder getExactLoweringRootOrder(SgNode *node,
                                                 SgSourceFile *primary_file,
                                                 SgSourceFile *outlined_file) {
  ROSE_ASSERT(node != nullptr);
  ROSE_ASSERT(primary_file != nullptr);
  std::vector<size_t> reversed_path;
  SgNode *current = node;
  while (current != primary_file && current != outlined_file) {
    SgNode *parent = current->get_parent();
    if (parent == nullptr) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[root-owner]: node=%p kind=%s "
              "does not reach either lowering source file\n",
              static_cast<void *>(node), node->sage_class_name());
      ROSE_ABORT();
    }

    size_t index = 0;
    size_t matches = 0;
    SgNodePtrList siblings = parent->get_traversalSuccessorContainer();
    for (size_t i = 0; i < siblings.size(); ++i) {
      if (siblings[i] == current) {
        index = i;
        ++matches;
      }
    }
    if (matches != 1) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[root-owner]: child=%p kind=%s "
              "has %zu owning traversal edges in parent=%p kind=%s\n",
              static_cast<void *>(current), current->sage_class_name(), matches,
              static_cast<void *>(parent), parent->sage_class_name());
      ROSE_ABORT();
    }
    reversed_path.push_back(index);
    current = parent;
  }

  std::reverse(reversed_path.begin(), reversed_path.end());
  return {current == primary_file ? 0u : 1u, std::move(reversed_path)};
}

void sortOpenMpRootsForLowering(Rose_STL_Container<SgNode *> &omp_nodes,
                                SgSourceFile *primary_file,
                                SgSourceFile *outlined_file) {
  if (outlined_file == primary_file) {
    fprintf(stderr, "REX_OMP_LOWERING_INVARIANT[root-owner]: primary and "
                    "outlined lowering files are identical\n");
    ROSE_ABORT();
  }
  std::unordered_map<SgNode *, ExactLoweringRootOrder> orders;
  for (SgNode *node : omp_nodes) {
    orders.emplace(
        node, getExactLoweringRootOrder(node, primary_file, outlined_file));
  }

  std::sort(omp_nodes.begin(), omp_nodes.end(),
            [&orders](SgNode *lhs, SgNode *rhs) {
              const ExactLoweringRootOrder &lhs_order = orders.at(lhs);
              const ExactLoweringRootOrder &rhs_order = orders.at(rhs);
              if (lhs_order.tree_index != rhs_order.tree_index)
                return lhs_order.tree_index < rhs_order.tree_index;
              return lhs_order.structural_path < rhs_order.structural_path;
            });

  for (size_t i = 1; i < omp_nodes.size(); ++i) {
    const ExactLoweringRootOrder &previous = orders.at(omp_nodes[i - 1]);
    const ExactLoweringRootOrder &current = orders.at(omp_nodes[i]);
    if (previous.tree_index == current.tree_index &&
        previous.structural_path == current.structural_path) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[root-owner]: distinct roots=%p,%p "
              "share one exact structural path\n",
              static_cast<void *>(omp_nodes[i - 1]),
              static_cast<void *>(omp_nodes[i]));
      ROSE_ABORT();
    }
  }
}

SgExpression *stripNoopCastsAndParens(SgExpression *expr) {
  SgExpression *result = expr;
  while (result != nullptr) {
    if (SgCastExp *cast = isSgCastExp(result)) {
      result = cast->get_operand();
      continue;
    }
    if (SgExprListExp *list = isSgExprListExp(result)) {
      if (list->get_expressions().size() == 1) {
        result = list->get_expressions().front();
        continue;
      }
    }
    break;
  }
  return result;
}

bool extractPointerDerefChain(SgExpression *expr, SgVarRefExp *&base_ref,
                              size_t &deref_depth) {
  base_ref = nullptr;
  deref_depth = 0;
  SgExpression *cursor = stripNoopCastsAndParens(expr);
  while (SgPointerDerefExp *deref = isSgPointerDerefExp(cursor)) {
    ++deref_depth;
    cursor = stripNoopCastsAndParens(deref->get_operand());
  }
  base_ref = isSgVarRefExp(cursor);
  return base_ref != nullptr && deref_depth > 0;
}

SgType *stripTypeAliases(SgType *type) {
  if (type == nullptr) {
    return nullptr;
  }
  return type->stripType(SgType::STRIP_MODIFIER_TYPE |
                         SgType::STRIP_TYPEDEF_TYPE |
                         SgType::STRIP_DECLTYPE_TYPE);
}

// The type that `decltype(x)` or `typeof(x)` means.  The declaration that is
// written with it owns it, so other declarations and expressions can't use it.
static SgType *resolveDeducedType(SgType *type) {
  while (isSgDeclType(type) != nullptr || isSgTypeOfType(type) != nullptr)
    type = Rose::AST::spelledType(type);
  return type;
}

// The type for a copy of a variable.  In a template, only its name can tell the
// type of a variable with `auto`.
static SgType *buildCopyType(SgExpression *variable) {
  auto *reference = isSgVarRefExp(variable);
  SgType *type =
      Outliner::captureValueType(resolveDeducedType(variable->get_type()));
  // The header of the function around the region can have other names for the
  // template parameters than the class or an earlier declaration.
  if (reference != nullptr && SageInterface::is_Cxx_language())
    if (SgType *written = Outliner::exactCapturedVariableSourceType(
            reference->get_symbol()->get_declaration()))
      type = Outliner::captureValueType(written);
  return SageInterface::is_Cxx_language() &&
                 (!Outliner::canBeWritten(type) ||
                  (reference != nullptr &&
                   Outliner::isForwardingReference(
                       reference->get_symbol()->get_declaration()->get_type())))
             ? buildTypeOfType(copyExpression(variable), nullptr, false)
             : type;
}

SgType *stripTypeAliasesAndReferences(SgType *type) {
  SgType *result = stripTypeAliases(type);
  for (SgType *next = Outliner::captureValueType(result); next != result;
       next = Outliner::captureValueType(result))
    result = stripTypeAliases(next);
  return result;
}

SgType *getExactCxxSourceType(const SgInitializedName *name,
                              const char *contract);
SgType *getOmpArraySectionSourceElementType(SgType *source_type,
                                            SgType *semantic_element_type,
                                            size_t dimension_count,
                                            const char *contract);

int computeAstDepth(SgNode *node) {
  int depth = 0;
  for (SgNode *cursor = node; cursor != nullptr;
       cursor = cursor->get_parent()) {
    ++depth;
  }
  return depth;
}

bool use_kmpc_loop_64bit_runtime(SgType *loop_var_type, const SgNode *context) {
  bool is_unsigned;
  unsigned width;
  SageInterface::requireTargetIntegerDomain(loop_var_type, context, is_unsigned,
                                            width);
  ROSE_ASSERT(width <= 64);
  return width > 32;
}

SgType *getRuntimeInt64Type(SgScopeStatement *scope) {
  if (scope == nullptr) {
    MLOG_ERROR_CXX("ompLowering")
        << "Runtime signed 64-bit type selection has no target context";
    ROSE_ABORT();
  }

  SgType *runtime_base_type = buildLongType();
  if (runtime_base_type == nullptr) {
    MLOG_ERROR_CXX("ompLowering")
        << "Target ABI did not provide the signed long builtin type";
    ROSE_ABORT();
  }
  bool is_unsigned;
  unsigned width;
  SageInterface::requireTargetIntegerDomain(runtime_base_type, scope,
                                            is_unsigned, width);
  ROSE_ASSERT(!is_unsigned);
  if (width != 64) {
    runtime_base_type = buildLongLongType();
    if (runtime_base_type == nullptr) {
      MLOG_ERROR_CXX("ompLowering")
          << "Target ABI did not provide the signed long long builtin type";
      ROSE_ABORT();
    }
  }
  SageInterface::requireTargetIntegerDomain(runtime_base_type, scope,
                                            is_unsigned, width);
  ROSE_ASSERT(!is_unsigned);
  if (width != 64) {
    MLOG_ERROR_CXX("ompLowering")
        << "Target ABI has neither an exact signed 64-bit long nor signed "
           "64-bit long long builtin type";
    ROSE_ABORT();
  }

  // The runtime ABI requires a signed 64-bit value, not a source spelling
  // named int64_t.  Publishing a synthetic typedef under that ordinary name
  // either hijacks a user declaration or makes lowering depend on a hidden
  // unparsed declaration.  Preserve the exact target builtin identity chosen
  // above; all generated declarations and casts therefore carry a complete
  // semantic type without introducing any lexical or auxiliary alias.
  return runtime_base_type;
}

const char *get_kmpc_for_static_init_name(bool use_64_runtime) {
  return use_64_runtime ? "__kmpc_for_static_init_8"
                        : "__kmpc_for_static_init_4";
}

const char *get_kmpc_dispatch_init_name(bool use_64_runtime) {
  return use_64_runtime ? "__kmpc_dispatch_init_8" : "__kmpc_dispatch_init_4";
}

const char *get_kmpc_dispatch_next_name(bool use_64_runtime) {
  return use_64_runtime ? "__kmpc_dispatch_next_8" : "__kmpc_dispatch_next_4";
}

SgType *resolvePointerBaseType(SgType *pointer_type, size_t deref_depth) {
  SgType *result = pointer_type;
  for (size_t i = 0; i < deref_depth; ++i) {
    result = stripTypeAliases(result);
    SgPointerType *ptr = isSgPointerType(result);
    if (ptr == nullptr) {
      return nullptr;
    }
    result = ptr->get_base_type();
  }
  return stripTypeAliases(result);
}

struct ResolvedMapperInfo {
  SgOmpDeclareMapperStatement *declaration = nullptr;
  SgVariableSymbol *formal_symbol = nullptr;
};

enum class MapperUseKind { map_clause, to_clause, from_clause };

struct ResolvedMapItem {
  SgExpression *expression = nullptr;
  SgOmpClause::omp_map_operator_enum map_operator =
      SgOmpClause::e_omp_map_unknown;
  int runtime_flag_bits = 0;
  bool is_implicit_base_pointer = false;
  bool is_implicit_target_variable = false;
  bool use_literal_target_param = false;
  // Whether the kernel has a parameter that gets this argument
  bool is_kernel_argument = false;
  SgVariableSymbol *direct_variable_symbol = nullptr;
  // The address of the variable that the item is a part of
  SgExpression *base = nullptr;
  // An argument for something else than an item: its address and its size
  SgExpression *address = nullptr;
  SgExpression *size = nullptr;
  // For a part of an object that has an argument itself: how many arguments
  // ahead it is, or the variable with its number
  size_t object_distance = 0;
  SgVariableDeclaration *object_number = nullptr;
};

enum class ExpandedMapEntryKind { direct_item, dynamic_mapper_section };

struct OmpArraySectionDimension {
  SgSubscriptExpression *syntax = nullptr;
  SgExpression *lower = nullptr;
  SgExpression *length = nullptr;
};

struct ResolvedOmpArraySectionDimension {
  SgExpression *lower = nullptr;
  SgExpression *length = nullptr;
  SgExpression *declared_extent = nullptr;
  bool lower_omitted = false;
  bool length_omitted = false;
  // The array or pointer that the section belongs to, and the dimension
  SgExpression *array = nullptr;
  size_t index = 0;
};

struct ExpandedMapEntry {
  ExpandedMapEntryKind kind = ExpandedMapEntryKind::direct_item;
  // For a section, this is the object that has the elements.
  ResolvedMapItem direct_item;
  ResolvedMapperInfo resolved_mapper;
  SgExpression *section_base_expression = nullptr;
  std::vector<OmpArraySectionDimension> section_dimensions;
  MapperUseKind use_kind = MapperUseKind::map_clause;
  SgOmpClause::omp_map_operator_enum use_map_op =
      SgOmpClause::e_omp_map_unknown;
  int runtime_flag_bits = 0;
  SgStatement *anchor_stmt = nullptr;
};

struct MapperExpressionStorage {
  std::unique_ptr<SgExprListExp, void (*)(SgExprListExp *)> expressions{
      nullptr, [](SgExprListExp *root) { SageInterface::discardAST(root); }};

  void retain(SgExpression *expression) {
    ROSE_ASSERT(expression != nullptr && expression->get_parent() == nullptr);
    if (!expressions)
      expressions.reset(buildExprListExp());
    expressions->append_expression(expression);
  }
};

SgVariableSymbol *getDirectResolvedMapItemVariableSymbol(SgExpression *expr) {
  if (expr == nullptr) {
    return nullptr;
  }

  SgVarRefExp *var_ref = isSgVarRefExp(stripNoopCastsAndParens(expr));
  if (var_ref == nullptr) {
    return nullptr;
  }

  return isSgVariableSymbol(var_ref->get_symbol());
}

SgExpression *buildLiteralTargetParamArgExpression(SgVariableSymbol *var_sym,
                                                   SgScopeStatement *scope) {
  ROSE_ASSERT(var_sym != NULL);
  ROSE_ASSERT(scope != NULL);

  SgType *type = stripTypeAliasesAndReferences(var_sym->get_type());
  ROSE_ASSERT(type != NULL);

  SgExpression *argument = buildVarRefExp(var_sym);
  SgAddressOfOp *address = buildExactAddressOfOp(argument);
  return buildFunctionCallExp(
      "rex_pack_literal_arg_bytes", buildPointerType(buildVoidType()),
      buildExprListExp(
          isVolatileType(var_sym->get_type())
              ? static_cast<SgExpression *>(
                    buildCastExp(address, buildPointerType(buildVoidType())))
              : address,
          buildSizeOfOp(type, SageInterface::requireTargetSizeType(scope))),
      scope);
}

[[noreturn]] void failMapperLoweringIdentity(const char *reason) {
  std::cerr << "REX_OMP_LOWERING_INVARIANT[mapper-identity]: " << reason
            << std::endl;
  ROSE_ABORT();
}

std::string normalizeMapperIdentifierString(const std::string &value) {
  std::string trimmed = trimCopy(value);
  return trimmed;
}

std::string getMapperIdentifierText(const SgExpression *expr) {
  if (expr == nullptr) {
    return "";
  }
  const SgOmpNameExpression *identifier = isSgOmpNameExpression(expr);
  if (identifier == nullptr) {
    failMapperLoweringIdentity(
        "mapper identifier is not an exact SgOmpNameExpression");
  }
  if (identifier->get_spelling().empty()) {
    failMapperLoweringIdentity("mapper identifier spelling is empty");
  }
  return normalizeMapperIdentifierString(identifier->get_spelling());
}

bool isDefaultDeclareMapperIdentifier(
    SgOmpClause::omp_declare_mapper_identifier_enum identifier) {
  switch (identifier) {
  case SgOmpClause::e_omp_declare_mapper_identifier_default:
    return true;
  case SgOmpClause::e_omp_declare_mapper_identifier_user:
    return false;
  case SgOmpClause::e_omp_declare_mapper_identifier_unspecified:
  default:
    failMapperLoweringIdentity(
        "declare mapper identifier kind is unspecified or invalid");
  }
}

SgVariableSymbol *
getDeclareMapperFormalSymbol(const SgOmpDeclareMapperStatement *mapper_stmt) {
  if (mapper_stmt == nullptr) {
    failMapperLoweringIdentity("declare mapper is null");
  }
  SgVarRefExp *formal = isSgVarRefExp(mapper_stmt->get_mapper_variable());
  if (formal == nullptr || formal->get_parent() != mapper_stmt ||
      formal->get_symbol() == nullptr ||
      formal->get_symbol()->get_declaration() == nullptr ||
      formal->get_symbol()->get_name().is_null()) {
    failMapperLoweringIdentity(
        "declare mapper formal variable has no exact symbol identity");
  }
  return formal->get_symbol();
}

SgType *
getDeclareMapperFormalType(const SgOmpDeclareMapperStatement *mapper_stmt) {
  if (mapper_stmt == nullptr) {
    failMapperLoweringIdentity("declare mapper is null");
  }
  SgExpression *mapper_type = mapper_stmt->get_mapper_type();
  if (mapper_type == nullptr) {
    failMapperLoweringIdentity("declare mapper has no formal type");
  }
  SgTypeExpression *type_expr = isSgTypeExpression(mapper_type);
  if (type_expr == nullptr) {
    failMapperLoweringIdentity(
        "declare mapper formal type is not an exact SgTypeExpression");
  }
  if (type_expr->get_parent() != mapper_stmt) {
    failMapperLoweringIdentity(
        "declare mapper does not structurally own its formal type");
  }
  if (type_expr->get_represented_type() == nullptr ||
      isSgTypeUnknown(type_expr->get_represented_type()) != nullptr) {
    failMapperLoweringIdentity(
        "declare mapper formal type has no exact semantic type");
  }
  return type_expr->get_represented_type();
}

SgStatement *findDirectChildStatementInScope(SgStatement *anchor,
                                             SgScopeStatement *scope) {
  if (anchor == nullptr || scope == nullptr) {
    failMapperLoweringIdentity(
        "mapper lookup requires a nonnull anchor and lexical scope");
  }

  SgNode *cursor = anchor;
  while (cursor != nullptr && cursor->get_parent() != scope) {
    cursor = cursor->get_parent();
  }
  SgStatement *result = isSgStatement(cursor);
  if (result == nullptr) {
    failMapperLoweringIdentity(
        "mapper lookup anchor is not structurally owned by its lexical scope");
  }
  return result;
}

bool collectEffectiveArraySectionDimensions(
    SgExpression *expression,
    std::vector<OmpArraySectionDimension> &dimensions) {
  if (expression == nullptr) {
    return false;
  }

  if (SgOmpMapItem *item = isSgOmpMapItem(expression)) {
    if (item->get_expression() == nullptr ||
        item->get_expression()->get_parent() != item) {
      failMapperLoweringIdentity(
          "typed map item has no exactly owned locator expression");
    }
    return collectEffectiveArraySectionDimensions(item->get_expression(),
                                                  dimensions);
  }

  if (SgCastExp *cast_exp = isSgCastExp(expression)) {
    return collectEffectiveArraySectionDimensions(cast_exp->get_operand(),
                                                  dimensions);
  }

  if (SgUnaryOp *unary_op = isSgUnaryOp(expression)) {
    return collectEffectiveArraySectionDimensions(unary_op->get_operand(),
                                                  dimensions);
  }

  if (SgPntrArrRefExp *array_ref = isSgPntrArrRefExp(expression)) {
    if (!collectEffectiveArraySectionDimensions(array_ref->get_lhs_operand(),
                                                dimensions)) {
      return false;
    }

    if (SgSubscriptExpression *subscript =
            isSgSubscriptExpression(array_ref->get_rhs_operand())) {
      SgExpression *lower = subscript->get_lowerBound();
      SgExpression *length = subscript->get_upperBound();
      SgExpression *stride = subscript->get_stride();
      if (subscript->get_parent() != array_ref || lower == nullptr ||
          length == nullptr || stride == nullptr ||
          lower->get_parent() != subscript ||
          length->get_parent() != subscript ||
          stride->get_parent() != subscript) {
        failMapperLoweringIdentity(
            "array section has missing or incorrectly owned typed bounds");
      }
      if (isSgNullExpression(stride) == nullptr) {
        const SgIntVal *int_stride = isSgIntVal(stride);
        if (int_stride == nullptr || int_stride->get_value() != 1) {
          failMapperLoweringIdentity(
              "array section has an unsupported non-unit stride");
        }
      }
      dimensions.push_back({subscript, lower, length});
    }
    return true;
  }

  return true;
}

bool isArraySectionReference(SgExpression *expr) {
  std::vector<OmpArraySectionDimension> dims;
  return collectEffectiveArraySectionDimensions(expr, dims) && !dims.empty();
}

SgExpression *getArraySectionBaseExpression(SgExpression *expr) {
  ROSE_ASSERT(expr != nullptr);

  if (SgOmpMapItem *item = isSgOmpMapItem(expr)) {
    return getArraySectionBaseExpression(item->get_expression());
  }

  if (SgCastExp *cast_exp = isSgCastExp(expr)) {
    return getArraySectionBaseExpression(cast_exp->get_operand());
  }

  if (SgUnaryOp *unary_op = isSgUnaryOp(expr)) {
    return getArraySectionBaseExpression(unary_op->get_operand());
  }

  if (SgPntrArrRefExp *array_ref = isSgPntrArrRefExp(expr)) {
    if (isArraySectionReference(array_ref)) {
      return getArraySectionBaseExpression(array_ref->get_lhs_operand());
    }
  }

  return expr;
}

std::vector<SgExpression *>
getDeclaredArrayDimensionExtents(SgType *type, size_t syntax_dimension_count) {
  SgType *current = stripTypeAliasesAndReferences(type);
  std::vector<SgExpression *> result;
  while (result.size() < syntax_dimension_count) {
    SgPointerType *pointer_type = isSgPointerType(current);
    if (pointer_type == nullptr) {
      break;
    }
    result.push_back(nullptr);
    current = stripTypeAliasesAndReferences(pointer_type->get_base_type());
  }

  while (SgArrayType *array_type = isSgArrayType(current)) {
    result.push_back(array_type->get_index());
    current = stripTypeAliasesAndReferences(array_type->get_base_type());
  }
  return result;
}

// The type of the elements of a part of an array or of what a pointer leads to,
// as the type of the variable spells it.  The qualifiers of an array are those
// of its elements.
static SgType *getSpelledElementType(SgType *type, size_t dimension_count,
                                     const char *contract) {
  bool is_const = false, is_volatile = false;
  for (size_t index = 0; index < dimension_count; ++index) {
    SgType *container = stripTypeAliasesAndReferences(type);
    type = Rose::AST::referencedType(type);
    if (SgArrayType *array_type = isSgArrayType(container)) {
      is_const = is_const || isConstType(type);
      is_volatile = is_volatile || isVolatileType(type);
      type = array_type->get_base_type();
      continue;
    }
    SgPointerType *pointer_type = isSgPointerType(container);
    if (pointer_type == nullptr || index != 0) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract
                << "]: section dimension " << index
                << (pointer_type == nullptr
                        ? " has no matching array or pointer type"
                        : " crosses a noncontiguous pointer chain")
                << std::endl;
      ROSE_ABORT();
    }
    type = pointer_type->get_base_type();
  }
  if (type == nullptr || isSgTypeVoid(stripTypeAliases(type)) != nullptr) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract
              << "]: section has no sized semantic element type" << std::endl;
    ROSE_ABORT();
  }
  if (is_const)
    type = addConst(type);
  return is_volatile && !isVolatileType(type) ? buildVolatileType(type) : type;
}

SgType *getOmpArraySectionElementType(SgType *base_type, size_t dimension_count,
                                      const char *contract) {
  SgType *spelled = getSpelledElementType(base_type, dimension_count, contract);
  SgType *type = stripTypeAliasesAndReferences(spelled);
  if (isConstType(spelled))
    type = addConst(type);
  return isVolatileType(spelled) && !isVolatileType(type)
             ? buildVolatileType(type)
             : type;
}

SgType *getExactCxxSourceType(const SgInitializedName *name,
                              const char *contract) {
  SgType *semantic_type = name != nullptr ? name->get_type() : nullptr;
  SgType *direct_source_type =
      name != nullptr ? name->get_cxx_source_type() : nullptr;
  if (name == nullptr || semantic_type == nullptr || contract == nullptr) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT["
              << (contract != nullptr ? contract : "<null>")
              << "]: initialized name has no exact semantic type context"
              << std::endl;
    ROSE_ABORT();
  }
  // The type of `int values[] = {1, 2};` is only complete with its initializer.
  if (direct_source_type != nullptr && SageInterface::isCompletedByDeclaration(
                                           direct_source_type, semantic_type))
    return semantic_type;
  if (direct_source_type != nullptr) {
    if (direct_source_type == semantic_type ||
        !SageInterface::cxxSourceTypeMatchesSemanticType(direct_source_type,
                                                         semantic_type)) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract
                << "]: initialized name " << name->get_name()
                << " has a non-distinct or inequivalent direct C++ source "
                   "type"
                << std::endl;
      ROSE_ABORT();
    }
    return direct_source_type;
  }

  SgFunctionParameterList *semantic_parameters =
      isSgFunctionParameterList(name->get_parent());
  SgFunctionDeclaration *function =
      semantic_parameters != nullptr
          ? isSgFunctionDeclaration(semantic_parameters->get_parent())
          : nullptr;
  if (function == nullptr ||
      function->get_parameterList() != semantic_parameters) {
    return semantic_type;
  }

  SgFunctionParameterList *source_parameters =
      function->get_parameterList_syntax();
  if (source_parameters == nullptr ||
      source_parameters == semantic_parameters) {
    return semantic_type;
  }

  const SgInitializedNamePtrList &semantic_args =
      semantic_parameters->get_args();
  const SgInitializedNamePtrList &source_args = source_parameters->get_args();
  const auto position =
      std::find(semantic_args.begin(), semantic_args.end(), name);
  const size_t index =
      position != semantic_args.end()
          ? static_cast<size_t>(std::distance(semantic_args.begin(), position))
          : semantic_args.size();
  SgInitializedName *source_name =
      index < source_args.size() ? source_args[index] : nullptr;
  SgType *source_type =
      source_name != nullptr ? source_name->get_type() : nullptr;
  // Function parameters retain their written array/function declarator while
  // the semantic binding carries the language's required pointer adjustment.
  SgType *adjusted_source_type = source_type;
  SgType *adjusted_semantic_type = semantic_type;
  SgType *source_base = source_type != nullptr
                            ? source_type->stripType(SgType::STRIP_TYPEDEF_TYPE)
                            : nullptr;
  if (auto *array = isSgArrayType(source_base))
    adjusted_source_type = array->get_base_type();
  if (isSgArrayType(source_base) != nullptr ||
      isSgFunctionType(source_base) != nullptr) {
    auto *pointer =
        isSgPointerType(semantic_type->stripType(SgType::STRIP_TYPEDEF_TYPE));
    adjusted_semantic_type =
        pointer != nullptr ? pointer->get_base_type() : nullptr;
  }
  if (position == semantic_args.end() ||
      semantic_args.size() != source_args.size() || source_name == nullptr ||
      source_name->get_parent() != source_parameters ||
      source_name->get_name() != name->get_name() || source_type == nullptr ||
      !SageInterface::cxxSourceTypeMatchesSemanticType(
          adjusted_source_type, adjusted_semantic_type)) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract << "]: function "
              << function->get_name() << " parameter " << name->get_name()
              << " has no exact equivalent source-syntax pairing" << std::endl;
    ROSE_ABORT();
  }
  return source_type;
}

SgType *getOmpArraySectionSourceElementType(SgType *source_type,
                                            SgType *semantic_element_type,
                                            size_t dimension_count,
                                            const char *contract) {
  SgType *current =
      getSpelledElementType(source_type, dimension_count, contract);
  if (semantic_element_type == nullptr ||
      !SageInterface::cxxSourceTypeMatchesSemanticType(current,
                                                       semantic_element_type)) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract
              << "]: source section has no exact equivalent, nameable "
                 "element type"
              << std::endl;
    ROSE_ABORT();
  }
  return current;
}

// The bound of one dimension of an array. The variables of a bound that is not
// constant can have other values by now, but the array keeps its size:
//   sizeof(a[0]) / sizeof(a[0][0])
SgExpression *buildArrayExtent(SgExpression *array, size_t dimension,
                               SgExpression *bound) {
  if (SageInterface::isIntegralConstantExpression(bound))
    return copyExpression(bound);
  SgType *size_type =
      SageInterface::requireTargetSizeType(getEnclosingStatement(array));
  auto build_size = [&](size_t subscripts) {
    SgExpression *part = copyExpression(array);
    for (size_t i = 1; i <= subscripts; ++i)
      part = buildPntrArrRefExp(
          part, buildIntVal(0),
          getOmpArraySectionElementType(array->get_type(), i, "array-extent"));
    return buildSizeOfOp(part, size_type);
  };
  return buildDivideOp(build_size(dimension), build_size(dimension + 1),
                       size_type);
}

std::vector<ResolvedOmpArraySectionDimension> resolveOmpArraySectionDimensions(
    const std::vector<OmpArraySectionDimension> &syntax_dimensions,
    SgExpression *array, const char *contract) {
  const std::vector<SgExpression *> declared_extents =
      getDeclaredArrayDimensionExtents(array->get_type(),
                                       syntax_dimensions.size());
  std::vector<ResolvedOmpArraySectionDimension> result;
  result.reserve(std::max(syntax_dimensions.size(), declared_extents.size()));

  for (size_t index = 0; index < syntax_dimensions.size(); ++index) {
    const OmpArraySectionDimension &syntax = syntax_dimensions[index];
    if (syntax.syntax == nullptr || syntax.lower == nullptr ||
        syntax.length == nullptr ||
        syntax.lower->get_parent() != syntax.syntax ||
        syntax.length->get_parent() != syntax.syntax) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract
                << "]: section dimension " << index
                << " has no exact typed syntax ownership" << std::endl;
      ROSE_ABORT();
    }

    const bool omitted_lower = isSgNullExpression(syntax.lower) != nullptr;
    const bool omitted_length = isSgNullExpression(syntax.length) != nullptr;
    SgExpression *declared_extent =
        index < declared_extents.size() ? declared_extents[index] : nullptr;
    if (isSgNullExpression(declared_extent) != nullptr) {
      declared_extent = nullptr;
    }

    ResolvedOmpArraySectionDimension resolved;
    resolved.lower = syntax.lower;
    resolved.length = syntax.length;
    resolved.declared_extent = declared_extent;
    resolved.lower_omitted = omitted_lower;
    resolved.length_omitted = omitted_length;
    resolved.array = array;
    resolved.index = index;
    if (omitted_length && declared_extent == nullptr) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract
                << "]: section dimension " << index
                << " omits its length without a declared array extent"
                << std::endl;
      ROSE_ABORT();
    }
    result.push_back(resolved);
  }

  for (size_t index = syntax_dimensions.size(); index < declared_extents.size();
       ++index) {
    SgExpression *declared_extent = declared_extents[index];
    if (declared_extent == nullptr ||
        isSgNullExpression(declared_extent) != nullptr) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[" << contract
                << "]: implicit trailing dimension " << index
                << " has no declared extent" << std::endl;
      ROSE_ABORT();
    }
    result.push_back(
        {nullptr, nullptr, declared_extent, true, true, array, index});
  }
  return result;
}

SgExpression *buildOmpArraySectionLowerExpression(
    const ResolvedOmpArraySectionDimension &dimension) {
  if (dimension.lower_omitted) {
    return buildIntVal(0);
  }
  if (dimension.lower == nullptr) {
    failMapperLoweringIdentity(
        "resolved array section dimension has no lower bound");
  }
  return copyExpression(dimension.lower);
}

SgExpression *
buildDeclaredExtent(const ResolvedOmpArraySectionDimension &dimension) {
  return buildArrayExtent(dimension.array, dimension.index,
                          dimension.declared_extent);
}

SgExpression *buildOmpArraySectionLengthExpression(
    const ResolvedOmpArraySectionDimension &dimension) {
  if (!dimension.length_omitted) {
    if (dimension.length == nullptr) {
      failMapperLoweringIdentity(
          "resolved array section dimension has no length");
    }
    return copyExpression(dimension.length);
  }
  if (dimension.declared_extent == nullptr) {
    failMapperLoweringIdentity(
        "resolved omitted section length has no declared extent");
  }
  if (dimension.lower_omitted) {
    return buildDeclaredExtent(dimension);
  }
  SgExpression *extent = buildDeclaredExtent(dimension);
  return buildSubtractOp(extent, buildOmpArraySectionLowerExpression(dimension),
                         extent->get_type());
}

SgExpression *buildOmpArraySectionStorageExtentExpression(
    const ResolvedOmpArraySectionDimension &dimension) {
  return dimension.declared_extent != nullptr
             ? buildDeclaredExtent(dimension)
             : buildOmpArraySectionLengthExpression(dimension);
}

SgExpression *buildOmpArraySectionExtentExpression(
    const std::vector<ResolvedOmpArraySectionDimension> &dimensions) {
  SgExpression *extent = nullptr;
  for (const ResolvedOmpArraySectionDimension &dimension : dimensions) {
    SgExpression *length = buildOmpArraySectionLengthExpression(dimension);
    extent = extent == nullptr
                 ? length
                 : buildMultiplyOp(extent, length, extent->get_type());
  }
  return extent != nullptr ? extent : buildIntVal(1);
}

SgExpression *buildOmpArraySectionLinearOffsetExpression(
    const std::vector<ResolvedOmpArraySectionDimension> &dimensions) {
  SgExpression *offset = nullptr;
  for (size_t index = 0; index < dimensions.size(); ++index) {
    SgExpression *term = buildOmpArraySectionLowerExpression(dimensions[index]);
    for (size_t trailing = index + 1; trailing < dimensions.size();
         ++trailing) {
      term = buildMultiplyOp(
          term,
          buildOmpArraySectionStorageExtentExpression(dimensions[trailing]),
          term->get_type());
    }
    offset =
        offset == nullptr ? term : buildAddOp(offset, term, offset->get_type());
  }
  return offset != nullptr ? offset : buildIntVal(0);
}

bool ompArraySectionHasNonzeroOffset(
    const std::vector<ResolvedOmpArraySectionDimension> &dimensions) {
  for (const ResolvedOmpArraySectionDimension &dimension : dimensions) {
    if (dimension.lower_omitted) {
      continue;
    }
    const SgIntVal *integer = isSgIntVal(dimension.lower);
    if (integer == nullptr || integer->get_value() != 0) {
      return true;
    }
  }
  return false;
}

bool appendUniqueMapperCandidateType(std::vector<SgType *> &candidate_types,
                                     SgType *candidate_type) {
  if (candidate_type == nullptr) {
    return false;
  }

  for (SgType *existing : candidate_types) {
    if (existing == candidate_type ||
        SageInterface::isEquivalentType(existing, candidate_type)) {
      return false;
    }
  }
  candidate_types.push_back(candidate_type);
  return true;
}

SgExpression *requireEffectiveClauseItemExpression(const SgOmpClause *clause,
                                                   SgExpression *expr) {
  if (clause == nullptr || expr == nullptr) {
    failMapperLoweringIdentity(
        "effective clause item requires a clause and expression");
  }
  if (isSgOmpMapClause(clause) != nullptr) {
    SgOmpMapItem *item = isSgOmpMapItem(expr);
    if (item == nullptr || item->get_expression() == nullptr ||
        item->get_expression()->get_parent() != item) {
      failMapperLoweringIdentity(
          "map clause item is not an exactly owned SgOmpMapItem");
    }
    return item->get_expression();
  }
  if (isSgOmpMapItem(expr) != nullptr) {
    failMapperLoweringIdentity(
        "typed map item appears outside an OpenMP map clause");
  }
  return expr;
}

std::vector<SgType *> getMapperCandidateTypes(SgExpression *expr) {
  std::vector<SgType *> candidate_types;
  if (expr == nullptr) {
    failMapperLoweringIdentity("mapped expression is null");
  }
  if (expr->get_type() == nullptr || isSgTypeUnknown(expr->get_type())) {
    failMapperLoweringIdentity("mapped expression has no exact semantic type");
  }

  appendUniqueMapperCandidateType(
      candidate_types, stripTypeAliasesAndReferences(expr->get_type()));

  std::vector<OmpArraySectionDimension> dims;
  if (collectEffectiveArraySectionDimensions(expr, dims) && !dims.empty()) {
    SgExpression *base_expr = getArraySectionBaseExpression(expr);
    if (base_expr != nullptr) {
      SgType *base_type = stripTypeAliasesAndReferences(base_expr->get_type());
      if (SgPointerType *ptr_type = isSgPointerType(base_type)) {
        appendUniqueMapperCandidateType(
            candidate_types,
            stripTypeAliasesAndReferences(ptr_type->get_base_type()));
      } else if (SgArrayType *array_type = isSgArrayType(base_type)) {
        appendUniqueMapperCandidateType(
            candidate_types,
            stripTypeAliasesAndReferences(array_type->findBaseType()));
      }
    }
  }

  return candidate_types;
}

SgOmpClause::omp_map_operator_enum
normalizeMapperMapOperator(SgOmpClause::omp_map_operator_enum op) {
  switch (op) {
  case SgOmpClause::e_omp_map_present:
  case SgOmpClause::e_omp_map_self:
  case SgOmpClause::e_omp_map_unknown:
    return SgOmpClause::e_omp_map_tofrom;
  case SgOmpClause::e_omp_map_storage:
    return SgOmpClause::e_omp_map_alloc;
  default:
    return op;
  }
}

int runtimeFlagsFromMapClauseModifiers(const SgOmpMapClause *clause) {
  if (clause == nullptr) {
    return 0;
  }

  const SgOmpClause::omp_map_modifier_enum modifiers[] = {
      clause->get_modifier1(), clause->get_modifier2(),
      clause->get_modifier3()};
  int flags = 0;
  for (SgOmpClause::omp_map_modifier_enum modifier : modifiers) {
    switch (modifier) {
    case SgOmpClause::e_omp_map_modifier_always:
      flags |= OMP_TGT_MAPTYPE_ALWAYS;
      break;
    case SgOmpClause::e_omp_map_modifier_close:
      flags |= OMP_TGT_MAPTYPE_CLOSE;
      break;
    case SgOmpClause::e_omp_map_modifier_present:
      flags |= OMP_TGT_MAPTYPE_PRESENT;
      break;
    default:
      break;
    }
  }
  return flags;
}

bool mapClauseHasModifier(const SgOmpMapClause *clause,
                          SgOmpClause::omp_map_modifier_enum modifier) {
  if (clause == nullptr) {
    return false;
  }

  return clause->get_modifier1() == modifier ||
         clause->get_modifier2() == modifier ||
         clause->get_modifier3() == modifier;
}

bool mapClauseUsesExplicitMapper(const SgOmpMapClause *clause) {
  return mapClauseHasModifier(clause, SgOmpClause::e_omp_map_modifier_mapper);
}

bool mapClauseUsesIteratorModifier(const SgOmpMapClause *clause) {
  return clause != nullptr &&
         (mapClauseHasModifier(clause,
                               SgOmpClause::e_omp_map_modifier_iterator) ||
          !clause->get_iterator_definitions().empty());
}

std::string getRequestedMapperIdentifier(const SgOmpMapClause *clause) {
  if (clause == nullptr) {
    failMapperLoweringIdentity("map clause is null");
  }
  const bool explicit_mapper = mapClauseUsesExplicitMapper(clause);
  if (explicit_mapper && clause->get_mapper_identifier() == nullptr) {
    failMapperLoweringIdentity(
        "explicit map mapper has no identifier expression");
  }
  if (!explicit_mapper && clause->get_mapper_identifier() != nullptr) {
    failMapperLoweringIdentity(
        "map clause owns a mapper identifier without a mapper modifier");
  }
  return getMapperIdentifierText(clause->get_mapper_identifier());
}

bool motionClauseUsesExplicitMapper(const SgOmpClause *motion_clause) {
  if (const SgOmpToClause *to_clause = isSgOmpToClause(motion_clause)) {
    return to_clause->get_kind() == SgOmpClause::e_omp_to_kind_mapper;
  }
  if (const SgOmpFromClause *from_clause = isSgOmpFromClause(motion_clause)) {
    return from_clause->get_kind() == SgOmpClause::e_omp_from_kind_mapper;
  }
  return false;
}

bool motionClauseUsesIterator(const SgOmpClause *motion_clause) {
  if (const SgOmpToClause *to_clause = isSgOmpToClause(motion_clause)) {
    return to_clause->get_kind() == SgOmpClause::e_omp_to_kind_iterator ||
           !to_clause->get_iterator_definitions().empty();
  }
  if (const SgOmpFromClause *from_clause = isSgOmpFromClause(motion_clause)) {
    return from_clause->get_kind() == SgOmpClause::e_omp_from_kind_iterator ||
           !from_clause->get_iterator_definitions().empty();
  }
  return false;
}

std::string getRequestedMapperIdentifier(const SgOmpClause *motion_clause) {
  if (const SgOmpToClause *to_clause = isSgOmpToClause(motion_clause)) {
    const bool explicit_mapper = motionClauseUsesExplicitMapper(to_clause);
    if (explicit_mapper && to_clause->get_mapper_identifier() == nullptr) {
      failMapperLoweringIdentity(
          "explicit to mapper has no identifier expression");
    }
    if (!explicit_mapper && to_clause->get_mapper_identifier() != nullptr) {
      failMapperLoweringIdentity(
          "to clause owns a mapper identifier without mapper kind");
    }
    return getMapperIdentifierText(to_clause->get_mapper_identifier());
  }
  if (const SgOmpFromClause *from_clause = isSgOmpFromClause(motion_clause)) {
    const bool explicit_mapper = motionClauseUsesExplicitMapper(from_clause);
    if (explicit_mapper && from_clause->get_mapper_identifier() == nullptr) {
      failMapperLoweringIdentity(
          "explicit from mapper has no identifier expression");
    }
    if (!explicit_mapper && from_clause->get_mapper_identifier() != nullptr) {
      failMapperLoweringIdentity(
          "from clause owns a mapper identifier without mapper kind");
    }
    return getMapperIdentifierText(from_clause->get_mapper_identifier());
  }
  failMapperLoweringIdentity("mapper motion clause is neither to nor from");
}

SgOmpClause::omp_map_operator_enum
decayMapperMapOperator(SgOmpClause::omp_map_operator_enum use_op,
                       SgOmpClause::omp_map_operator_enum mapper_item_op) {
  const SgOmpClause::omp_map_operator_enum normalized_use =
      normalizeMapperMapOperator(use_op);
  const SgOmpClause::omp_map_operator_enum normalized_item =
      normalizeMapperMapOperator(mapper_item_op);

  switch (normalized_use) {
  case SgOmpClause::e_omp_map_alloc:
    return normalized_item;
  case SgOmpClause::e_omp_map_to:
    switch (normalized_item) {
    case SgOmpClause::e_omp_map_alloc:
      return SgOmpClause::e_omp_map_alloc;
    case SgOmpClause::e_omp_map_to:
    case SgOmpClause::e_omp_map_from:
    case SgOmpClause::e_omp_map_tofrom:
      return SgOmpClause::e_omp_map_to;
    case SgOmpClause::e_omp_map_release:
      return SgOmpClause::e_omp_map_release;
    case SgOmpClause::e_omp_map_delete:
      return SgOmpClause::e_omp_map_delete;
    default:
      break;
    }
    break;
  case SgOmpClause::e_omp_map_from:
    switch (normalized_item) {
    case SgOmpClause::e_omp_map_alloc:
      return SgOmpClause::e_omp_map_alloc;
    case SgOmpClause::e_omp_map_to:
    case SgOmpClause::e_omp_map_from:
    case SgOmpClause::e_omp_map_tofrom:
      return SgOmpClause::e_omp_map_from;
    case SgOmpClause::e_omp_map_release:
      return SgOmpClause::e_omp_map_release;
    case SgOmpClause::e_omp_map_delete:
      return SgOmpClause::e_omp_map_delete;
    default:
      break;
    }
    break;
  case SgOmpClause::e_omp_map_tofrom:
    switch (normalized_item) {
    case SgOmpClause::e_omp_map_alloc:
      return SgOmpClause::e_omp_map_alloc;
    case SgOmpClause::e_omp_map_to:
    case SgOmpClause::e_omp_map_from:
    case SgOmpClause::e_omp_map_tofrom:
      return SgOmpClause::e_omp_map_tofrom;
    case SgOmpClause::e_omp_map_release:
      return SgOmpClause::e_omp_map_release;
    case SgOmpClause::e_omp_map_delete:
      return SgOmpClause::e_omp_map_delete;
    default:
      break;
    }
    break;
  case SgOmpClause::e_omp_map_release:
    if (normalized_item == SgOmpClause::e_omp_map_delete) {
      return SgOmpClause::e_omp_map_delete;
    }
    return SgOmpClause::e_omp_map_release;
  case SgOmpClause::e_omp_map_delete:
    return SgOmpClause::e_omp_map_delete;
  default:
    break;
  }

  MLOG_ERROR_CXX("ompLowering")
      << "Unsupported mapper map-type decay for use operator "
      << static_cast<int>(use_op) << " and mapper operator "
      << static_cast<int>(mapper_item_op);
  ROSE_ABORT();
}

int buildRuntimeMapTypeFlags(SgOmpClause::omp_map_operator_enum op,
                             int runtime_flag_bits) {
  const SgOmpClause::omp_map_operator_enum normalized_op =
      normalizeMapperMapOperator(op);
  int flags = runtime_flag_bits;

  switch (normalized_op) {
  case SgOmpClause::e_omp_map_alloc:
  case SgOmpClause::e_omp_map_release:
    return flags;
  case SgOmpClause::e_omp_map_to:
    return flags | OMP_TGT_MAPTYPE_TO;
  case SgOmpClause::e_omp_map_from:
    return flags | OMP_TGT_MAPTYPE_FROM;
  case SgOmpClause::e_omp_map_tofrom:
    return flags | OMP_TGT_MAPTYPE_TO | OMP_TGT_MAPTYPE_FROM;
  case SgOmpClause::e_omp_map_delete:
    return flags | OMP_TGT_MAPTYPE_DELETE;
  default:
    break;
  }

  MLOG_ERROR_CXX("ompLowering")
      << "Unsupported mapper runtime map operator " << static_cast<int>(op);
  ROSE_ABORT();
}

bool isImplicitBasePointerMapItem(SgStatement *anchor_stmt,
                                  SgExpression *expr) {
  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(anchor_stmt);
  if (target == nullptr || expr == nullptr) {
    return false;
  }

  if (!isPointerType(expr->get_type()) || isArraySectionReference(expr)) {
    return false;
  }

  SgVariableSymbol *base_symbol = extractClauseVariableSymbol(expr);
  if (base_symbol == nullptr) {
    return false;
  }

  return isImplicitTargetMapVariable(target, base_symbol);
}

bool isFormalMapperVarRef(SgExpression *expr,
                          const SgVariableSymbol *formal_symbol) {
  if (formal_symbol == nullptr) {
    failMapperLoweringIdentity("declare mapper formal symbol is null");
  }
  SgVarRefExp *vref = isSgVarRefExp(stripNoopCastsAndParens(expr));
  return vref != nullptr && vref->get_symbol() == formal_symbol;
}

SgExpression *materializeMapperExpression(SgExpression *template_expr,
                                          SgVariableSymbol *formal_symbol,
                                          SgExpression *actual_expr,
                                          MapperExpressionStorage &storage) {
  ROSE_ASSERT(template_expr != nullptr);
  ROSE_ASSERT(formal_symbol != nullptr);
  ROSE_ASSERT(actual_expr != nullptr);
  SgType *formal_type =
      stripTypeAliasesAndReferences(formal_symbol->get_type());
  SgType *actual_type = stripTypeAliasesAndReferences(actual_expr->get_type());
  if (formal_type == nullptr || actual_type == nullptr ||
      !SageInterface::isEquivalentType(formal_type, actual_type)) {
    failMapperLoweringIdentity(
        "mapper substitution requires the exact formal semantic type");
  }

  if (isFormalMapperVarRef(template_expr, formal_symbol)) {
    SgExpression *result = copyExpression(actual_expr);
    if (result == nullptr)
      failMapperLoweringIdentity(
          "failed to copy direct mapper actual expression");
    storage.retain(result);
    return result;
  }

  SgExpression *clone = copyExpression(template_expr);
  ROSE_ASSERT(clone != nullptr);
  storage.retain(clone);

  Rose_STL_Container<SgNode *> refs =
      NodeQuery::querySubTree(clone, V_SgVarRefExp);
  std::vector<SgVarRefExp *> formal_refs;
  formal_refs.reserve(refs.size());
  for (SgNode *node : refs) {
    SgVarRefExp *vref = isSgVarRefExp(node);
    if (vref != nullptr && vref->get_symbol() == formal_symbol) {
      formal_refs.push_back(vref);
    }
  }
  std::sort(formal_refs.begin(), formal_refs.end(),
            [](SgVarRefExp *lhs, SgVarRefExp *rhs) {
              return computeAstDepth(lhs) > computeAstDepth(rhs);
            });

  for (SgVarRefExp *formal_ref : formal_refs) {
    if (formal_ref == nullptr) {
      failMapperLoweringIdentity(
          "materialized mapper reference list contains null");
    }
    if (formal_ref->get_parent() == nullptr) {
      failMapperLoweringIdentity(
          "materialized mapper formal reference has no structural owner");
    }
    SgExpression *actual_copy = copyExpression(actual_expr);
    if (actual_copy == nullptr) {
      failMapperLoweringIdentity(
          "failed to copy mapper actual expression for substitution");
    }
    replaceExpression(formal_ref, actual_copy);
  }

  return clone;
}

ResolvedMapperInfo resolveVisibleMapperForExpression(
    SgExpression *mapped_expr, const std::string &requested_identifier,
    bool identifier_was_explicit, SgStatement *anchor_stmt) {
  ResolvedMapperInfo result;
  if (mapped_expr == nullptr || anchor_stmt == nullptr) {
    failMapperLoweringIdentity(
        "mapper resolution requires a mapped expression and anchor statement");
  }

  const std::string normalized_identifier =
      normalizeMapperIdentifierString(requested_identifier);
  const bool request_user_mapper = identifier_was_explicit &&
                                   !normalized_identifier.empty() &&
                                   normalized_identifier != "default";

  const std::vector<SgType *> candidate_types =
      getMapperCandidateTypes(mapped_expr);
  if (candidate_types.empty()) {
    failMapperLoweringIdentity(
        "mapped expression produced no exact candidate semantic type");
  }

  SgStatement *anchor = anchor_stmt;
  for (SgScopeStatement *scope = getEnclosingScope(anchor_stmt);
       scope != NULL;) {
    SgStatement *anchor_child = findDirectChildStatementInScope(anchor, scope);
    const SgStatementPtrList statements = scope->generateStatementList();
    size_t scope_match_count = 0;

    for (SgStatement *stmt : statements) {
      if (stmt == nullptr) {
        failMapperLoweringIdentity(
            "lexical scope statement list contains a null entry");
      }
      if (stmt == anchor_child) {
        break;
      }

      SgOmpDeclareMapperStatement *mapper_stmt =
          isSgOmpDeclareMapperStatement(stmt);
      if (mapper_stmt == nullptr) {
        continue;
      }

      const bool mapper_is_default =
          isDefaultDeclareMapperIdentifier(mapper_stmt->get_identifier());
      std::string mapper_identifier_text = "default";
      if (!mapper_is_default) {
        mapper_identifier_text =
            getMapperIdentifierText(mapper_stmt->get_user_defined_identifier());
      }

      if (request_user_mapper) {
        if (mapper_is_default ||
            mapper_identifier_text != normalized_identifier) {
          continue;
        }
      } else if (!mapper_is_default) {
        continue;
      }

      SgType *formal_type = stripTypeAliasesAndReferences(
          getDeclareMapperFormalType(mapper_stmt));
      ROSE_ASSERT(formal_type != nullptr);

      bool type_matches = false;
      for (SgType *candidate_type : candidate_types) {
        if (candidate_type != nullptr &&
            SageInterface::isEquivalentType(formal_type, candidate_type)) {
          type_matches = true;
          break;
        }
      }
      if (!type_matches) {
        continue;
      }

      ++scope_match_count;
      if (scope_match_count > 1) {
        MLOG_ERROR_CXX("ompLowering")
            << "Ambiguous declare mapper resolution for typed expression "
            << mapped_expr->class_name() << "@"
            << static_cast<void *>(mapped_expr) << " using identifier '"
            << (normalized_identifier.empty() ? "default"
                                              : normalized_identifier)
            << "' in scope " << scope->sage_class_name();
        ROSE_ABORT();
      }

      result.declaration = mapper_stmt;
      result.formal_symbol = getDeclareMapperFormalSymbol(mapper_stmt);
    }

    if (scope_match_count > 0) {
      return result;
    }

    anchor = isSgStatement(scope);
    SgScopeStatement *next_scope = scope->get_scope();
    if (next_scope == scope) {
      break;
    }
    scope = next_scope;
  }

  return result;
}

struct MapArgumentExpressions {
  SgExpression *mapping_expression = nullptr;
  SgExpression *mapping_base_expression = nullptr;
  SgExpression *mapping_size_expression = nullptr;
  SgExpression *mapping_type_expression = nullptr;
  bool is_literal = false;
};

// The arguments of an offloading runtime call: entries whose number is only
// known at run time, followed by single arguments
struct MapArguments {
  std::vector<ExpandedMapEntry> dynamic_entries;
  std::vector<MapArgumentExpressions> single;
};

static MapArgumentExpressions
buildMapItemExpressions(const ResolvedMapItem &item, SgScopeStatement *scope) {
  ROSE_ASSERT(item.expression != nullptr);
  ROSE_ASSERT(scope != nullptr);

  std::vector<OmpArraySectionDimension> syntax_dimensions;
  collectEffectiveArraySectionDimensions(item.expression, syntax_dimensions);

  SgExpression *base_expression =
      syntax_dimensions.empty()
          ? item.expression
          : getArraySectionBaseExpression(item.expression);
  ROSE_ASSERT(base_expression != nullptr);
  const std::vector<ResolvedOmpArraySectionDimension> dimensions =
      resolveOmpArraySectionDimensions(syntax_dimensions, base_expression,
                                       "resolved-map-item-section");

  MapArgumentExpressions result;
  int runtime_flag_bits = item.runtime_flag_bits;
  if (item.is_implicit_base_pointer)
    runtime_flag_bits |= OMP_TGT_MAPTYPE_IMPLICIT;
  if (item.is_kernel_argument)
    runtime_flag_bits |= OMP_TGT_MAPTYPE_TARGET_PARAM;
  if (item.address != nullptr) {
    result.mapping_base_expression = copyExpression(item.base);
    result.mapping_expression = copyExpression(item.address);
    result.mapping_size_expression =
        buildCastExp(copyExpression(item.size), getRuntimeInt64Type(scope));
    result.mapping_type_expression = buildIntVal(runtime_flag_bits);
    return result;
  }

  const bool treat_as_array =
      !dimensions.empty() ||
      isSgArrayType(stripTypeAliases(base_expression->get_type())) != nullptr;
  const bool is_implicit_pointer_map =
      item.is_implicit_base_pointer && !treat_as_array &&
      isPointerType(item.expression->get_type());
  if (item.use_literal_target_param) {
    ROSE_ASSERT(item.direct_variable_symbol != nullptr);
    SgInitializedName *mapping_variable =
        item.direct_variable_symbol->get_declaration();
    ROSE_ASSERT(mapping_variable != nullptr);
    SgType *mapping_variable_type = mapping_variable->get_type();
    ROSE_ASSERT(mapping_variable_type != nullptr);

    result.mapping_expression = buildLiteralTargetParamArgExpression(
        item.direct_variable_symbol, scope);
    result.mapping_base_expression = copyExpression(result.mapping_expression);
    result.mapping_size_expression =
        buildCastExp(buildSizeOfOp(mapping_variable_type,
                                   SageInterface::requireTargetSizeType(scope)),
                     getRuntimeInt64Type(scope));
  } else if (treat_as_array) {
    result.mapping_base_expression = copyExpression(base_expression);
    SgType *semantic_element_type = getOmpArraySectionElementType(
        base_expression->get_type(), dimensions.size(),
        "resolved-map-item-section");
    // The offset cast and the size are written into the program, so they
    // spell the element type as the mapped variable's declaration writes it:
    // an unnamed struct reached only through its typedef has no other
    // spelling.
    SgType *source_base_type = base_expression->get_type();
    if (SgVarRefExp *reference = isSgVarRefExp(base_expression)) {
      source_base_type =
          getExactCxxSourceType(reference->get_symbol()->get_declaration(),
                                "resolved-map-item-source-type");
    }
    SgType *element_type = getOmpArraySectionSourceElementType(
        source_base_type, semantic_element_type, dimensions.size(),
        "resolved-map-item-source-section");

    SgExpression *extent_expression =
        buildOmpArraySectionExtentExpression(dimensions);
    if (!ompArraySectionHasNonzeroOffset(dimensions)) {
      result.mapping_expression = copyExpression(base_expression);
    } else {
      SgPointerType *element_pointer_type = buildPointerType(element_type);
      result.mapping_expression = buildAddOp(
          buildCastExp(copyExpression(base_expression), element_pointer_type),
          buildOmpArraySectionLinearOffsetExpression(dimensions),
          element_pointer_type);
    }
    result.mapping_size_expression = buildCastExp(
        buildMultiplyOp(
            buildSizeOfOp(element_type,
                          SageInterface::requireTargetSizeType(scope)),
            extent_expression, SageInterface::requireTargetSizeType(scope)),
        getRuntimeInt64Type(scope));
  } else if (is_implicit_pointer_map) {
    result.mapping_base_expression = copyExpression(base_expression);
    result.mapping_expression = copyExpression(item.expression);
    result.mapping_size_expression =
        buildCastExp(buildIntVal(0), getRuntimeInt64Type(scope));
  } else {
    SgExpression *mapped_expression = copyExpression(item.expression);
    result.mapping_expression = buildExactAddressOfOp(mapped_expression);
    result.mapping_base_expression = copyExpression(result.mapping_expression);
    result.mapping_size_expression =
        buildCastExp(buildSizeOfOp(item.expression->get_type(),
                                   SageInterface::requireTargetSizeType(scope)),
                     getRuntimeInt64Type(scope));
  }

  if (item.use_literal_target_param) {
    result.is_literal = true;
    int literal_flags = OMP_TGT_MAPTYPE_TARGET_PARAM | OMP_TGT_MAPTYPE_LITERAL;
    if (item.is_implicit_target_variable) {
      literal_flags |= OMP_TGT_MAPTYPE_IMPLICIT;
    }
    result.mapping_type_expression = buildIntVal(literal_flags);
  } else if (is_implicit_pointer_map) {
    result.mapping_type_expression = buildIntVal(runtime_flag_bits);
  } else {
    result.mapping_type_expression = buildIntVal(
        buildRuntimeMapTypeFlags(item.map_operator, runtime_flag_bits));
  }
  if (item.base != nullptr) {
    SageInterface::discardAST(result.mapping_base_expression);
    result.mapping_base_expression = copyExpression(item.base);
  }

  return result;
}

// The type of a variable, or of the elements of an array
static SgType *getObjectType(SgInitializedName *variable) {
  SgType *type = Rose::AST::referencedType(variable->get_type());
  while (auto *array = isSgArrayType(Rose::AST::unspelledType(type)))
    type = array->get_base_type();
  return type;
}

static bool isDeclaredConst(SgInitializedName *variable) {
  return isConstType(getObjectType(variable));
}

// The runtime takes the addresses of all objects as `void *`.
static SgExpression *buildRuntimeAddress(SgExpression *address) {
  auto as_pointer = [address] {
    return buildCastExp(address, buildPointerType(buildVoidType()));
  };
  for (SgNode *node : NodeQuery::querySubTree(address, V_SgVarRefExp))
    if (isDeclaredConst(isSgVarRefExp(node)->get_symbol()->get_declaration()))
      return as_pointer();
  SgType *type = address->get_type();
  if (auto *pointer = isSgPointerType(stripTypeAliasesAndReferences(type)))
    type = pointer->get_base_type();
  while (true) {
    type = Rose::AST::referencedType(type);
    if (isConstType(type) || isVolatileType(type) ||
        isSgFunctionType(stripTypeAliases(type)) != nullptr)
      return as_pointer();
    auto *array = isSgArrayType(stripTypeAliases(type));
    if (array == nullptr)
      return address;
    type = array->get_base_type();
  }
}

MapArgumentExpressions
buildResolvedMapItemArgumentExpressions(const ResolvedMapItem &item,
                                        SgScopeStatement *scope) {
  MapArgumentExpressions result = buildMapItemExpressions(item, scope);
  result.mapping_expression = buildRuntimeAddress(result.mapping_expression);
  result.mapping_base_expression =
      buildRuntimeAddress(result.mapping_base_expression);
  return result;
}

void collectExpandedMapEntriesForExpression(
    SgExpression *mapped_expr, const std::string &requested_identifier,
    bool identifier_was_explicit, MapperUseKind use_kind,
    SgOmpClause::omp_map_operator_enum use_map_op, int runtime_flag_bits,
    SgStatement *anchor_stmt, std::vector<ExpandedMapEntry> &items,
    std::vector<const SgOmpDeclareMapperStatement *> &active_mappers,
    MapperExpressionStorage &storage);

void collectExpandedMapEntriesUsingResolvedMapper(
    SgExpression *mapped_expr, const ResolvedMapperInfo &resolved_mapper,
    MapperUseKind use_kind, SgOmpClause::omp_map_operator_enum use_map_op,
    int runtime_flag_bits, SgStatement *anchor_stmt,
    std::vector<ExpandedMapEntry> &items,
    std::vector<const SgOmpDeclareMapperStatement *> &active_mappers,
    MapperExpressionStorage &storage) {
  ROSE_ASSERT(mapped_expr != nullptr);
  ROSE_ASSERT(anchor_stmt != nullptr);
  ROSE_ASSERT(resolved_mapper.declaration != nullptr);

  if (resolved_mapper.formal_symbol == nullptr) {
    MLOG_ERROR_CXX("ompLowering")
        << "Declare mapper is missing a formal variable for typed expression "
        << mapped_expr->class_name() << "@" << static_cast<void *>(mapped_expr);
    ROSE_ABORT();
  }

  if (std::find(active_mappers.begin(), active_mappers.end(),
                resolved_mapper.declaration) != active_mappers.end()) {
    MLOG_ERROR_CXX("ompLowering")
        << "Recursive declare mapper expansion detected for typed expression "
        << mapped_expr->class_name() << "@" << static_cast<void *>(mapped_expr);
    ROSE_ABORT();
  }

  active_mappers.push_back(resolved_mapper.declaration);
  const SgOmpClausePtrList &mapper_clauses =
      resolved_mapper.declaration->get_clauses();
  for (SgOmpClause *clause : mapper_clauses) {
    SgOmpMapClause *mapper_clause = isSgOmpMapClause(clause);
    if (mapper_clause == nullptr) {
      MLOG_ERROR_CXX("ompLowering")
          << "Unsupported non-map clause within declare mapper: "
          << clause->class_name();
      ROSE_ABORT();
    }

    const SgOmpClause::omp_map_operator_enum mapper_item_op =
        normalizeMapperMapOperator(mapper_clause->get_operation());
    const bool keep_for_to = mapper_item_op == SgOmpClause::e_omp_map_to ||
                             mapper_item_op == SgOmpClause::e_omp_map_tofrom;
    const bool keep_for_from = mapper_item_op == SgOmpClause::e_omp_map_from ||
                               mapper_item_op == SgOmpClause::e_omp_map_tofrom;
    const SgOmpClause::omp_map_operator_enum expanded_op =
        use_kind == MapperUseKind::map_clause
            ? decayMapperMapOperator(use_map_op, mapper_item_op)
            : (use_kind == MapperUseKind::to_clause
                   ? SgOmpClause::e_omp_map_to
                   : SgOmpClause::e_omp_map_from);
    const int combined_flag_bits =
        runtime_flag_bits | runtimeFlagsFromMapClauseModifiers(mapper_clause);
    const std::string nested_requested_identifier =
        getRequestedMapperIdentifier(mapper_clause);
    const bool nested_identifier_was_explicit =
        mapClauseUsesExplicitMapper(mapper_clause);
    if (mapClauseUsesIteratorModifier(mapper_clause)) {
      MLOG_ERROR_CXX("ompLowering")
          << "Iterator-based mapper expansion is not implemented for "
          << mapper_clause->class_name() << "@"
          << static_cast<void *>(mapper_clause);
      ROSE_ABORT();
    }
    const SgExpressionPtrList &mapper_items =
        [&]() -> const SgExpressionPtrList & {
      SgExprListExp *variables = mapper_clause->get_variables();
      if (variables == nullptr || variables->get_parent() != mapper_clause ||
          variables->get_expressions().empty()) {
        failMapperLoweringIdentity(
            "declare mapper map clause has no exact nonempty variable list");
      }
      return variables->get_expressions();
    }();
    for (SgExpression *mapper_item : mapper_items) {
      ROSE_ASSERT(mapper_item != nullptr);

      SgExpression *effective_mapper_item =
          requireEffectiveClauseItemExpression(mapper_clause, mapper_item);
      if ((use_kind == MapperUseKind::to_clause && !keep_for_to) ||
          (use_kind == MapperUseKind::from_clause && !keep_for_from))
        continue;
      SgExpression *materialized_item = materializeMapperExpression(
          effective_mapper_item, resolved_mapper.formal_symbol, mapped_expr,
          storage);
      const bool is_direct_self_item = isFormalMapperVarRef(
          effective_mapper_item, resolved_mapper.formal_symbol);
      if (is_direct_self_item && !nested_identifier_was_explicit) {
        ResolvedMapItem direct_item;
        direct_item.expression = materialized_item;
        direct_item.map_operator = expanded_op;
        direct_item.runtime_flag_bits = combined_flag_bits;
        direct_item.is_implicit_base_pointer =
            isImplicitBasePointerMapItem(anchor_stmt, materialized_item);
        direct_item.direct_variable_symbol =
            getDirectResolvedMapItemVariableSymbol(materialized_item);
        ExpandedMapEntry direct_entry;
        direct_entry.direct_item = direct_item;
        items.push_back(direct_entry);
      } else {
        collectExpandedMapEntriesForExpression(
            materialized_item, nested_requested_identifier,
            nested_identifier_was_explicit, use_kind, expanded_op,
            combined_flag_bits, anchor_stmt, items, active_mappers, storage);
      }
    }
  }
  active_mappers.pop_back();
}

void collectExpandedMapEntriesForExpression(
    SgExpression *mapped_expr, const std::string &requested_identifier,
    bool identifier_was_explicit, MapperUseKind use_kind,
    SgOmpClause::omp_map_operator_enum use_map_op, int runtime_flag_bits,
    SgStatement *anchor_stmt, std::vector<ExpandedMapEntry> &items,
    std::vector<const SgOmpDeclareMapperStatement *> &active_mappers,
    MapperExpressionStorage &storage) {
  ROSE_ASSERT(mapped_expr != nullptr);
  ROSE_ASSERT(anchor_stmt != nullptr);

  ResolvedMapperInfo resolved_mapper = resolveVisibleMapperForExpression(
      mapped_expr, requested_identifier, identifier_was_explicit, anchor_stmt);
  if (resolved_mapper.declaration == nullptr) {
    const std::string normalized_identifier =
        normalizeMapperIdentifierString(requested_identifier);
    const bool requires_user_mapper = identifier_was_explicit &&
                                      !normalized_identifier.empty() &&
                                      normalized_identifier != "default";
    if (requires_user_mapper) {
      MLOG_ERROR_CXX("ompLowering")
          << "Failed to resolve mapper '" << requested_identifier
          << "' for typed expression " << mapped_expr->class_name() << "@"
          << static_cast<void *>(mapped_expr);
      ROSE_ABORT();
    }

    ResolvedMapItem direct_item;
    direct_item.expression = mapped_expr;
    direct_item.map_operator = use_map_op;
    direct_item.runtime_flag_bits = runtime_flag_bits;
    direct_item.is_implicit_base_pointer =
        isImplicitBasePointerMapItem(anchor_stmt, mapped_expr);
    direct_item.direct_variable_symbol =
        getDirectResolvedMapItemVariableSymbol(mapped_expr);
    ExpandedMapEntry direct_entry;
    direct_entry.direct_item = direct_item;
    items.push_back(direct_entry);
    return;
  }

  if (isArraySectionReference(mapped_expr)) {
    ExpandedMapEntry dynamic_entry;
    dynamic_entry.kind = ExpandedMapEntryKind::dynamic_mapper_section;
    dynamic_entry.resolved_mapper = resolved_mapper;
    dynamic_entry.section_base_expression =
        getArraySectionBaseExpression(mapped_expr);
    dynamic_entry.use_kind = use_kind;
    dynamic_entry.use_map_op = use_map_op;
    dynamic_entry.runtime_flag_bits = runtime_flag_bits;
    dynamic_entry.anchor_stmt = anchor_stmt;
    collectEffectiveArraySectionDimensions(mapped_expr,
                                           dynamic_entry.section_dimensions);
    if (dynamic_entry.section_base_expression == nullptr ||
        dynamic_entry.section_dimensions.empty()) {
      MLOG_ERROR_CXX("ompLowering")
          << "Failed to materialize mapper array-section expansion for "
          << mapped_expr->class_name() << "@"
          << static_cast<void *>(mapped_expr);
      ROSE_ABORT();
    }
    items.push_back(dynamic_entry);
    return;
  }

  collectExpandedMapEntriesUsingResolvedMapper(
      mapped_expr, resolved_mapper, use_kind, use_map_op, runtime_flag_bits,
      anchor_stmt, items, active_mappers, storage);
}

bool hasDynamicExpandedMapEntries(const std::vector<ExpandedMapEntry> &items) {
  for (const ExpandedMapEntry &item : items) {
    if (item.kind == ExpandedMapEntryKind::dynamic_mapper_section) {
      return true;
    }
  }
  return false;
}

// Entries that expand to a number of arguments that is only known at run time
// make all of them dynamic, since the order matters.
MapArguments
buildMapArguments(const std::vector<ExpandedMapEntry> &expanded_entries,
                  SgScopeStatement *scope) {
  MapArguments arguments;
  if (hasDynamicExpandedMapEntries(expanded_entries)) {
    arguments.dynamic_entries = expanded_entries;
    return arguments;
  }
  for (const ExpandedMapEntry &entry : expanded_entries) {
    MapArgumentExpressions argument =
        buildResolvedMapItemArgumentExpressions(entry.direct_item, scope);
    if (const size_t distance = entry.direct_item.object_distance) {
      const long long object = arguments.single.size() - distance + 1;
      argument.mapping_type_expression =
          buildBitOrOp(argument.mapping_type_expression,
                       buildLongLongIntVal(object << 48), buildLongLongType());
    }
    arguments.single.push_back(argument);
  }
  return arguments;
}

std::vector<ExpandedMapEntry>
collectExpandedMapItemsForClause(SgStatement *anchor_stmt,
                                 const SgOmpMapClause *map_clause,
                                 MapperExpressionStorage &storage) {
  std::vector<ExpandedMapEntry> items;
  if (anchor_stmt == nullptr) {
    failMapperLoweringIdentity("map clause lowering has no anchor statement");
  }
  if (map_clause == nullptr) {
    failMapperLoweringIdentity("map clause lowering received a null clause");
  }
  if (map_clause->get_variables() == nullptr) {
    failMapperLoweringIdentity("map clause has no exact variable list");
  }

  if (mapClauseUsesIteratorModifier(map_clause)) {
    MLOG_ERROR_CXX("ompLowering")
        << "Iterator-based map clause lowering is not implemented for "
        << map_clause->class_name() << "@"
        << static_cast<const void *>(map_clause);
    ROSE_ABORT();
  }

  const std::string requested_identifier =
      getRequestedMapperIdentifier(map_clause);
  const bool identifier_was_explicit = mapClauseUsesExplicitMapper(map_clause);
  const int runtime_flag_bits = runtimeFlagsFromMapClauseModifiers(map_clause);
  std::vector<const SgOmpDeclareMapperStatement *> active_mappers;
  const SgExpressionPtrList &variables =
      map_clause->get_variables()->get_expressions();
  for (SgExpression *expr : variables) {
    if (expr == nullptr) {
      failMapperLoweringIdentity("map clause variable list contains null");
    }
    SgExpression *effective_expr =
        requireEffectiveClauseItemExpression(map_clause, expr);
    if (effective_expr == nullptr) {
      failMapperLoweringIdentity(
          "map clause item has no exact effective expression");
    }
    collectExpandedMapEntriesForExpression(
        effective_expr, requested_identifier, identifier_was_explicit,
        MapperUseKind::map_clause, map_clause->get_operation(),
        runtime_flag_bits, anchor_stmt, items, active_mappers, storage);
  }
  return items;
}

std::vector<ExpandedMapEntry>
collectExpandedMotionItemsForClause(SgStatement *anchor_stmt,
                                    const SgOmpClause *motion_clause,
                                    MapperExpressionStorage &storage) {
  std::vector<ExpandedMapEntry> items;
  if (anchor_stmt == nullptr) {
    failMapperLoweringIdentity(
        "mapper motion clause lowering has no anchor statement");
  }
  if (motion_clause == nullptr) {
    failMapperLoweringIdentity("mapper motion clause is null");
  }

  if (motion_clause->variantT() != V_SgOmpToClause &&
      motion_clause->variantT() != V_SgOmpFromClause) {
    MLOG_ERROR_CXX("ompLowering")
        << "Unexpected motion clause in mapper expansion: "
        << motion_clause->sage_class_name();
    ROSE_ABORT();
  }

  const SgOmpVariablesClause *vars_clause =
      isSgOmpVariablesClause(motion_clause);
  if (vars_clause == nullptr) {
    failMapperLoweringIdentity(
        "mapper motion clause is not an exact variables clause");
  }
  if (vars_clause->get_variables() == nullptr) {
    failMapperLoweringIdentity(
        "mapper motion clause has no exact variable list");
  }

  if (motionClauseUsesIterator(motion_clause)) {
    MLOG_ERROR_CXX("ompLowering")
        << "Iterator-based target update lowering is not implemented for "
        << motion_clause->class_name() << "@"
        << static_cast<const void *>(motion_clause);
    ROSE_ABORT();
  }

  const std::string requested_identifier =
      getRequestedMapperIdentifier(motion_clause);
  const bool identifier_was_explicit =
      motionClauseUsesExplicitMapper(motion_clause);
  const MapperUseKind use_kind = motion_clause->variantT() == V_SgOmpToClause
                                     ? MapperUseKind::to_clause
                                     : MapperUseKind::from_clause;
  const SgOmpClause::omp_map_operator_enum use_map_op =
      use_kind == MapperUseKind::to_clause ? SgOmpClause::e_omp_map_to
                                           : SgOmpClause::e_omp_map_from;

  std::vector<const SgOmpDeclareMapperStatement *> active_mappers;
  const SgExpressionPtrList &variables =
      vars_clause->get_variables()->get_expressions();
  for (SgExpression *expr : variables) {
    if (expr == nullptr) {
      failMapperLoweringIdentity(
          "mapper motion clause variable list contains null");
    }
    SgExpression *effective_expr =
        requireEffectiveClauseItemExpression(motion_clause, expr);
    if (effective_expr == nullptr) {
      failMapperLoweringIdentity(
          "mapper motion clause item has no exact effective expression");
    }
    collectExpandedMapEntriesForExpression(
        effective_expr, requested_identifier, identifier_was_explicit, use_kind,
        use_map_op, 0, anchor_stmt, items, active_mappers, storage);
  }
  return items;
}

bool rewritePointerBasedForIndex(SgForStatement *for_loop) {
  if (for_loop == nullptr || for_loop->get_for_init_stmt() == nullptr) {
    return false;
  }

  const SgStatementPtrList &inits =
      for_loop->get_for_init_stmt()->get_init_stmt();
  if (inits.size() != 1) {
    return false;
  }

  SgExprStatement *init_stmt = isSgExprStatement(inits[0]);
  if (init_stmt == nullptr) {
    return false;
  }

  SgAssignOp *assign = isSgAssignOp(init_stmt->get_expression());
  if (assign == nullptr) {
    return false;
  }

  SgVarRefExp *pointer_ref = nullptr;
  size_t index_deref_depth = 0;
  if (!extractPointerDerefChain(assign->get_lhs_operand(), pointer_ref,
                                index_deref_depth)) {
    return false;
  }

  if (pointer_ref == nullptr || pointer_ref->get_symbol() == nullptr) {
    return false;
  }

  SgVariableSymbol *pointer_sym = pointer_ref->get_symbol();
  SgType *index_type =
      resolvePointerBaseType(pointer_sym->get_type(), index_deref_depth);
  if (index_type == nullptr) {
    return false;
  }

  static unsigned long loop_index_counter = 0;
  ++loop_index_counter;
  const std::string local_name =
      "__target_loop_index_" +
      StringUtility::numberToString(loop_index_counter);

  SgScopeStatement *scope = for_loop->get_scope();
  ROSE_ASSERT(scope != nullptr);
  SgVariableDeclaration *index_decl =
      buildVariableDeclaration(local_name, index_type, nullptr, scope);
  insertStatementBefore(for_loop, index_decl);
  SgVariableSymbol *index_sym = getFirstVarSym(index_decl);
  ROSE_ASSERT(index_sym != nullptr);

  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t derefs = NodeQuery::querySubTree(for_loop, V_SgPointerDerefExp);
  for (NodeList_t::iterator i = derefs.begin(); i != derefs.end(); ++i) {
    SgPointerDerefExp *deref = isSgPointerDerefExp(*i);
    if (deref == nullptr) {
      continue;
    }
    if (deref->get_parent() == nullptr) {
      continue;
    }
    SgVarRefExp *candidate_base = nullptr;
    size_t candidate_depth = 0;
    if (!extractPointerDerefChain(deref, candidate_base, candidate_depth)) {
      continue;
    }
    if (candidate_base->get_symbol() != pointer_sym ||
        candidate_depth != index_deref_depth) {
      continue;
    }
    replaceExpression(deref, buildVarRefExp(index_sym));
  }

  return true;
}

void rewritePointerBasedForIndices(SgForStatement *for_loop) {
  if (for_loop == nullptr) {
    return;
  }
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t loops = NodeQuery::querySubTree(for_loop, V_SgForStatement);
  for (NodeList_t::iterator i = loops.begin(); i != loops.end(); ++i) {
    rewritePointerBasedForIndex(isSgForStatement(*i));
  }
}

static std::string toLowerCopy(const std::string &input) {
  std::string lowered(input);
  std::transform(lowered.begin(), lowered.end(), lowered.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return lowered;
}

static bool isOpenMPPragmaText(const std::string &raw_text) {
  const std::string text = toLowerCopy(trimCopy(raw_text));
  if (text.empty())
    return false;

  if (text == "omp")
    return true;

  if (text.rfind("omp ", 0) == 0 || text.rfind("omp\t", 0) == 0 ||
      text.rfind("omp\n", 0) == 0 || text.rfind("omp\r", 0) == 0) {
    return true;
  }

  return false;
}

static void removeOpenMPPragmaDeclarations(SgNode *root) {
  if (root == nullptr)
    return;

  Rose_STL_Container<SgNode *> pragmas =
      NodeQuery::querySubTree(root, V_SgPragmaDeclaration);
  std::vector<SgPragmaDeclaration *> to_remove;
  for (Rose_STL_Container<SgNode *>::const_iterator it = pragmas.begin();
       it != pragmas.end(); ++it) {
    SgPragmaDeclaration *pragma_decl = isSgPragmaDeclaration(*it);
    if (pragma_decl == nullptr)
      continue;
    SgPragma *pragma = pragma_decl->get_pragma();
    if (pragma == nullptr)
      continue;
    if (!isOpenMPPragmaText(pragma->get_pragma()))
      continue;

    SgNode *auxiliary_member = pragma_decl;
    std::unordered_set<SgNode *> owner_chain;
    while (auxiliary_member != nullptr &&
           auxiliary_member->get_parent() != nullptr &&
           isSgAuxiliaryDeclarationList(auxiliary_member->get_parent()) ==
               nullptr) {
      if (!owner_chain.insert(auxiliary_member).second) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[pragma-retirement-owner]: pragma=%p has a "
                "cyclic structural owner chain\n",
                static_cast<void *>(pragma_decl));
        ROSE_ABORT();
      }
      auxiliary_member = auxiliary_member->get_parent();
    }
    if (auxiliary_member != nullptr) {
      SgAuxiliaryDeclarationList *auxiliary =
          isSgAuxiliaryDeclarationList(auxiliary_member->get_parent());
      if (auxiliary != nullptr) {
        SgDeclarationStatement *semantic_declaration =
            isSgDeclarationStatement(auxiliary_member);
        SgScopeStatement *semantic_scope =
            isSgScopeStatement(auxiliary->get_parent());
        if (semantic_declaration == nullptr || semantic_scope == nullptr ||
            semantic_scope->get_auxiliary_declarations() != auxiliary ||
            std::count(auxiliary->get_declarations().begin(),
                       auxiliary->get_declarations().end(),
                       semantic_declaration) != 1) {
          fprintf(stderr,
                  "REX_OMP_INVARIANT[pragma-retirement-owner]: pragma=%p "
                  "auxiliary=%p member=%p scope=%p has no exact semantic "
                  "non-output owner\n",
                  static_cast<void *>(pragma_decl),
                  static_cast<void *>(auxiliary),
                  static_cast<void *>(semantic_declaration),
                  static_cast<void *>(semantic_scope));
          ROSE_ABORT();
        }
        continue;
      }
    }

    if (pragma_decl->get_parent() == nullptr) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[pragma-retirement-owner]: lexical pragma=%p "
              "is detached\n",
              static_cast<void *>(pragma_decl));
      ROSE_ABORT();
    }
    if (isOpenMPPragmaText(pragma->get_pragma()))
      to_remove.push_back(pragma_decl);
  }

  for (std::vector<SgPragmaDeclaration *>::const_iterator it =
           to_remove.begin();
       it != to_remove.end(); ++it) {
    SageInterface::removeStatement(*it, true);
  }
}

void rewriteCudaSiblingIncludeDirectives(
    AttachedPreprocessingInfoType *attached,
    const std::filesystem::path &source_dir) {
  if (attached == nullptr) {
    return;
  }

  for (AttachedPreprocessingInfoType::iterator it = attached->begin();
       it != attached->end(); ++it) {
    PreprocessingInfo *info = *it;
    if (info == nullptr ||
        info->getTypeOfDirective() !=
            PreprocessingInfo::CpreprocessorIncludeDeclaration) {
      continue;
    }

    const std::string include_text = info->getString();
    const std::size_t include_pos = include_text.find("#include");
    if (include_pos == std::string::npos) {
      continue;
    }

    const std::size_t quote_begin = include_text.find('"', include_pos);
    if (quote_begin == std::string::npos) {
      continue;
    }
    const std::size_t quote_end = include_text.find('"', quote_begin + 1);
    if (quote_end == std::string::npos || quote_end <= quote_begin + 1) {
      continue;
    }

    const std::string include_name =
        include_text.substr(quote_begin + 1, quote_end - quote_begin - 1);
    std::filesystem::path include_path(include_name);
    if (include_path.extension() != ".c") {
      continue;
    }

    std::filesystem::path cuda_path(include_path);
    cuda_path.replace_extension(".cu");

    std::error_code ec;
    if (!std::filesystem::exists(source_dir / cuda_path, ec) || ec) {
      continue;
    }

    info->setString(include_text.substr(0, quote_begin + 1) +
                    cuda_path.generic_string() +
                    include_text.substr(quote_end));
  }
}

void rewriteCudaSiblingIncludesInOutlinedFile(
    SgSourceFile *new_file, const std::filesystem::path &source_path) {
  if (new_file == nullptr) {
    return;
  }

  const std::filesystem::path source_dir =
      source_path.has_parent_path() ? source_path.parent_path()
                                    : std::filesystem::current_path();

  if (SgGlobal *global = new_file->get_globalScope()) {
    rewriteCudaSiblingIncludeDirectives(global->getAttachedPreprocessingInfo(),
                                        source_dir);
  }

  Rose_STL_Container<SgNode *> located_nodes =
      NodeQuery::querySubTree(new_file, V_SgLocatedNode);
  for (Rose_STL_Container<SgNode *>::const_iterator it = located_nodes.begin();
       it != located_nodes.end(); ++it) {
    if (SgLocatedNode *located = isSgLocatedNode(*it)) {
      rewriteCudaSiblingIncludeDirectives(
          located->getAttachedPreprocessingInfo(), source_dir);
    }
  }
}

void prependGlobalDeclPreservingLeadingPreproc(SgStatement *decl,
                                               SgGlobal *global_scope) {
  ROSE_ASSERT(decl != nullptr);
  ROSE_ASSERT(global_scope != nullptr);

  SgDeclarationStatementPtrList &declarations =
      global_scope->get_declarations();
  SgEmptyDeclaration *last_preprocessing_anchor = nullptr;
  // The anchors of a file come first among its own declarations. Those of the
  // included headers are ahead of them.
  std::set<int> files_with_declarations;
  for (SgDeclarationStatement *declaration : declarations) {
    const int file = declaration->get_file_info()->get_physical_file_id();
    SgEmptyDeclaration *anchor = isSgEmptyDeclaration(declaration);
    const bool is_preprocessing_anchor =
        anchor != nullptr &&
        anchor->get_lexical_role() ==
            SgEmptyDeclaration::e_empty_declaration_preprocessing_anchor;
    if (!is_preprocessing_anchor) {
      files_with_declarations.insert(file);
      continue;
    }
    anchor->validate_lexical_role();
    if (files_with_declarations.count(file) != 0 ||
        anchor->get_parent() != global_scope ||
        anchor->get_scope() != global_scope ||
        std::count(declarations.begin(), declarations.end(), anchor) != 1) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[global-preprocessing-anchor]: "
              "global=%p anchor=%p is non-leading or lacks one exact lexical "
              "owner\n",
              static_cast<void *>(global_scope), static_cast<void *>(anchor));
      ROSE_ABORT();
    }
    last_preprocessing_anchor = anchor;
  }

  if (last_preprocessing_anchor != nullptr) {
    SageInterface::insertStatementAfter(last_preprocessing_anchor, decl,
                                        /*autoMovePreprocessingInfo=*/false);
    return;
  }

  if (SgStatement *first_stmt = SageInterface::getFirstStatement(global_scope);
      first_stmt != nullptr) {
    SageInterface::insertStatementBefore(first_stmt, decl,
                                         /*autoMovePreprocessingInfo=*/true);
  } else {
    SageInterface::prependStatement(decl, global_scope);
  }
}

// The directives that call the offloading runtime
const std::initializer_list<VariantT> kOffloadDirectives = {
    V_SgOmpTargetStatement,
    V_SgOmpTargetTeamsStatement,
    V_SgOmpTargetParallelStatement,
    V_SgOmpTargetDataStatement,
    V_SgOmpTargetEnterDataStatement,
    V_SgOmpTargetExitDataStatement,
    V_SgOmpTargetUpdateStatement,
    V_SgOmpTargetTeamsDistributeStatement,
    V_SgOmpTargetParallelForStatement,
    V_SgOmpTargetTeamsDistributeParallelForStatement};

// The OpenMP statements of a file, without those in context selectors, and
// their clauses.  A declare simd directive stays in the output: It asks the
// compiler of the generated program for more versions of a function.
struct OpenMPNodes {
  std::vector<SgNode *> directives;
  std::vector<SgOmpClause *> clauses;
};

OpenMPNodes collectOpenMPNodes(SgSourceFile *file) {
  ROSE_ASSERT(file != nullptr);
  OpenMPNodes result;
  // An operand of + stands for its derived kinds only as a VariantVector.
  const VariantVector kinds =
      VariantVector(V_SgOmpExecStatement) + VariantVector(V_SgOmpClause) +
      V_SgOmpThreadprivateStatement + V_SgOmpAllocateStatement +
      V_SgOmpRequiresStatement + V_SgOmpTaskwaitStatement +
      V_SgOmpDeclareVariantStatement + V_SgOmpBeginDeclareVariantStatement;
  for (SgNode *node : NodeQuery::querySubTree(file, kinds)) {
    if (SgOmpClause *clause = isSgOmpClause(node)) {
      if (isSgOmpDeclareSimdStatement(clause->get_parent()) == nullptr)
        result.clauses.push_back(clause);
    } else if (!isOmpContextSelectorMetadataDirective(node))
      result.directives.push_back(node);
  }
  return result;
}
} // namespace

// const cache data;  struct cache { mutable int uses; };
static bool hasMutableMember(SgType *type) {
  auto *record = isSgClassType(Rose::AST::unspelledType(type));
  if (record == nullptr)
    return false;
  auto *declaration = isSgClassDeclaration(
      record->get_declaration()->get_definingDeclaration());
  if (declaration == nullptr)
    return false;
  SgClassDefinition *definition = declaration->get_definition();
  for (SgBaseClass *base : definition->get_inheritances())
    if (base->get_base_class() != nullptr &&
        hasMutableMember(base->get_base_class()->get_type()))
      return true;
  for (SgNode *node :
       NodeQuery::querySubTree(definition, V_SgVariableDeclaration)) {
    auto *declaration = isSgVariableDeclaration(node);
    if (declaration->get_scope() != definition || isStatic(declaration))
      continue;
    SgInitializedName *member = declaration->get_variables().front();
    // const node &parent;  isn't a part of the object.
    if (!isReferenceType(Rose::AST::unspelledType(member->get_type())) &&
        (isMutable(member) || hasMutableMember(getObjectType(member))))
      return true;
  }
  return false;
}

bool OmpSupport::isConstant(SgInitializedName *variable) {
  SgType *type = getObjectType(variable);
  return isDeclaredConst(variable) && !isVolatileType(type) &&
         !hasMutableMember(type);
}

bool OmpSupport::isScalarOrEnum(SgType *type) {
  return isSgEnumType(stripTypeAliases(type)) != nullptr ||
         SageInterface::isScalarType(type);
}

bool canUseLiteralTargetParam(const SgOmpClauseBodyStatement *target,
                              SgVariableSymbol *var_sym,
                              SgOmpClause::omp_map_operator_enum map_operator) {
  if (target == NULL || var_sym == NULL) {
    return false;
  }

  SgType *type = stripTypeAliasesAndReferences(var_sym->get_type());
  if (type == NULL || !isScalarOrEnum(type) || isPointerType(type)) {
    return false;
  }

  const SgOmpClause::omp_map_operator_enum normalized_op =
      normalizeMapperMapOperator(map_operator);
  if (normalized_op == SgOmpClause::e_omp_map_from ||
      normalized_op == SgOmpClause::e_omp_map_tofrom)
    return false;

  const unsigned pointer_bits = requireTargetDefaultPointerSizeBits(target);
  return SageInterface::requireTargetScalarSizeBits(type, target) <=
         pointer_bits;
}

static void
rebuildOutlinedFunctionSyntaxType(SgFunctionDeclaration *function,
                                  SgFunctionParameterList *syntax_parameters) {
  SgFunctionType *old_type =
      function != NULL ? function->get_type_syntax() : NULL;
  SgFunctionParameterTypeList *old_arguments =
      old_type != NULL ? old_type->get_argument_list() : NULL;
  if (function == NULL || syntax_parameters == NULL ||
      syntax_parameters == function->get_parameterList() ||
      syntax_parameters->get_parent() != function || old_type == NULL ||
      !function->get_type_syntax_is_available() ||
      old_type->get_parent() != function || old_arguments == NULL ||
      old_arguments->get_parent() != old_type) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[function-syntax-rebuild]: function=%p "
            "syntax-parameters=%p old-type=%p has no exact declaration-local "
            "syntax transaction\n",
            static_cast<void *>(function),
            static_cast<void *>(syntax_parameters),
            static_cast<void *>(old_type));
    ROSE_ABORT();
  }

  auto *arguments = new SgFunctionParameterTypeList();
  for (SgInitializedName *parameter : syntax_parameters->get_args()) {
    if (parameter == NULL || parameter->get_type() == NULL ||
        parameter->get_parent() != syntax_parameters) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[function-syntax-rebuild]: source "
              "parameter is null, untyped, or structurally detached\n");
      ROSE_ABORT();
    }
    arguments->append_argument(
        SageInterface::typeForNewOwner(parameter->get_type()));
  }
  SgFunctionType *new_type = new SgFunctionType(
      old_type->get_return_type(), old_type->get_has_ellipses(), arguments,
      SgFunctionType::e_exception_none, nullptr, SgTypePtrList{},
      std::vector<bool>{}, nullptr, nullptr, false, false, nullptr,
      old_type->get_has_prototype());
  ROSE_ASSERT(new_type->get_argument_list() == arguments &&
              arguments->get_parent() == new_type);
  if (new_type->get_argument_list()->get_arguments().size() !=
      syntax_parameters->get_args().size()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[function-syntax-rebuild]: rebuilt "
            "syntax type has no exact parameter arity\n");
    ROSE_ABORT();
  }

  function->set_type_syntax(NULL);
  function->set_type_syntax_is_available(false);
  old_type->set_argument_list(NULL);
  old_type->set_parent(NULL);
  old_arguments->set_parent(NULL);
  SageInterface::deleteAST(
      old_arguments, SageInterface::DeleteAstMode::kSkipExternalReferences);
  delete old_type;

  new_type->set_parent(function);
  function->set_type_syntax(new_type);
  function->set_type_syntax_is_available(true);
  if (function->get_type_syntax() != new_type ||
      !function->get_type_syntax_is_available() ||
      new_type->get_parent() != function) {
    ROSE_ABORT();
  }
}

static void retireOutlinedFunctionSyntaxType(SgFunctionDeclaration *function) {
  if (function == NULL || function->get_type_syntax() == NULL) {
    return;
  }
  SgFunctionType *syntax_type = function->get_type_syntax();
  SgFunctionParameterTypeList *arguments = syntax_type->get_argument_list();
  SgFunctionParameterList *syntax_parameters =
      function->get_parameterList_syntax();
  if (!function->get_type_syntax_is_available() ||
      syntax_type->get_parent() != function || arguments == NULL ||
      arguments->get_parent() != syntax_type ||
      (syntax_parameters != NULL &&
       (syntax_parameters == function->get_parameterList() ||
        syntax_parameters->get_parent() != function ||
        syntax_parameters->get_args().size() !=
            arguments->get_arguments().size()))) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[function-syntax-retire]: function=%p "
            "syntax=%p arguments=%p parameters=%p has no exact "
            "declaration-local syntax transaction\n",
            static_cast<void *>(function), static_cast<void *>(syntax_type),
            static_cast<void *>(arguments),
            static_cast<void *>(syntax_parameters));
    ROSE_ABORT();
  }
  function->set_type_syntax(NULL);
  function->set_type_syntax_is_available(false);
  function->set_parameterList_syntax(NULL);
  syntax_type->set_argument_list(NULL);
  syntax_type->set_parent(NULL);
  arguments->set_parent(NULL);
  if (syntax_parameters != NULL)
    syntax_parameters->set_parent(NULL);
  SageInterface::deleteAST(
      arguments, SageInterface::DeleteAstMode::kSkipExternalReferences);
  delete syntax_type;
  if (syntax_parameters != NULL) {
    SageInterface::deleteAST(
        syntax_parameters,
        SageInterface::DeleteAstMode::kSkipExternalReferences);
  }
  if (function->get_type_syntax() != NULL ||
      function->get_type_syntax_is_available() ||
      function->get_parameterList_syntax() != NULL) {
    ROSE_ABORT();
  }
}

// The runtime passes the launch arguments by position. `argument_captures` are
// the captured variables in this order.
static void lowerTargetKernelParameters(
    SgFunctionDeclaration *outlined_func,
    const std::vector<const SgVariableSymbol *> &argument_captures,
    const ASTtools::VarSymSet_t &literal_syms,
    const Outliner::OutlinedFunctionParameterBindings &parameter_bindings) {
  ROSE_ASSERT(outlined_func != NULL);

  SgFunctionDefinition *func_def = outlined_func->get_definition();
  ROSE_ASSERT(func_def != NULL);
  SgBasicBlock *body = func_def->get_body();
  ROSE_ASSERT(body != NULL);

  // LLVM's __tgt_target_kernel ABI prepends a hidden kernel-launch-environment
  // parameter even for bare kernels. Add it explicitly so REX-generated CUDA
  // kernels match the runtime's argument layout.
  SgFunctionParameterList *params = outlined_func->get_parameterList();
  ROSE_ASSERT(params != NULL);
  SgFunctionParameterList *syntax_params =
      outlined_func->get_parameterList_syntax();
  SgFunctionType *syntax_type = outlined_func->get_type_syntax();
  SgFunctionParameterTypeList *syntax_argument_types =
      syntax_type != NULL ? syntax_type->get_argument_list() : NULL;
  if (syntax_params != NULL && syntax_params != params &&
      (syntax_params->get_parent() != outlined_func ||
       syntax_params->get_args().size() != params->get_args().size() ||
       syntax_type == NULL || !outlined_func->get_type_syntax_is_available() ||
       syntax_type->get_parent() != outlined_func ||
       syntax_argument_types == NULL ||
       syntax_argument_types->get_parent() != syntax_type ||
       syntax_argument_types->get_arguments().size() !=
           syntax_params->get_args().size())) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[literal-parameter-syntax]: outlined "
            "function has inconsistent semantic and source parameter "
            "surfaces\n");
    ROSE_ABORT();
  }
  SgFunctionDeclaration *nondef_decl =
      isSgFunctionDeclaration(outlined_func->get_firstNondefiningDeclaration());
  ROSE_ASSERT(nondef_decl != nullptr && nondef_decl != outlined_func);
  SgFunctionParameterList *canonical_params = nondef_decl->get_parameterList();
  ROSE_ASSERT(canonical_params != nullptr && canonical_params != params);
  ROSE_ASSERT(canonical_params->get_args().size() == params->get_args().size());
  ROSE_ASSERT(parameter_bindings.size() == params->get_args().size());
  std::set<SgInitializedName *> literal_parameters;
  for (const SgVariableSymbol *capture : literal_syms) {
    ROSE_ASSERT(capture != nullptr);
    auto binding = parameter_bindings.find(capture);
    ROSE_ASSERT(binding != parameter_bindings.end());
    ROSE_ASSERT(binding->second != nullptr &&
                binding->second->get_parent() == params);
    ROSE_ASSERT(literal_parameters.insert(binding->second).second);
  }
  for (const auto &binding : parameter_bindings) {
    ROSE_ASSERT(binding.first != nullptr && binding.second != nullptr);
    ROSE_ASSERT(binding.second->get_parent() == params);
    ROSE_ASSERT(std::count(params->get_args().begin(), params->get_args().end(),
                           binding.second) == 1);
  }

  std::vector<size_t> positions;
  for (const SgVariableSymbol *capture : argument_captures) {
    const auto binding = parameter_bindings.find(capture);
    ROSE_ASSERT(binding != parameter_bindings.end());
    const SgInitializedNamePtrList &arguments = params->get_args();
    positions.push_back(
        std::find(arguments.begin(), arguments.end(), binding->second) -
        arguments.begin());
  }
  if (positions.size() != params->get_args().size()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[kernel-arguments]: the kernel %s has "
            "%zu parameters, but the launch has %zu arguments for them\n",
            outlined_func->get_name().str(), params->get_args().size(),
            positions.size());
    ROSE_ABORT();
  }
  for (SgFunctionParameterList *surface : std::set<SgFunctionParameterList *>{
           params, canonical_params, syntax_params}) {
    if (surface == nullptr)
      continue;
    const SgInitializedNamePtrList sorted_by_name = surface->get_args();
    for (size_t i = 0; i < positions.size(); ++i)
      surface->get_args()[i] = sorted_by_name[positions[i]];
  }

  SgInitializedName *kernel_launch_env_param = buildInitializedName(
      "__rex_kernel_launch_env", buildPointerType(buildVoidType()));
  prependArg(params, kernel_launch_env_param);
  auto prepend_parameter_surface = [&](SgFunctionParameterList *surface,
                                       SgFunctionDeclaration *owner) {
    SgInitializedName *parameter =
        owner == nondef_decl
            ? buildSemanticInitializedName(kernel_launch_env_param->get_name(),
                                           kernel_launch_env_param->get_type())
            : buildInitializedName(kernel_launch_env_param->get_name(),
                                   kernel_launch_env_param->get_type());
    prependArg(surface, parameter);
    ROSE_ASSERT(parameter->get_parent() == surface);
  };
  prepend_parameter_surface(canonical_params, nondef_decl);
  if (syntax_params != nullptr && syntax_params != params)
    prepend_parameter_surface(syntax_params, outlined_func);

  std::vector<SgStatement *> original_body_stmts = body->get_statements();
  const SgInitializedNamePtrList &param_args = params->get_args();
  for (size_t parameter_index = 0; parameter_index < param_args.size();
       ++parameter_index) {
    SgInitializedName *param = param_args[parameter_index];
    ROSE_ASSERT(param != nullptr);
    if (literal_parameters.count(param) == 0)
      continue;

    SgType *original_type = stripTypeAliasesAndReferences(param->get_type());
    ROSE_ASSERT(original_type != NULL);

    SgVariableSymbol *param_sym =
        isSgVariableSymbol(param->get_symbol_from_symbol_table());
    ROSE_ASSERT(param_sym != NULL);

    SgType *transport_type = SageInterface::requireTargetSizeType(body);
    bool transport_unsigned;
    unsigned transport_width;
    requireTargetIntegerDomain(transport_type, body, transport_unsigned,
                               transport_width);
    ROSE_ASSERT(transport_unsigned &&
                transport_width == requireTargetDefaultPointerSizeBits(body));
    param->set_type(transport_type);
    if (syntax_params != NULL && syntax_params != params) {
      if (parameter_index >= syntax_params->get_args().size() ||
          syntax_params->get_args()[parameter_index] == NULL ||
          syntax_params->get_args()[parameter_index]->get_parent() !=
              syntax_params) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[literal-parameter-syntax]: "
                "literal parameter '%s' has no exact source-surface pair\n",
                param->get_name().getString().c_str());
        ROSE_ABORT();
      }
      syntax_params->get_args()[parameter_index]->set_type(transport_type);
    }

    SgInitializedName *canonical_param =
        canonical_params->get_args()[parameter_index];
    ROSE_ASSERT(canonical_param != nullptr &&
                canonical_param->get_parent() == canonical_params);
    canonical_param->set_type(transport_type);

    std::string shadow_name = param->get_name().getString() + "__rex_value";
    SgVariableDeclaration *shadow_decl =
        buildVariableDeclaration(shadow_name, original_type, NULL, body);
    prependStatement(shadow_decl, body);
    SgVariableSymbol *shadow_sym = getFirstVarSym(shadow_decl);
    ROSE_ASSERT(shadow_sym != NULL);

    SgExpression *shadow_reference = buildVarRefExp(shadow_sym);
    SgExpression *parameter_reference = buildVarRefExp(param_sym);
    SgExprListExp *memcpy_args = buildExprListExp(
        buildExactAddressOfOp(shadow_reference),
        buildExactAddressOfOp(parameter_reference),
        buildSizeOfOp(original_type,
                      SageInterface::requireTargetSizeType(body)));
    SgExprStatement *memcpy_stmt = buildFunctionCallStmt(
        "__builtin_memcpy", buildPointerType(buildVoidType()), memcpy_args,
        body);
    insertStatementAfter(shadow_decl, memcpy_stmt);

    for (std::vector<SgStatement *>::const_iterator stmt_it =
             original_body_stmts.begin();
         stmt_it != original_body_stmts.end(); ++stmt_it) {
      SgStatement *stmt = *stmt_it;
      ROSE_ASSERT(stmt != nullptr);
      Rose_STL_Container<SgNode *> refs =
          NodeQuery::querySubTree(stmt, V_SgVarRefExp);
      for (Rose_STL_Container<SgNode *>::const_iterator ref_it = refs.begin();
           ref_it != refs.end(); ++ref_it) {
        SgVarRefExp *ref = isSgVarRefExp(*ref_it);
        ROSE_ASSERT(ref != nullptr && ref->get_symbol() != nullptr);
        if (ref->get_symbol() == param_sym) {
          rebindTransformedVariableReference(ref, param_sym, shadow_sym,
                                             "literal-target-parameter-shadow");
        }
      }
    }
  }
  outlined_func->set_type(
      buildFunctionType(outlined_func->get_type()->get_return_type(), params));
  nondef_decl->set_type(outlined_func->get_type());
  if (syntax_params != NULL && syntax_params != params)
    rebuildOutlinedFunctionSyntaxType(outlined_func, syntax_params);
}

static void recordTargetKernelLaunchBounds(SgFunctionDeclaration *outlined_func,
                                           SgExpression *launch_bounds) {
  if (outlined_func == NULL) {
    fprintf(stderr, "REX_OMP_LOWERING_INVARIANT[cuda-launch-bounds]: outlined "
                    "function is null\n");
    ROSE_ABORT();
  }
  if (launch_bounds == NULL) {
    return;
  }
  if (outlined_func->get_cuda_launch_bounds_expression() != nullptr) {
    fprintf(stderr, "REX_OMP_LOWERING_INVARIANT[cuda-launch-bounds]: outlined "
                    "function already owns launch bounds\n");
    ROSE_ABORT();
  }
  if (launch_bounds->get_parent() != nullptr ||
      !SgFunctionDeclaration::cuda_launch_bounds_operands_are_valid(
          launch_bounds)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[cuda-launch-bounds]: num_threads has "
            "no exact detached, typed ownership payload\n");
    ROSE_ABORT();
  }
  outlined_func->set_cuda_launch_bounds_expression(launch_bounds);
  launch_bounds->set_parent(outlined_func);
  outlined_func->validate_cuda_launch_bounds_expression();
}

static int computeMaxNestedForDepth(SgNode *node) {
  if (node == NULL) {
    return 0;
  }

  int best_depth = 0;
  if (SgForStatement *for_stmt = isSgForStatement(node)) {
    best_depth = 1 + computeMaxNestedForDepth(for_stmt->get_loop_body());
  }

  SgNodePtrList children = node->get_traversalSuccessorContainer();
  for (SgNodePtrList::const_iterator child_it = children.begin();
       child_it != children.end(); ++child_it) {
    best_depth = std::max(best_depth, computeMaxNestedForDepth(*child_it));
  }

  return best_depth;
}

namespace {

[[noreturn]] void failOutlinedClauseRecord(const char *detail,
                                           const SgNode *directive,
                                           const SgNode *payload) {
  fprintf(stderr,
          "REX_OMP_LOWERING_INVARIANT[outlined-clause-copy-record]: "
          "directive=%p type=%s payload=%p type=%s %s\n",
          static_cast<const void *>(directive),
          directive != nullptr ? directive->sage_class_name() : "<null>",
          static_cast<const void *>(payload),
          payload != nullptr ? payload->sage_class_name() : "<null>", detail);
  ROSE_ABORT();
}

} // namespace

SgExpression *OmpSupport::buildClauseVariableValue(SgVariableSymbol *symbol) {
  SgExpression *value = buildVarRefExp(symbol);
  for (size_t depth = Outliner::capturedValueDepth(symbol->get_declaration());
       depth > 0; --depth) {
    auto *pointer =
        isSgPointerType(stripTypeAliasesAndReferences(value->get_type()));
    ROSE_ASSERT(pointer != nullptr);
    value = buildPointerDerefExp(value, pointer->get_base_type());
    value->set_need_paren(true);
  }
  return value;
}

struct KmpcGlobalTidSourceContext {
  std::string enclosing_function_name;
  int source_physical_file_id;
  int source_line;
};

static KmpcGlobalTidSourceContext
require_kmpc_global_tid_source_context(SgNode *);

static void attach_kmpc_source_context(
    SgNode *directive, const KmpcGlobalTidSourceContext &source,
    SgOmpExecStatement::runtime_source_origin_enum origin) {
  auto *statement = isSgOmpExecStatement(directive);
  ROSE_ASSERT(statement != nullptr);
  statement->initialize_runtime_source_context(source.enclosing_function_name,
                                               source.source_physical_file_id,
                                               source.source_line, origin);
}

void OmpSupport::preserveSourceContext(SgOmpExecStatement *directive) {
  if (directive == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[kmpc-source-context]: cannot preserve "
            "runtime source context for a null directive\n");
    ROSE_ABORT();
  }
  if (directive->get_runtime_source_origin() !=
      SgOmpExecStatement::e_runtime_source_unavailable) {
    require_kmpc_global_tid_source_context(directive);
    return;
  }
  attach_kmpc_source_context(directive,
                             require_kmpc_global_tid_source_context(directive),
                             SgOmpExecStatement::e_runtime_source_directive);
}

static SgVariableDeclaration *
get_kmpc_global_tid(const KmpcGlobalTidSourceContext &, SgScopeStatement *);
// move the outlined function to a separate file

static SgFunctionDeclaration *move_outlined_function(SgFunctionDeclaration *,
                                                     SgSourceFile *);
std::vector<SgFunctionDeclaration *> *outlined_function_list = NULL;
std::vector<SgDeclarationStatement *> *outlined_struct_list = NULL;

std::vector<SgFunctionDeclaration *> *target_outlined_function_list = NULL;
static std::map<SgFunctionDeclaration *, SgFunctionDeclaration *>
    target_outlined_source_function;
std::vector<SgDeclarationStatement *> *target_outlined_struct_list = NULL;
static void post_processing(SgSourceFile *);
static SgSourceFile *generate_outlined_function_file(SgFunctionDeclaration *,
                                                     std::string);
static unsigned int kmpc_global_tid_counter = 0;

static SgSourceFile *cpu_outlined_file = NULL;

namespace OmpSupport {
bool enable_accelerator = false; /* default is to not recognize and lowering
                                    OpenMP accelerator directives */
bool enable_debugging = false;   /* default is not to debug the process */

struct GpuReductionBinding {
  SgVariableDeclaration *buffer;
  SgInitializedName *source;
  SgOmpClause::omp_reduction_identifier_enum operation;
};

struct GpuOffloadLoweringContext {
  // The captured variables in the order of the launch arguments for them
  std::vector<const SgVariableSymbol *> argument_captures;
  std::vector<GpuReductionBinding> reductions;
  SgVariableDeclaration *num_blocks = nullptr;
  ASTtools::VarSymSet_t literal_target_param_syms;
  std::vector<SgVariableDeclaration *> semantic_device_placeholders;
};

class ExactVariableSymbolReferenceCollector : public ROSE_VisitTraversal {
public:
  explicit ExactVariableSymbolReferenceCollector(SgVariableSymbol *symbol)
      : symbol_(symbol) {}

  void visit(SgNode *node) override {
    SgVarRefExp *reference = isSgVarRefExp(node);
    if (reference != NULL && reference->get_symbol() == symbol_)
      references_.push_back(reference);
  }

  std::vector<SgVarRefExp *> collect() {
    traverseMemoryPool();
    return references_;
  }

private:
  SgVariableSymbol *symbol_;
  std::vector<SgVarRefExp *> references_;
};

static void
retireConsumedTargetDevicePlaceholders(GpuOffloadLoweringContext &offload_ctx) {
  std::unordered_set<SgVariableDeclaration *> seen;
  for (SgVariableDeclaration *declaration :
       offload_ctx.semantic_device_placeholders) {
    if (declaration == NULL || !SgNode::isLiveNode(declaration) ||
        !seen.insert(declaration).second) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[device-placeholder-retirement]: "
              "placeholder=%p is null, dead, or duplicated\n",
              static_cast<void *>(declaration));
      ROSE_ABORT();
    }
    SgAuxiliaryDeclarationList *owner =
        isSgAuxiliaryDeclarationList(declaration->get_parent());
    SgScopeStatement *scope =
        owner != NULL ? isSgScopeStatement(owner->get_parent()) : NULL;
    SgInitializedName *name = getFirstInitializedName(declaration);
    SgVariableSymbol *symbol =
        name != NULL && scope != NULL
            ? isSgVariableSymbol(scope->find_symbol_from_declaration(name))
            : NULL;
    if (owner == NULL || scope == NULL ||
        scope->get_auxiliary_declarations() != owner || name == NULL ||
        name->get_scope() != scope || symbol == NULL ||
        symbol->get_declaration() != name ||
        symbol->get_parent() != scope->get_symbol_table() ||
        !scope->get_symbol_table()->exists(symbol) ||
        std::count(owner->get_declarations().begin(),
                   owner->get_declarations().end(), declaration) != 1) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[device-placeholder-retirement]: "
              "placeholder=%p owner=%p scope=%p name=%p symbol=%p lost its "
              "exact auxiliary identity\n",
              static_cast<void *>(declaration), static_cast<void *>(owner),
              static_cast<void *>(scope), static_cast<void *>(name),
              static_cast<void *>(symbol));
      ROSE_ABORT();
    }

    const std::vector<SgVarRefExp *> references =
        ExactVariableSymbolReferenceCollector(symbol).collect();
    if (!references.empty()) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[device-placeholder-retirement]: "
              "placeholder=%p name=%s retains %zu references after kernel "
              "parameter remapping\n",
              static_cast<void *>(declaration), name->get_name().str(),
              references.size());
      ROSE_ABORT();
    }

    if (!SageBuilder::detachAuxiliaryDeclaration(scope, declaration) ||
        declaration->get_parent() != NULL) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[device-placeholder-retirement]: "
              "placeholder=%p did not complete its exact auxiliary "
              "detachment\n",
              static_cast<void *>(declaration));
      ROSE_ABORT();
    }
    scope->remove_symbol(symbol);
    if (symbol->get_parent() != NULL ||
        scope->get_symbol_table()->exists(symbol) ||
        (scope->get_auxiliary_declarations() != NULL &&
         std::find(
             scope->get_auxiliary_declarations()->get_declarations().begin(),
             scope->get_auxiliary_declarations()->get_declarations().end(),
             declaration) !=
             scope->get_auxiliary_declarations()->get_declarations().end())) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[device-placeholder-retirement]: "
              "placeholder=%p or symbol=%p remained published after exact "
              "detachment\n",
              static_cast<void *>(declaration), static_cast<void *>(symbol));
      ROSE_ABORT();
    }
    delete symbol;
    SageInterface::discardAST(declaration);
  }
  offload_ctx.semantic_device_placeholders.clear();
}

void retireConsumedOmpDirective(SgStatement *directive) {
  if (directive == NULL || !SgNode::isLiveNode(directive) ||
      directive->get_parent() != NULL) {
    fprintf(stderr,
            "REX_OMP_INVARIANT[consumed-directive-retirement]: "
            "directive=%p parent=%p is not one live detached replacement\n",
            static_cast<void *>(directive),
            static_cast<void *>(directive != NULL ? directive->get_parent()
                                                  : NULL));
    ROSE_ABORT();
  }
  if (SgOmpExecStatement *exec = isSgOmpExecStatement(directive)) {
    SgStatement *semantic_parent = exec->get_omp_parent();
    if (semantic_parent != NULL) {
      SgOmpExecStatement *parent_exec = isSgOmpExecStatement(semantic_parent);
      if (parent_exec == NULL || !SgNode::isLiveNode(parent_exec) ||
          std::count(parent_exec->get_omp_children().begin(),
                     parent_exec->get_omp_children().end(), directive) != 1) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[consumed-directive-relationship]: "
                "directive=%p semantic-parent=%p has no exact reverse edge\n",
                static_cast<void *>(directive),
                static_cast<void *>(semantic_parent));
        ROSE_ABORT();
      }
      SgStatementPtrList &siblings = parent_exec->get_omp_children();
      siblings.erase(std::find(siblings.begin(), siblings.end(), directive));
    }
    for (SgStatement *semantic_child : exec->get_omp_children()) {
      SgOmpExecStatement *child_exec = isSgOmpExecStatement(semantic_child);
      if (child_exec == NULL || !SgNode::isLiveNode(child_exec) ||
          child_exec->get_omp_parent() != directive) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[consumed-directive-relationship]: "
                "directive=%p has malformed semantic child=%p\n",
                static_cast<void *>(directive),
                static_cast<void *>(semantic_child));
        ROSE_ABORT();
      }
      child_exec->set_omp_parent(NULL);
    }
    exec->get_omp_children().clear();
    exec->set_omp_parent(NULL);
  }
  if (SgOmpClauseBodyStatement *target =
          isSgOmpClauseBodyStatement(directive)) {
    implicit_target_map_variables.erase(target);
  }
  for (SgNode *node : NodeQuery::querySubTree(directive, V_SgForStatement)) {
    SgForStatement *loop = isSgForStatement(node);
    ROSE_ASSERT(loop != nullptr);
    SageInterface::retireForLoopInitNormalization(loop);
  }
  SageInterface::discardAST(directive);
}

void replaceOmpDirectiveWithBody(SgOmpBodyStatement *target,
                                 const char *contract) {
  ROSE_ASSERT(target != nullptr);
  SgStatement *body = target->get_body();
  if (body == nullptr || body->get_parent() != target) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[%s]: replacement body has no exact "
            "directive ownership\n",
            contract);
    ROSE_ABORT();
  }
  target->set_body(nullptr);
  body->set_parent(nullptr);
  replaceStatement(target, body);
  // The lines ahead of the directive stay ahead of those that follow it.
  movePreprocessingInfo(target, body, PreprocessingInfo::before,
                        PreprocessingInfo::before, true);
  movePreprocessingInfo(target, body);
  retireConsumedOmpDirective(target);
}

static void
recordOutlinedSourceFunctionAnchor(SgFunctionDeclaration *outlined_function,
                                   SgFunctionDeclaration *source_function) {
  SgGlobal *outlined_global =
      outlined_function != NULL ? getGlobalScope(outlined_function) : NULL;
  SgGlobal *source_global =
      source_function != NULL ? getGlobalScope(source_function) : NULL;
  if (outlined_function == NULL || source_function == NULL ||
      outlined_function == source_function || outlined_global == NULL ||
      source_global != outlined_global ||
      outlined_function->get_parent() != outlined_global ||
      !outlined_global->statementExistsInScope(outlined_function) ||
      !SgNode::isLiveNode(source_function) ||
      !target_outlined_source_function
           .emplace(outlined_function, source_function)
           .second) {
    fprintf(stderr,
            "REX_OMP_INVARIANT[target-outlined-source-anchor]: outlined=%p "
            "source=%p outlined-global=%p source-global=%p has no unique "
            "source-function anchor\n",
            static_cast<void *>(outlined_function),
            static_cast<void *>(source_function),
            static_cast<void *>(outlined_global),
            static_cast<void *>(source_global));
    ROSE_ABORT();
  }
}

static void
recordTargetOutlinedFunction(SgFunctionDeclaration *outlined_function,
                             SgFunctionDeclaration *source_function) {
  if (target_outlined_function_list == NULL) {
    fprintf(stderr, "REX_OMP_INVARIANT[target-outlined-source-anchor]: target "
                    "outlined-function collection is not active\n");
    ROSE_ABORT();
  }
  recordOutlinedSourceFunctionAnchor(outlined_function, source_function);
  target_outlined_function_list->push_back(outlined_function);
}

static void
transOmpVariablesWithContext(SgStatement *ompStmt, SgBasicBlock *bb1,
                             SgVariableDeclaration *last_iter = NULL,
                             bool isAcceleratorModel = false,
                             GpuOffloadLoweringContext *offload_ctx = NULL);

void markImplicitTargetMapVariable(SgOmpClauseBodyStatement *target,
                                   SgInitializedName *var) {
  if (target == NULL || var == NULL) {
    return;
  }
  implicit_target_map_variables[target].insert(var);
}

bool isImplicitTargetMapVariable(const SgOmpClauseBodyStatement *target,
                                 const SgSymbol *sym) {
  if (target == NULL || sym == NULL) {
    return false;
  }

  std::map<const SgOmpClauseBodyStatement *,
           std::set<const SgInitializedName *>>::const_iterator map_iter =
      implicit_target_map_variables.find(target);
  if (map_iter == implicit_target_map_variables.end()) {
    return false;
  }

  const SgVariableSymbol *var_sym =
      isSgVariableSymbol(const_cast<SgSymbol *>(sym));
  if (var_sym == NULL) {
    return false;
  }

  return map_iter->second.find(var_sym->get_declaration()) !=
         map_iter->second.end();
}

void clearImplicitTargetMapVariables() {
  implicit_target_map_variables.clear();
}

bool isSharedByDefaultInOrphanedConstruct(const SgInitializedName *init_var) {
  if (init_var == nullptr) {
    return false;
  }

  SgScopeStatement *var_scope = init_var->get_scope();
  if (isSgGlobal(var_scope) != nullptr ||
      isSgNamespaceDefinitionStatement(var_scope) != nullptr) {
    return true;
  }

  if (SgVariableDeclaration *var_decl =
          isSgVariableDeclaration(init_var->get_declaration())) {
    return isStatic(var_decl);
  }

  return false;
}

// Check if a variable is explicitly specified by clauses of
// omp_clause_body_stmt. Return e_unknown if not.
static omp_construct_enum
getExplicitDataSharingAttributeForClause(const SgOmpClause *clause) {
  if (clause == NULL) {
    return e_unknown;
  }

  switch (clause->variantT()) {
  case V_SgOmpPrivateClause:
    return e_private;
  case V_SgOmpSharedClause:
    return e_shared;
  case V_SgOmpReductionClause:
    return e_reduction;
  case V_SgOmpCopyinClause:
    return e_copyin;
  case V_SgOmpCopyprivateClause:
    return e_copyprivate;
  case V_SgOmpFirstprivateClause:
    return e_firstprivate;
  case V_SgOmpLastprivateClause:
    return e_lastprivate;
  case V_SgOmpMapClause:
    return e_map;
  default:
    return e_unknown;
  }
}

static omp_construct_enum getExplicitDataSharingAttribute(
    SgInitializedName *iname, SgOmpClauseBodyStatement *omp_clause_body_stmt) {
  ROSE_ASSERT(iname != NULL);
  ROSE_ASSERT(omp_clause_body_stmt != NULL);

  for (SgOmpClause *clause : omp_clause_body_stmt->get_clauses()) {
    ASSERT_not_null(clause);
    const omp_construct_enum attribute =
        getExplicitDataSharingAttributeForClause(clause);
    if (attribute == e_unknown) {
      continue;
    }
    const auto variables =
        collectClauseVariables(omp_clause_body_stmt, clause->variantT());
    if (std::find(variables.begin(), variables.end(), iname) != variables.end())
      return attribute;
  }
  return e_unknown;
}

static bool shouldInheritDataSharingAttributeFromParent(
    SgOmpClauseBodyStatement *omp_clause_body_stmt) {
  if (omp_clause_body_stmt == NULL) {
    return false;
  }

  return isSgOmpForStatement(omp_clause_body_stmt) ||
         isSgOmpForSimdStatement(omp_clause_body_stmt) ||
         isSgOmpSimdStatement(omp_clause_body_stmt) ||
         isSgOmpSingleStatement(omp_clause_body_stmt) ||
         isSgOmpSectionsStatement(omp_clause_body_stmt) ||
         isSgOmpSectionStatement(omp_clause_body_stmt) ||
         isSgOmpMasterStatement(omp_clause_body_stmt) ||
         isSgOmpMaskedStatement(omp_clause_body_stmt) ||
         isSgOmpScopeStatement(omp_clause_body_stmt) ||
         isSgOmpOrderedStatement(omp_clause_body_stmt) ||
         isSgOmpCriticalStatement(omp_clause_body_stmt) ||
         isSgOmpAtomicStatement(omp_clause_body_stmt) ||
         isSgOmpTargetStatement(omp_clause_body_stmt) ||
         isSgOmpTargetDataStatement(omp_clause_body_stmt);
}

//! Check if a variable access is a shared access , assuming it is already
//! within an OpenMP region.
bool isSharedAccess(SgVarRefExp *varRef) {
  return (getDataSharingAttribute(varRef) == e_shared);
}

omp_construct_enum getDataSharingAttribute(SgVarRefExp *varRef) {
  ROSE_ASSERT(varRef != NULL);
  SgSymbol *s = varRef->get_symbol();
  return getDataSharingAttribute(s, varRef);
}

// The iterations of an ordered clause with a parameter have the indices of that
// many loops.
static size_t countAssociatedLoops(SgOmpClauseBodyStatement *directive) {
  size_t result = 1;
  for (VariantT kind : {V_SgOmpCollapseClause, V_SgOmpOrderedClause}) {
    SgExpression *count = getClauseExpression(directive, kind);
    // An ordered clause without a parameter has a null expression.
    if (count != nullptr && isSgNullExpression(count) == nullptr)
      result = std::max<size_t>(result,
                                requireExactPositiveIntegralConstant(
                                    count, INT_MAX, "associated-loop-count"));
  }
  return result;
}

vector<SgForStatement *>
getAffectedForLoops(SgOmpClauseBodyStatement *forOrSimd) {
  vector<SgForStatement *> loops;
  ROSE_ASSERT(forOrSimd != NULL);
  size_t loop_count = countAssociatedLoops(forOrSimd);

  // Now obtain all loops within forOrSimd, up to loop_count
  RoseAst ast(forOrSimd);
  for (RoseAst::iterator i = ast.begin(); i != ast.end(); ++i) {
    if (loop_count == 0)
      break;
    if (SgForStatement *fs = isSgForStatement(*i)) {
      loops.push_back(fs);
      loop_count--;
    }
  }
  return loops;
}

// TODO: expose to header
vector<SgInitializedName *>
getAffectedForLoopIndexVars(SgOmpClauseBodyStatement *forOrSimd) {
  vector<SgInitializedName *> variables;
  for (SgForStatement *loop : getAffectedForLoops(forOrSimd))
    variables.push_back(getLoopIndexVariable(loop));
  return variables;
}

// TODO: expose to header
// Check if a variable is a loop index variable of a loop affected by OpenMP for
// or simd directives.
bool isAffectedForLoopIndexVariable(SgOmpClauseBodyStatement *forOrSimd,
                                    SgInitializedName *iname) {
  vector<SgInitializedName *> loopIndexVars =
      getAffectedForLoopIndexVars(forOrSimd);
  vector<SgInitializedName *>::iterator where =
      find(loopIndexVars.begin(), loopIndexVars.end(), iname);
  return (where != loopIndexVars.end());
}

static omp_construct_enum getDataSharingAttributeInClauseBody(
    SgSymbol *sym, SgInitializedName *iname,
    SgOmpClauseBodyStatement *omp_clause_body_stmt) {
  const omp_construct_enum explicit_attribute =
      getExplicitDataSharingAttribute(iname, omp_clause_body_stmt);
  if (explicit_attribute != e_unknown)
    return explicit_attribute;

  SgVariableDeclaration *var_decl =
      isSgVariableDeclaration(iname->get_declaration());
  if (var_decl && isAncestor(omp_clause_body_stmt, var_decl)) {
    return isStatic(var_decl) ? e_shared : e_private;
  }

  if (isThreadprivate(sym)) {
    return e_threadprivate;
  }

  if (isAffectedForLoopIndexVariable(omp_clause_body_stmt, iname)) {
    if (isSgOmpForStatement(omp_clause_body_stmt)) {
      return e_private;
    } else if (SgOmpSimdStatement *simd_stmt =
                   isSgOmpSimdStatement(omp_clause_body_stmt)) {
      if (hasClause(simd_stmt, V_SgOmpCollapseClause)) {
        return e_lastprivate;
      } else {
        return e_linear;
      }
    }
  }

  if (SgOmpClauseBodyStatement *parent_clause_body_stmt =
          findEnclosingOmpClauseBodyStatement(
              getEnclosingStatement(omp_clause_body_stmt->get_parent()))) {
    if (shouldInheritDataSharingAttributeFromParent(omp_clause_body_stmt)) {
      return getDataSharingAttributeInClauseBody(sym, iname,
                                                 parent_clause_body_stmt);
    }
  }

  return e_shared;
}

//! Return the data sharing attribute type of a variable within a context node
//! (anchor_stmt indicates the start search location within AST) Possible values
//! include: e_shared, e_private,  e_firstprivate,  e_lastprivate,  e_reduction,
//! e_threadprivate, e_copyin, and e_copyprivate.
// The rules are defined in OpenMP 4.5 specification,  page 179,
//    2.15.1 Data-sharing Attribute Rules
omp_construct_enum getDataSharingAttribute(SgSymbol *sym, SgNode *anchor_node) {
  omp_construct_enum rt_val = e_shared; // shared by default for now
  // TODO: if default() is present, we have to change this.
  ROSE_ASSERT(sym != NULL);
  ROSE_ASSERT(anchor_node != NULL);
  SgStatement *anchor_stmt = getEnclosingStatement(anchor_node);
  ROSE_ASSERT(anchor_stmt != NULL);

  SgVariableSymbol *var_sym = isSgVariableSymbol(sym);
  ROSE_ASSERT(var_sym != NULL);

  SgInitializedName *iname = isSgInitializedName(var_sym->get_declaration());
  // obtain the enclosing OpenMP clause body statement: SgOmpForStatement,
  // parallel, sections, single, target, target data, task, etc.
  // TODO: this may not be reliable:  region {stmtlist ;  loop; stmtlist; }
  SgOmpClauseBodyStatement *omp_clause_body_stmt =
      findEnclosingOmpClauseBodyStatement(anchor_stmt);

  if (omp_clause_body_stmt != NULL) {
    return getDataSharingAttributeInClauseBody(sym, iname,
                                               omp_clause_body_stmt);
  } // end of has an OpenMP enclosing clause body statement
  else // orphaned code segments
  {
    /*
        For the data race detection project, we choose to inline everything. So
      the implementation of orphaned segs is lower priority.
      //TODO: handle more cases as needed.
      Variables with static storage duration that are declared in called
      routines in the region are shared.

      File-scope or namespace-scope variables referenced in called routines in
      the region are shared unless they appear in a threadprivate directive.

       Objects with dynamic storage duration are shared.

       Static data members are shared unless they appear in a threadprivate
      directive.

       In C++, formal arguments of called routines in the region that are passed
      by reference have the same data-sharing attributes as the associated
      actual arguments.

       Other variables declared in called routines in the region are private.
    */
    if (isThreadprivate(sym)) {
      rt_val = e_threadprivate;
      return rt_val;
    }
    if (isSharedByDefaultInOrphanedConstruct(iname)) {
      rt_val = e_shared;
      return rt_val;
    } else {
      // find locally declared variables
      SgDeclarationStatement *var_decl = iname->get_declaration();
      SgFunctionDefinition *func_def =
          getEnclosingFunctionDefinition(anchor_stmt);
      ROSE_ASSERT(func_def != NULL);
      if (isAncestor(func_def, var_decl)) {
        rt_val = e_private;
        return rt_val;
      }
      // if it is within a main function, it should be private no matter what.
      // Single sequential region, not shared with others.
      if (isMain(func_def->get_declaration())) {
        rt_val = e_private;
        return rt_val;
      }
    }
  } // end of orphaned code segments

  return rt_val;
}

bool isThreadprivate(SgSymbol *symbol) {
  auto *variable = isSgVariableSymbol(symbol);
  ROSE_ASSERT(variable != nullptr);
  SgInitializedName *declaration = variable->get_declaration();
  return isThreadLocal(declaration) ||
         collectThreadprivateVariables().count(declaration) != 0;
}

static void insertRTLHeaders(SgSourceFile *file, bool uses_runtime) {
  ROSE_ASSERT(file != NULL);
  if (uses_runtime) {
    SageInterface::insertHeader(file, "rex_kmp.h",
                                /*isSystemHeader=*/false,
                                /*asLastHeader=*/true);
    file->set_processedToIncludeCppDirectivesAndComments(true);
  }
  if (enable_accelerator) {
    SageInterface::insertHeader(file, "xomp_cuda_lib_inlined.cu",
                                /*isSystemHeader=*/false,
                                /*asLastHeader=*/true);
    file->set_processedToIncludeCppDirectivesAndComments(true);
  }
}

void insertAcceleratorInit(SgSourceFile *sgfile) {
  bool hasMain = false;
  // find the main entry
  SgFunctionDefinition *mainDef = NULL;
  string mainName = "::main";
  ROSE_ASSERT(sgfile != NULL);

  SgFunctionDeclaration *mainDecl = findMain(sgfile);
  if (mainDecl != NULL) {
    mainDef = mainDecl->get_definition();
    hasMain = true;
  }

  // TODO declare pointers for threadprivate variables and global lock

  if (!hasMain)
    return;
  ROSE_ASSERT(mainDef != NULL); // Liao, at this point, we expect a defining
                                // declaration of main() is
  // look up symbol tables for symbols
  SgScopeStatement *currentscope = mainDef->get_body();
  SgBasicBlock *body = isSgBasicBlock(currentscope);
  ROSE_ASSERT(body != NULL);

  SgExprStatement *expStmt = buildFunctionCallStmt(
      SgName("rex_offload_init"), buildVoidType(), NULL, currentscope);
  setSourcePositionForTransformation(expStmt);
  // Insert before all user statements so one-time cubin registration is not
  // counted inside declaration initializers such as `long long time0 =
  // clock();`.
  prependStatement(expStmt, currentscope);

  // Do not auto-insert rex_offload_fini() at end of main. For standalone
  // processes the OS reclaims the registered image and device-side state on
  // exit, and forcing teardown into user-visible process lifetime adds a
  // measurable fixed cost to short-running GPU programs. Explicit teardown
  // remains available through rex_offload_fini() for callers that need it.

  return;
}

//! Replace references to oldVar within root with references to newVar
int replaceVariableReferences(SgNode *root, SgVariableSymbol *oldVar,
                              SgVariableSymbol *newVar) {
  ROSE_ASSERT(oldVar != NULL);
  ROSE_ASSERT(newVar != NULL);

  VariableSymbolMap_t varRemap;
  varRemap.insert(VariableSymbolMap_t::value_type(oldVar, newVar));
  return replaceVariableReferences(root, varRemap);
}

static bool shouldSkipOpenMPClauseVarRefRewrite(const SgVarRefExp *ref_orig) {
  return ref_orig != NULL && getEnclosingNode<SgOmpClause>(
                                 const_cast<SgVarRefExp *>(ref_orig)) != NULL;
}

//! Replace variable references within root based on a map from old symbols to
//! new symbols
/* This function is mostly used by transOmpVariables() to handle private,
 * firstprivate, reduction, etc.
 *
 *
 */
int replaceVariableReferences(SgNode *root, VariableSymbolMap_t varRemap) {
  int result = 0;
  SageInterface::replaceTaskVariables(root, [&](SgVariableSymbol *symbol) {
    const auto replacement = varRemap.find(symbol);
    return replacement != varRemap.end() ? replacement->second : nullptr;
  });
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t refs = NodeQuery::querySubTree(root, V_SgVarRefExp);
  for (NodeList_t::iterator i = refs.begin(); i != refs.end(); ++i) {
    SgVarRefExp *ref_orig = isSgVarRefExp(*i);
    ROSE_ASSERT(ref_orig);
    VariableSymbolMap_t::const_iterator iter =
        varRemap.find(ref_orig->get_symbol());
    if (iter != varRemap.end()) {
      SgVariableSymbol *newSym = iter->second;
      SgExpression *value = ref_orig;
      if (!Outliner::isClauseVariableName(ref_orig))
        for (size_t depth = Outliner::capturedValueDepth(
                 ref_orig->get_symbol()->get_declaration());
             depth > 0; --depth)
          value = isSgPointerDerefExp(value->get_parent());
      ROSE_ASSERT(value != nullptr);
      if (value != ref_orig)
        replaceExpression(value, buildVarRefExp(newSym));
      else
        rebindTransformedVariableReference(
            ref_orig, ref_orig->get_symbol(), newSym,
            "openmp-private-variable-substitution");
      result++;
    }
  }
  return result;
}

int replaceVariablesWithPointerDereference(SgNode *root,
                                           ASTtools::VarSymSet_t vars) {
  int result = 0;
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t refs = NodeQuery::querySubTree(root, V_SgVarRefExp);
  for (NodeList_t::iterator i = refs.begin(); i != refs.end(); ++i) {
    SgVarRefExp *ref_orig = isSgVarRefExp(*i);
    ROSE_ASSERT(ref_orig);
    if (shouldSkipOpenMPClauseVarRefRewrite(ref_orig)) {
      continue;
    }
    ASTtools::VarSymSet_t::const_iterator ii =
        vars.find(ref_orig->get_symbol());
    if (ii != vars.end()) {
      SgPointerType *pointer_type =
          isSgPointerType(stripTypeAliases(ref_orig->get_type()));
      ROSE_ASSERT(pointer_type != nullptr);
      SgExpression *ptr_ref = buildPointerDerefExp(
          copyExpression(ref_orig), pointer_type->get_base_type());
      ptr_ref->set_need_paren(true);
      SageInterface::replaceExpression(ref_orig, ptr_ref);
      result++;
    }
  }
  return result;
}

KmpcLoopBounds
buildKmpcLoopBounds(const SageInterface::CanonicalLoopHeader &header) {
  KmpcLoopBounds bounds;
  bounds.lower = SageInterface::buildCanonicalLoopLowerBound(header);
  bounds.upper = SageInterface::buildCanonicalLoopUpperBound(header);
  if (!header.inclusive) {
    SgType *type = bounds.upper->get_type();
    bounds.upper = header.increasing
                       ? static_cast<SgExpression *>(buildSubtractOp(
                             bounds.upper, buildIntVal(1), type))
                       : buildAddOp(bounds.upper, buildIntVal(1), type);
  }

  // In an unsigned type the inclusive bound of a loop without iterations can
  // be the largest value. Give such a loop bounds that are empty in any type.
  if (SageInterface::hasUnsignedCanonicalLoopTest(header)) {
    if (SgExpression *entry_test =
            SageInterface::buildCanonicalLoopEntryTest(header)) {
      SgType *lower_type = bounds.lower->get_type();
      SgType *upper_type = bounds.upper->get_type();
      bounds.lower = buildConditionalExp(
          copyExpression(entry_test), bounds.lower,
          buildIntVal(header.increasing ? 1 : 0), lower_type);
      bounds.upper = buildConditionalExp(entry_test, bounds.upper,
                                         buildIntVal(header.increasing ? 0 : 1),
                                         upper_type);
    }
  }
  return bounds;
}

SgExpression *buildSignedStride(SgExpression *stride, bool increasing,
                                SgType *signed_type) {
  stride = stride != nullptr ? copyExpression(stride) : buildIntVal(1);
  if (isSgIntVal(stride) == nullptr)
    stride = buildCastExp(stride, signed_type);
  return increasing ? stride : buildMinusOp(stride, stride->get_type());
}

static SgExpression *buildKmpcLoopChunkArgument(SgExpression *chunk,
                                                SgType *runtime_type,
                                                SgBasicBlock *scope) {
  ROSE_ASSERT(chunk != nullptr && runtime_type != nullptr && scope != nullptr);
  return chunk;
}

// Combine a partial result of a reduction with the variable that gets the
// result.
static SgStatement *
buildReductionStatement(SgOmpClause::omp_reduction_identifier_enum operation,
                        const std::function<SgExpression *()> &build_result,
                        SgExpression *value) {
  SgExpression *result = build_result();
  SgType *type = Rose::AST::referencedType(result->get_type());
  SgType *logical_type = exactLogicalResultType();
  SgExpression *expression = nullptr;
  switch (operation) {
  // The private copy for a subtraction already holds the negative sum.
  case SgOmpClause::e_omp_reduction_plus:
  case SgOmpClause::e_omp_reduction_minus:
    return buildExprStatement(buildPlusAssignOp(result, value, type));
  case SgOmpClause::e_omp_reduction_mul:
    return buildExprStatement(buildMultAssignOp(result, value, type));
  case SgOmpClause::e_omp_reduction_bitand:
    return buildExprStatement(buildAndAssignOp(result, value, type));
  case SgOmpClause::e_omp_reduction_bitor:
    return buildExprStatement(buildIorAssignOp(result, value, type));
  case SgOmpClause::e_omp_reduction_bitxor:
    return buildExprStatement(buildXorAssignOp(result, value, type));
  case SgOmpClause::e_omp_reduction_logand:
    expression = buildAndOp(build_result(), value, logical_type);
    break;
  case SgOmpClause::e_omp_reduction_logor:
    expression = buildOrOp(build_result(), value, logical_type);
    break;
  case SgOmpClause::e_omp_reduction_max:
  case SgOmpClause::e_omp_reduction_min: {
    SgExpression *left = build_result();
    SgExpression *right = copyExpression(value);
    SgExpression *test = operation == SgOmpClause::e_omp_reduction_max
                             ? static_cast<SgExpression *>(buildGreaterThanOp(
                                   left, right, logical_type))
                             : buildLessThanOp(left, right, logical_type);
    expression = buildConditionalExp(test, build_result(), value, type);
    break;
  }
  default:
    cerr << "Illegal or unhandled reduction operator type:" << operation
         << endl;
    ROSE_ABORT();
  }
  return buildAssignStatement(result, expression);
}

static SgStatement *
generateTargetReduceOnCPU(SgInitializedName *orig_var,
                          SgVariableSymbol *buffer_decl,
                          SgVariableDeclaration *num_blocks,
                          SgOmpClause::omp_reduction_identifier_enum r_operator,
                          SgScopeStatement *output_scope) {
  auto *for_scope =
      new SgForStatement(static_cast<SgStatement *>(nullptr), nullptr, nullptr);
  SageInterface::beginDetachedForStatementConstruction(for_scope, output_scope);
  SgType *index_type = buildIntType();
  SgVariableDeclaration *init_stmt = buildVariableDeclaration(
      "i", index_type, buildAssignInitializer(buildIntVal(0), index_type),
      for_scope);
  SgType *comparison_type = SageInterface::is_C_language()
                                ? static_cast<SgType *>(buildIntType())
                                : static_cast<SgType *>(buildBoolType());
  SgStatement *cond_stmt = buildExprStatement(buildLessThanOp(
      buildVarRefExp(init_stmt), buildVarRefExp(num_blocks), comparison_type));
  SgExpression *incr_exp = buildPlusPlusOp(buildVarRefExp(init_stmt),
                                           index_type, SgUnaryOp::postfix);
  SgPointerType *buffer_type =
      isSgPointerType(stripTypeAliases(buffer_decl->get_type()));
  ROSE_ASSERT(buffer_type != nullptr);
  SgExpression *buffer_element =
      buildPntrArrRefExp(buildVarRefExp(buffer_decl), buildVarRefExp(init_stmt),
                         buffer_type->get_base_type());
  SgStatement *loop_body = buildReductionStatement(
      r_operator, [&] { return buildVarRefExp(orig_var); }, buffer_element);
  SgForInitStatement *initialization = for_scope->get_for_init_stmt();
  ROSE_ASSERT(initialization != nullptr &&
              initialization->get_init_stmt().empty());
  initialization->append_init_stmt(init_stmt);
  buildForStatement_nfi(for_scope, initialization, cond_stmt, incr_exp,
                        loop_body);
  SageInterface::completeDetachedForStatementConstruction(for_scope);
  return for_scope;
}

// Normalizing a declaration initializer publishes a declaration immediately
// before the loop in a lexical block. Transfer the exact loop from that typed
// ownership path; the consumed directive retains the declaration and wrappers.
SgAttributedStatement *takeLoopAttributes(SgForStatement *loop) {
  auto *attributes = isSgAttributedStatement(loop->get_parent());
  if (attributes == nullptr)
    return nullptr;
  attributes->replace_statement(buildNullStatement());
  replaceStatement(attributes, loop, true);
  return attributes;
}

void returnLoopAttributes(SgForStatement *loop,
                          SgAttributedStatement *attributes) {
  replaceStatement(loop, attributes, true);
  deleteAST(attributes->replace_statement(loop));
}

static void detachNormalizedWorksharingLoop(SgOmpClauseBodyStatement *target,
                                            SgStatement *loop) {
  ROSE_ASSERT(target != nullptr && loop != nullptr);
  SgVariableDeclaration *normalized_declaration = nullptr;
  if (SgForStatement *for_loop = isSgForStatement(loop)) {
    const auto &records =
        SageInterface::trans_records.forLoopInitNormalizationRecord;
    const auto found = records.find(for_loop);
    if (found != records.end()) {
      normalized_declaration = found->second.normalizedDeclaration;
      ROSE_ASSERT(normalized_declaration != nullptr &&
                  found->second.normalizedScope == loop->get_parent() &&
                  normalized_declaration->get_parent() == loop->get_parent());
    }
  }

  SgNode *child = loop;
  std::unordered_set<SgNode *> visited;
  while (child->get_parent() != target) {
    ROSE_ASSERT(visited.insert(child).second);
    SgBasicBlock *owner = isSgBasicBlock(child->get_parent());
    if (owner == nullptr) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[omp-loop-detached-transaction]: "
              "associated loop has no exact lexical owner path\n");
      ROSE_ABORT();
    }
    const auto &statements = owner->get_statements();
    if (child == loop && normalized_declaration != nullptr) {
      ROSE_ASSERT(statements.size() == 2 &&
                  statements.front() == normalized_declaration &&
                  statements.back() == loop);
    } else {
      ROSE_ASSERT(statements.size() == 1 && statements.front() == child);
    }
    child = owner;
  }
  ROSE_ASSERT(target->get_body() == child);
  if (SgForStatement *for_loop = isSgForStatement(loop))
    SageInterface::retireForLoopInitNormalization(for_loop);

  if (child == loop) {
    target->set_body(nullptr);
  } else {
    auto &statements = isSgBasicBlock(loop->get_parent())->get_statements();
    const auto found = std::find(statements.begin(), statements.end(), loop);
    ROSE_ASSERT(found != statements.end());
    statements.erase(found);
  }
  loop->set_parent(nullptr);
}

// Declare the number of the thread that runs a directive ahead of it.
static SgVariableDeclaration *insertGlobalTid(SgStatement *directive) {
  SgVariableDeclaration *global_tid =
      get_kmpc_global_tid(require_kmpc_global_tid_source_context(directive),
                          directive->get_scope());
  insertStatement(directive, global_tid);
  return global_tid;
}

// Call a runtime function whose first arguments are the source location, which
// the lowering leaves out, and the number of the calling thread.
static SgFunctionCallExp *
buildThreadCall(const std::string &name, SgType *type,
                SgVariableDeclaration *global_tid, SgScopeStatement *scope,
                const std::vector<SgExpression *> &arguments = {}) {
  SgExprListExp *parameters =
      buildExprListExp(buildIntVal(0), buildVarRefExp(global_tid));
  for (SgExpression *argument : arguments)
    parameters->append_expression(argument);
  return buildFunctionCallExp(getKmpcRuntimeFunctionName(name), type,
                              parameters, scope);
}

static SgStatement *
buildThreadCallStmt(const std::string &name, SgVariableDeclaration *global_tid,
                    SgScopeStatement *scope,
                    const std::vector<SgExpression *> &arguments = {}) {
  return buildExprStatement(
      buildThreadCall(name, buildVoidType(), global_tid, scope, arguments));
}

// The functions of the parallel regions that can't be canceled
static std::set<SgFunctionDeclaration *> uncanceled_functions;

// Whether the parallel region around a node can be canceled. That isn't known
// if the region is in another function.
static bool canRegionBeCanceled(SgNode *node) {
  return uncanceled_functions.count(
             getEnclosingFunctionDeclaration(node, true)) == 0;
}

static SgStatement *buildBarrierCall(SgVariableDeclaration *global_tid,
                                     SgScopeStatement *scope) {
  if (canRegionBeCanceled(scope))
    return buildFunctionCallStmt("rex_omp_barrier", buildVoidType(),
                                 buildExprListExp(), scope);
  return buildThreadCallStmt("__kmpc_barrier", global_tid, scope);
}

// Add a statement to the end of every iteration, also before each continue.
static void
appendToIterations(SgForStatement *loop,
                   const std::function<SgStatement *(SgBasicBlock *)> &build) {
  SgBasicBlock *body = ensureBasicBlockAsBodyOfFor(loop);
  ROSE_ASSERT(body != nullptr);
  for (SgNode *node : NodeQuery::querySubTree(body, V_SgContinueStmt)) {
    SgContinueStmt *next_iteration = isSgContinueStmt(node);
    if (findEnclosingLoop(next_iteration) == loop)
      insertStatementBefore(next_iteration, build(body));
  }
  appendStatement(build(body), body);
}

// A linear variable of a loop, and the value that it has ahead of the loop
struct LinearVariable {
  SgVariableSymbol *symbol = nullptr;
  SgVariableDeclaration *start = nullptr;
  SgExpression *step = nullptr;
};

// The linear variables of a loop, and the head of the loop that counts the
// iterations
struct LinearVariables {
  std::vector<LinearVariable> variables;
  SgExpression *lower = nullptr;
  SgExpression *stride = nullptr;
  bool is_incremental = true;
};

static LinearVariables appendLinearStarts(SgOmpClauseBodyStatement *target,
                                          SgExpression *lower,
                                          SgExpression *stride,
                                          bool is_incremental,
                                          SgBasicBlock *bb1) {
  LinearVariables result;
  result.lower = lower;
  result.stride = stride;
  result.is_incremental = is_incremental;
  for (SgOmpClause *node : getClause(target, V_SgOmpLinearClause)) {
    auto *clause = isSgOmpLinearClause(node);
    for (SgExpression *item : clause->get_variables()->get_expressions()) {
      LinearVariable linear;
      ROSE_ASSERT(isSgVarRefExp(item) != nullptr);
      linear.symbol = isSgVarRefExp(item)->get_symbol();
      linear.step = clause->get_step();
      SgExpression *value = buildClauseVariableValue(linear.symbol);
      SgType *type = Rose::AST::referencedType(value->get_type());
      linear.start = buildVariableDeclaration(
          "__" + linear.symbol->get_name().getString() + "_start_" +
              std::to_string(++gensym_counter),
          type, buildAssignInitializer(value, type), bb1);
      appendStatement(linear.start, bb1);
      result.variables.push_back(linear);
    }
  }
  return result;
}

// Set the linear variables at the start of an iteration:
//   for (...) {
//     k = start + (index - lower) / stride * step;
//     ...
//   }
// The original variable gets the value that the last iteration leaves.  A loop
// that counts down uses lower - index. The distance is unsigned, so that it is
// exact for every type of the index and its bound.
static void setLinearVariables(const LinearVariables &linear_variables,
                               SgForStatement *loop,
                               SgVariableDeclaration *index_decl) {
  SgType *count_type = buildLongLongType();
  SgType *distance_type = buildUnsignedLongLongType();
  SgStatementPtrList values;
  for (const LinearVariable &linear : linear_variables.variables) {
    SgExpression *index =
        buildCastExp(buildVarRefExp(index_decl), distance_type);
    SgExpression *lower =
        buildCastExp(buildCastExp(copyExpression(linear_variables.lower),
                                  getFirstVariable(*index_decl).get_type()),
                     distance_type);
    if (!linear_variables.is_incremental)
      std::swap(index, lower);
    SgExpression *count = buildCastExp(
        buildDivideOp(buildSubtractOp(index, lower, distance_type),
                      buildCastExp(copyExpression(linear_variables.stride),
                                   distance_type),
                      distance_type),
        count_type);
    if (linear.step != nullptr)
      count = buildMultiplyOp(
          count, buildCastExp(copyExpression(linear.step), count_type),
          count_type);
    SgExpression *start = buildVarRefExp(linear.start);
    values.push_back(
        buildAssignStatement(buildClauseVariableValue(linear.symbol),
                             buildAddOp(start, count, start->get_type())));
  }
  if (!values.empty())
    prependStatementList(values, ensureBasicBlockAsBodyOfFor(loop));
}

bool copiesInAndOut(SgOmpClauseBodyStatement *target) {
  const SgInitializedNamePtrList copied =
      collectClauseVariables(target, V_SgOmpFirstprivateClause);
  return std::any_of(
      copied.begin(), copied.end(), [&](SgInitializedName *name) {
        return isInClauseVariableList(name, target, V_SgOmpLastprivateClause);
      });
}

// A thread can reach the last iteration and assign the original variable while
// another one still copies its value, unless all copies exist first.
static void appendCopyBarrier(SgOmpClauseBodyStatement *target,
                              SgVariableDeclaration *global_tid,
                              SgBasicBlock *bb1) {
  if (hasClause(target, V_SgOmpLinearClause) || copiesInAndOut(target))
    appendStatement(buildBarrierCall(global_tid, bb1), bb1);
}

// How the runtime hands out the iterations of a loop
struct LoopSchedule {
  int32_t kind = kmp_sched_static_nochunk;
  // The runtime decides at run time which thread gets the next chunk.
  bool is_dispatched = false;
  bool is_ordered = false;
  SgExpression *chunk_size = nullptr;
};

static LoopSchedule getLoopSchedule(SgOmpClauseBodyStatement *target,
                                    bool needs_dispatch) {
  LoopSchedule schedule;
  if ((leafConstructs(target) & kDistribute) != 0) {
    const auto clauses = getClause(target, V_SgOmpDistScheduleClause);
    if (!clauses.empty())
      schedule.chunk_size =
          isSgOmpDistScheduleClause(clauses.front())->get_chunk_size();
    schedule.kind = schedule.chunk_size != nullptr
                        ? kmp_sched_distr_static_chunk
                        : kmp_sched_distr_static_nochunk;
    return schedule;
  }
  schedule.is_ordered = hasClause(target, V_SgOmpOrderedClause);
  SgOmpClause::omp_schedule_kind_enum kind =
      SgOmpClause::e_omp_schedule_kind_static;
  int32_t modifier = 0;
  const auto clauses = getClause(target, V_SgOmpScheduleClause);
  if (!clauses.empty()) {
    ROSE_ASSERT(clauses.size() == 1);
    SgOmpScheduleClause *clause = isSgOmpScheduleClause(clauses[0]);
    ROSE_ASSERT(clause != nullptr);
    kind = clause->get_kind();
    schedule.chunk_size = clause->get_chunk_size();
    // The LLVM runtime does not always report the last iteration if threads
    // steal iterations from each other.
    const bool has_result = hasClause(target, V_SgOmpLastprivateClause) ||
                            hasClause(target, V_SgOmpLinearClause);
    modifier = has_result ||
                       clause->get_modifier() ==
                           SgOmpClause::e_omp_schedule_modifier_monotonic ||
                       ((schedule.is_ordered ||
                         kind == SgOmpClause::e_omp_schedule_kind_static) &&
                        clause->get_modifier() !=
                            SgOmpClause::e_omp_schedule_modifier_nonmonotonic)
                   ? kmp_sched_modifier_monotonic
                   : kmp_sched_modifier_nonmonotonic;
  }
  schedule.is_dispatched = schedule.is_ordered || needs_dispatch ||
                           kind != SgOmpClause::e_omp_schedule_kind_static;
  if (!schedule.is_dispatched) {
    if (schedule.chunk_size != nullptr)
      schedule.kind = modifier | kmp_sched_static_chunk;
    return schedule;
  }

  const bool is_ordered = schedule.is_ordered;
  switch (kind) {
  case SgOmpClause::e_omp_schedule_kind_static:
    if (is_ordered)
      schedule.kind = schedule.chunk_size != nullptr
                          ? kmp_sched_static_ordered
                          : kmp_sched_static_nochunk_ordered;
    else
      schedule.kind = schedule.chunk_size != nullptr ? kmp_sched_static_chunk
                                                     : kmp_sched_static_nochunk;
    break;
  case SgOmpClause::e_omp_schedule_kind_dynamic:
    schedule.kind = is_ordered ? kmp_sched_dynamic_ordered : kmp_sched_dynamic;
    break;
  case SgOmpClause::e_omp_schedule_kind_guided:
    schedule.kind = is_ordered ? kmp_sched_guided_ordered : kmp_sched_guided;
    break;
  case SgOmpClause::e_omp_schedule_kind_auto:
    schedule.kind = is_ordered ? kmp_sched_auto_ordered : kmp_sched_auto;
    break;
  case SgOmpClause::e_omp_schedule_kind_runtime:
    schedule.kind = is_ordered ? kmp_sched_runtime_ordered : kmp_sched_runtime;
    break;
  default:
    ROSE_ABORT();
  }
  if (is_ordered) {
    ROSE_ASSERT(modifier != kmp_sched_modifier_nonmonotonic);
    modifier = kmp_sched_modifier_monotonic;
  }
  schedule.kind |= modifier;
  return schedule;
}

void transOmpLoop(SgNode *node, bool has_dependences) {
  auto *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);
  const bool is_distributed = (leafConstructs(target) & kDistribute) != 0;

  // Lowering replaces the directive before all runtime declarations are
  // materialized. Capture the immutable source identity while the directive
  // is still attached to its exact function; a detached node is not a valid
  // source for enclosing-scope or source-location queries.
  const KmpcGlobalTidSourceContext tid_context =
      require_kmpc_global_tid_source_context(target);

  SgForStatement *for_loop = requireExactAssociatedForLoop(
      target, target->get_body(), AssociatedLoopPathContract::Worksharing,
      "omp-loop");
  // Outlined OpenMP regions can represent induction variables as pointer
  // dereferences (e.g., *i, *(*ip__)). Rewrite them to local scalar indices
  // before canonical normalization/analysis.
  SgAttributedStatement *attributes = takeLoopAttributes(for_loop);
  rewritePointerBasedForIndex(for_loop);
  // Normalize the source loop before constructing runtime bounds.
  SageInterface::forLoopNormalization(for_loop);

  // grab the original loop 's controlling information
  SageInterface::CanonicalLoopHeader header;
  if (!SageInterface::isCanonicalForLoop(for_loop, header)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[omp-loop]: loop=%p kind=%s is not "
            "exactly canonical after normalization\n",
            static_cast<void *>(for_loop), for_loop->sage_class_name());
    ROSE_ABORT();
  }
  SgInitializedName *orig_index = header.index;
  const bool isIncremental = header.increasing;
  // The types of the bounds need the loop to be part of the program.
  const KmpcLoopBounds bounds = buildKmpcLoopBounds(header);
  SgExpression *first_value =
      SageInterface::buildCanonicalLoopLowerBound(header);

  // step 2. Insert a basic block to replace OmpForStatement
  // This newly introduced scope is used to hold loop variables, private
  // variables ,etc
  SgBasicBlock *bb1 = SageBuilder::buildBasicBlock();

  replaceStatement(target, bb1, true);

  // Declare local loop control variables: _p_loop_index _p_loop_lower
  // _p_loop_upper , no change to the original stride
  // Scheduler bounds must also represent a wide source induction variable
  // when the target ABI's long is only 32 bits.
  SgType *loop_var_type =
      use_kmpc_loop_64bit_runtime(buildLongType(), bb1) ||
              use_kmpc_loop_64bit_runtime(orig_index->get_type(), bb1)
          ? getRuntimeInt64Type(bb1)
          : buildIntType();

  // Only scheduler bounds and stride use the runtime ABI type. The source
  // induction variable remains observable through sizeof, signed arithmetic,
  // overload resolution, and reference binding in the loop body.
  // The bounds and the body can use the index of an enclosing lowered loop.
  std::string index_name = "__index_";
  for (int suffix = 1;
       lookupSymbolInParentScopes(index_name, bb1, nullptr, nullptr) != nullptr;
       ++suffix)
    index_name = "__index_" + std::to_string(suffix) + "_";
  SgVariableDeclaration *index_decl = buildVariableDeclaration(
      index_name, orig_index->get_type(), nullptr, bb1);
  // The threads of a team can use its bounds in their own loop.
  const std::string prefix = is_distributed ? "__team_" : "__";
  SgVariableDeclaration *lower_decl = buildVariableDeclaration(
      prefix + "lower_", loop_var_type,
      buildAssignInitializer(bounds.lower, loop_var_type), bb1);
  SgVariableDeclaration *upper_decl = buildVariableDeclaration(
      prefix + "upper_", loop_var_type,
      buildAssignInitializer(bounds.upper, loop_var_type), bb1);
  // The runtime replaces the upper bound with the one of a chunk.
  SgVariableDeclaration *end_decl = buildVariableDeclaration(
      prefix + "end_", loop_var_type,
      buildAssignInitializer(buildVarRefExp(upper_decl), loop_var_type), bb1);
  SgVariableDeclaration *stride_decl = buildVariableDeclaration(
      prefix + "stride_", loop_var_type,
      buildAssignInitializer(
          buildSignedStride(header.stride, isIncremental, loop_var_type),
          loop_var_type),
      bb1);
  SgType *last_iter_type = buildIntType();
  SgVariableDeclaration *last_iter_decl = buildVariableDeclaration(
      prefix + "last_iter_", last_iter_type,
      buildAssignInitializer(buildIntVal(0), last_iter_type), bb1);

  appendStatement(index_decl, bb1);
  appendStatement(lower_decl, bb1);
  appendStatement(upper_decl, bb1);
  appendStatement(end_decl, bb1);
  appendStatement(stride_decl, bb1);
  appendStatement(last_iter_decl, bb1);
  const LinearVariables linear_variables = appendLinearStarts(
      target, first_value,
      header.stride != nullptr ? copyExpression(header.stride) : buildIntVal(1),
      isIncremental, bb1);

  // step 3. Let the runtime hand out the iterations.
  // A thread that leaves a canceled region has to say that its iterations are
  // done, if others wait for them.  So it has to know which ones it would get.
  const LoopSchedule schedule =
      getLoopSchedule(target, has_dependences && canRegionBeCanceled(bb1));
  const bool use_64_runtime = use_kmpc_loop_64bit_runtime(loop_var_type, bb1);
  SgVariableDeclaration *global_tid = get_kmpc_global_tid(tid_context, bb1);
  appendStatement(global_tid, bb1);
  if (!is_distributed)
    appendCopyBarrier(target, global_tid, bb1);

  auto build_address =
      [](SgVariableDeclaration *declaration) -> SgExpression * {
    return buildExactAddressOfOp(buildVarRefExp(declaration));
  };
  SgExpression *chunk_size = buildKmpcLoopChunkArgument(
      schedule.chunk_size != nullptr ? copyExpression(schedule.chunk_size)
                                     : buildIntVal(1),
      loop_var_type, bb1);
  if (schedule.is_dispatched) {
    std::vector<SgExpression *> loop = {
        buildIntVal(schedule.kind), buildVarRefExp(lower_decl),
        buildVarRefExp(upper_decl), buildVarRefExp(stride_decl), chunk_size};
    SgStatement *start = nullptr;
    if (canRegionBeCanceled(bb1)) {
      loop.insert(loop.begin(), buildIntVal(use_64_runtime ? 8 : 4));
      start = buildFunctionCallStmt("rex_omp_start_loop", buildVoidType(),
                                    buildExprListExp(loop), bb1);
    } else {
      start = buildThreadCallStmt(get_kmpc_dispatch_init_name(use_64_runtime),
                                  global_tid, bb1, loop);
    }
    appendStatement(start, bb1);
  } else {
    const char *name = get_kmpc_for_static_init_name(use_64_runtime);
    if (is_distributed)
      name = use_64_runtime ? "rex_omp_distribute_init_8"
                            : "rex_omp_distribute_init_4";
    SgExprListExp *arguments = buildExprListExp(
        buildIntVal(0), buildVarRefExp(global_tid), buildIntVal(schedule.kind),
        build_address(last_iter_decl), build_address(lower_decl),
        build_address(upper_decl), build_address(stride_decl),
        buildVarRefExp(stride_decl), chunk_size);
    appendStatement(
        buildFunctionCallStmt(name, buildVoidType(), arguments, bb1), bb1);
  }

  // A thread runs one part of the loop, or one chunk after the other.
  SgBasicBlock *chunk_body = bb1;
  SgWhileStmt *chunks = nullptr;
  if (schedule.is_dispatched || schedule.chunk_size != nullptr) {
    SgType *logical_type = exactLogicalResultType();
    SgExpression *has_chunk = nullptr;
    if (schedule.is_dispatched)
      has_chunk = buildThreadCall(
          get_kmpc_dispatch_next_name(use_64_runtime), buildIntType(),
          global_tid, bb1,
          {build_address(last_iter_decl), build_address(lower_decl),
           build_address(upper_decl), build_address(stride_decl)});
    else if (isIncremental)
      has_chunk = buildLessOrEqualOp(buildVarRefExp(lower_decl),
                                     buildVarRefExp(end_decl), logical_type);
    else
      has_chunk = buildGreaterOrEqualOp(buildVarRefExp(lower_decl),
                                        buildVarRefExp(end_decl), logical_type);
    chunk_body = buildBasicBlock();
    chunks = buildWhileStmt(has_chunk, chunk_body);
    appendStatement(chunks, bb1);
  }

  // The upper bound of the last chunk can be beyond the end of the loop.
  SgExpression *is_beyond_end =
      isIncremental
          ? static_cast<SgExpression *>(buildGreaterThanOp(
                buildVarRefExp(upper_decl), buildVarRefExp(end_decl),
                exactLogicalResultType()))
          : buildLessThanOp(buildVarRefExp(upper_decl),
                            buildVarRefExp(end_decl), exactLogicalResultType());
  appendStatement(buildIfStmt(is_beyond_end,
                              buildAssignStatement(buildVarRefExp(upper_decl),
                                                   buildVarRefExp(end_decl)),
                              NULL),
                  chunk_body);

  detachNormalizedWorksharingLoop(target, for_loop);
  appendStatement(for_loop, chunk_body);
  replaceVariableReferences(
      for_loop, isSgVariableSymbol(orig_index->get_symbol_from_symbol_table()),
      getFirstVarSym(index_decl));
  SageInterface::setLoopLowerBound(for_loop, buildVarRefExp(lower_decl));
  SageInterface::setCanonicalForLoopInclusiveComparison(for_loop,
                                                        isIncremental);
  SageInterface::setLoopUpperBound(for_loop, buildVarRefExp(upper_decl));
  setLinearVariables(linear_variables, for_loop, index_decl);
  if (schedule.is_ordered) {
    appendToIterations(for_loop, [&](SgBasicBlock *iteration_body) {
      return buildThreadCallStmt(use_64_runtime ? "__kmpc_dispatch_fini_8"
                                                : "__kmpc_dispatch_fini_4",
                                 global_tid, iteration_body);
    });
  }
  if (!schedule.is_dispatched && schedule.chunk_size != nullptr) {
    for (SgVariableDeclaration *bound : {lower_decl, upper_decl})
      appendStatement(buildExprStatement(buildPlusAssignOp(
                          buildVarRefExp(bound), buildVarRefExp(stride_decl),
                          loop_var_type)),
                      chunk_body);
  }

  if (auto *composite = isSgOmpDistributeParallelForStatement(target))
    shareAmongThreads(composite, for_loop);

  const bool can_be_canceled = !is_distributed && canBeCanceled(for_loop);
  if (can_be_canceled)
    cancelWorksharing(for_loop, schedule.is_dispatched ? chunks : nullptr, bb1);
  if (attributes != nullptr)
    returnLoopAttributes(for_loop, attributes);

  // This should happen before the barrier is inserted.
  transOmpVariables(target, bb1, last_iter_decl);
  if (!schedule.is_dispatched)
    appendStatement(
        buildThreadCallStmt("__kmpc_for_static_fini", global_tid, bb1), bb1);
  if (!is_distributed && !hasClause(target, V_SgOmpNowaitClause))
    appendStatement(can_be_canceled ? buildEndOfCancellation(target, bb1)
                                    : buildBarrierCall(global_tid, bb1),
                    bb1);

  for (SgExpression *head : {linear_variables.lower, linear_variables.stride})
    SageInterface::discardAST(head);
  retireConsumedOmpDirective(target);

} // end trans omp for

//! Check if an OpenMP statement has a clause of type vvt
Rose_STL_Container<SgOmpClause *> getClause(SgStatement *clause_stmt,
                                            const VariantVector &vvt) {
  ASSERT_not_null(clause_stmt);
  // A taskwait directive owns its clauses without a list node.
  auto *taskwait = isSgOmpTaskwaitStatement(clause_stmt);
  SgOmpClausePtrList clauses =
      taskwait != nullptr ? taskwait->get_clauses()
                          : getOmpClauseList(clause_stmt)->get_clauses();
  return NodeQuery::queryNodeList<SgOmpClause>(clauses, vvt);
}

//! Check if an OpenMP statement has a clause of type vt
Rose_STL_Container<SgOmpClause *> getClause(SgStatement *clause_stmt,
                                            const VariantT &vt) {
  return getClause(clause_stmt, VariantVector(vt));
}

//! Check if an OpenMP statement has a clause of type vt
bool hasClause(SgStatement *clause_stmt, const VariantT &vt) {
  return !getClause(clause_stmt, vt).empty();
}

SgBasicBlock *replaceByBlock(SgStatement *directive) {
  SgBasicBlock *block = buildBasicBlock();
  replaceStatement(directive, block, true);
  appendStatement(directive, block);
  return block;
}

// The device on which a directive runs, or the value by which the runtime knows
// the default device
static SgVariableDeclaration *
buildDeviceIdDeclaration(SgStatement *directive, SgScopeStatement *scope) {
  SgType *type = buildLongLongType();
  SgExpression *device = buildLongLongIntVal(-1);
  for (SgOmpClause *clause : getClause(directive, V_SgOmpDeviceClause))
    device = copyExpression(isSgOmpDeviceClause(clause)->get_expression());
  return buildVariableDeclaration("__device_id", type,
                                  buildAssignInitializer(device, type), scope);
}

static std::string sanitize_identifier_component(const std::string &name) {
  std::string result;
  result.reserve(name.size());
  for (char c : name) {
    unsigned char uc = static_cast<unsigned char>(c);
    if (std::isalnum(uc) || c == '_')
      result.push_back(c);
    else
      result.push_back('_');
  }

  if (result.empty())
    return result;

  if (std::isdigit(static_cast<unsigned char>(result[0])))
    result.insert(result.begin(), '_');

  return result;
}

// OUT__<number>__<file>__<enclosing function>__<line of the directive>__
static std::string outlinedFunctionName(const SgStatement *directive,
                                        const SgFunctionDeclaration *function) {
  return Outliner::generateFuncName(directive) +
         sanitize_identifier_component(function->get_name().getString()) +
         "__" + std::to_string(directive->get_startOfConstruct()->get_line()) +
         "__";
}

//! A helper function to generate implicit or explicit task for either omp
//! parallel or omp task
//  Parameters:  SgNode* node: the OMP Parallel or OMP Parallel
//               std::string& wrapper_name: for C/C++, structure wrapper is used
//               to wrap all parameters. This is to return the struct name
//               ASTtools::VarSymSet_t& syms :  all variables to be passed
//               in/out the outlined function ASTtools::VarSymSet_t&pdSyms3 :
//               variables which must be passed by references, used to guide the
//               creation of struct wrapper: member using base type vs. using
//               pointer type.  The algorithm to generate this set is already
//               very conservative: after transOmpVariables() , the only exclude
//               firstprivate. In the context of OpenMP, it is equivalent to say
//               this is a set of variables which are to be passed by
//               references.
// Algorithms:
//    Set flags of the outliner to indicate desired behaviors: parameter
//    wrapping or not? translate OpenMP variables (first private, private,
//    reduction, etc) so the code to be outlined is already as simple as
//    possible (without OpenMP-specific semantics)
//
// It calls the ROSE AST outliner internally.
SgFunctionDeclaration *generateOutlinedTask(
    SgNode *node, std::string &wrapper_name, ASTtools::VarSymSet_t &syms,
    ASTtools::VarSymSet_t &pdSyms3,
    Outliner::OutlinedLocalTypeTemplatePlan &local_type_template_plan,
    bool insert_runtime_ids) {
  ROSE_ASSERT(node != NULL);
  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);

  SgOmpTaskStatement *target1 = isSgOmpTaskStatement(node);
  ROSE_ASSERT(target1 != nullptr || isSgOmpParallelStatement(node) ||
              isSgOmpTeamsStatement(node));

  if (target1 != nullptr) {
    const SgInitializedNamePtrList captured =
        collectClauseVariables(target, V_SgOmpFirstprivateClause);
    if (std::any_of(captured.begin(), captured.end(),
                    [](SgInitializedName *variable) {
                      return Outliner::capturedValueDepth(variable) > 0;
                    })) {
      SgBasicBlock *block = buildBasicBlock();
      replaceStatement(target, block, true);
      appendStatement(target, block);
      transOmpVariables(target, block);
    }
  }

  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);
  // Outliner::preprocess() only accepts a subset of statement kinds.  Parallel
  // and task bodies can legally be a bare OpenMP directive (e.g., omp single),
  // so normalize to a basic block first and lower nested directives later.
  if (isSgBasicBlock(body) == NULL) {
    SgOmpBodyStatement *body_stmt = isSgOmpBodyStatement(target);
    ROSE_ASSERT(body_stmt != NULL);
    body = ensureBasicBlockAsBodyOfOmpBodyStmt(body_stmt);
  }
  SgFunctionDeclaration *result = NULL;
  Outliner::enable_classic = false;
  Outliner::useStructureWrapper = target1 != nullptr;
  Outliner::useParameterWrapper = Outliner::useStructureWrapper;
  SgBasicBlock *body_block = Outliner::preprocess(body);

  //---------------------------------------------------------------
  //  Key step: handling special variables BEFORE actual outlining is done!!
  // Variable handling is done after Outliner::preprocess() to ensure a basic
  // block for the body, but before calling the actual outlining This simplifies
  // the outlining since firstprivate, private variables are replaced
  // with their local copies before outliner is used
  transOmpVariables(target, body_block);

  // Normalize symbol links introduced by clause-variable rewrites before
  // collecting outlined captures.
  SageInterface::rebindVariableReferencesAfterMove(body_block);

  // variable sets for private, firstprivate, reduction, and pointer
  // dereferencing (pd)
  ASTtools::VarSymSet_t pSyms, fpSyms, reductionSyms, pdSyms;

  SgFunctionDeclaration *enclosing_function =
      getEnclosingFunctionDeclaration(target);
  const string func_name = outlinedFunctionName(target, enclosing_function);

  SgGlobal *g_scope = SageInterface::getGlobalScope(body_block);
  ROSE_ASSERT(g_scope != NULL);

  //-----------------------------------------------------------------
  // Generic collection of variables to be passed as parameters of the outlined
  // functions semantically equivalent to shared variables in OpenMP
  Outliner::collectVars(body_block, body_block, syms);

  // Now decide on the parameter convention for all the parameters:
  // pass-by-value vs. pass-by-reference (pointer dereferencing)

  // Assume all parameters need to be passed by reference/pointers first
  std::copy(syms.begin(), syms.end(), std::inserter(pdSyms, pdSyms.begin()));

  SgInitializedNamePtrList fp_vars =
      collectClauseVariables(target, V_SgOmpFirstprivateClause);
  ASTtools::VarSymSet_t fp_syms, pdSyms2;
  for (SgInitializedName *variable : fp_vars) {
    SgVariableSymbol *symbol =
        isSgVariableSymbol(variable->get_symbol_from_symbol_table());
    ROSE_ASSERT(symbol != NULL);
    fp_syms.insert(symbol);
  }
  if (Outliner::useStructureWrapper)
    syms.insert(fp_syms.begin(), fp_syms.end());
  set_difference(pdSyms.begin(), pdSyms.end(), fp_syms.begin(), fp_syms.end(),
                 std::inserter(pdSyms2, pdSyms2.begin()),
                 ASTtools::VarSymLess());
  pdSyms3 = pdSyms2;
  Outliner::addArrayBounds(body_block, syms);
  // A task can run after the end of the function that made these pointers, so
  // it takes the pointers and not their addresses.
  if (target1 != nullptr)
    for (const SgVariableSymbol *symbol : syms)
      if (Outliner::isCapturePointer(symbol->get_declaration()) ||
          Outliner::isArrayBound(symbol->get_declaration()))
        pdSyms3.erase(symbol);

  // lastprivate and reduction variables cannot be excluded  since write access
  // to their shared copies

  // Capture variables used by array bounds without changing bound ownership.
  ASTtools::VarSymSet_t new_syms;
  for (const SgVariableSymbol *symbol : syms) {
    SgType *type = symbol->get_declaration()->get_type();
    while (auto *array = isSgArrayType(type)) {
      ASTtools::VarSymSet_t bound_syms;
      if (SgExpression *bound = array->get_index())
        Outliner::collectVars(bound, body_block, bound_syms);
      new_syms.insert(bound_syms.begin(), bound_syms.end());
      type = array->get_base_type();
    }
  }
  syms.insert(new_syms.begin(), new_syms.end());

  local_type_template_plan = Outliner::planTypeParameters(
      body_block, syms, Outliner::useStructureWrapper ? &pdSyms3 : nullptr);
  SgClassDeclaration *struct_decl = NULL;
  if (Outliner::useStructureWrapper)
    struct_decl = Outliner::generateParameterStructureDeclaration(
        body_block, func_name, syms, pdSyms3, g_scope,
        local_type_template_plan);
  std::set<SgInitializedName *> restoreVars;
  Outliner::OutlinedFunctionParameterBindings parameter_bindings;
  SgFunctionParameterList *runtime_parameters = nullptr;
  if (insert_runtime_ids) {
    SgType *thread_id_type = buildPointerType(SgTypeInt::createType());
    runtime_parameters = buildFunctionParameterList(
        buildInitializedName("__global_tid", thread_id_type),
        buildInitializedName("__bound_tid", thread_id_type));
  }
  result = Outliner::generateFunction(
      body_block, func_name, syms, pdSyms3, restoreVars, struct_decl, g_scope,
      local_type_template_plan, parameter_bindings, runtime_parameters);
  // insert the forward declaration
  SgFunctionDeclaration *source_call_declaration = nullptr;
  Outliner::insert(result, g_scope, body_block, source_call_declaration);
  ROSE_ASSERT(source_call_declaration != nullptr);

  // Host C outlining moves the generated definition to a synthesized source
  // file immediately in transOmpParallel.  Record the lexical source function
  // at the producer while both declarations still have their exact common
  // translation-unit owner.  A nested outline produced inside an already
  // recorded target function is itself executable device output and must join
  // the same target move transaction; leaving only a source-file prototype
  // produces an unresolved device call after the enclosing kernel is copied.
  const bool nested_target_outline =
      enable_accelerator && target_outlined_function_list != NULL &&
      std::find(target_outlined_function_list->begin(),
                target_outlined_function_list->end(),
                enclosing_function) != target_outlined_function_list->end();
  if (nested_target_outline) {
    recordTargetOutlinedFunction(result, enclosing_function);
  } else if (!enable_accelerator && SageInterface::is_C_language()) {
    recordOutlinedSourceFunctionAnchor(result, enclosing_function);
  }

  if (Outliner::useStructureWrapper)
    wrapper_name = Outliner::generatePackingStatements(
        target, syms, pdSyms3, struct_decl, local_type_template_plan);
  ROSE_ASSERT(result != NULL);

  return result;
}

static SgBasicBlock *generateArrayAssignmentStatements(
    const std::string &left_name, SgExpression *left_operand,
    const std::string &right_name, SgExpression *right_operand,
    SgScopeStatement *scope);

// Every thread of the region starts with the values that the threadprivate
// variables of a copyin clause have in the primary thread:
//   {
//     T *primary = &t;
//     #pragma omp parallel
//     {
//       if (primary != &t)
//         t = *primary;
//       __kmpc_barrier(0, __kmpc_global_thread_num(0));
//       ...
//     }
//   }
static void transOmpCopyin(SgOmpParallelStatement *target) {
  const SgInitializedNamePtrList variables =
      collectClauseVariables(target, V_SgOmpCopyinClause);
  if (variables.empty())
    return;
  SgBasicBlock *block = buildBasicBlock();
  replaceStatement(target, block, true);
  appendStatement(target, block);
  SgBasicBlock *body = ensureBasicBlockAsBodyOfOmpBodyStmt(target);
  SgStatementPtrList copies;
  for (SgInitializedName *variable : variables) {
    auto *symbol = isSgVariableSymbol(variable->get_symbol_from_symbol_table());
    const std::string name = "__" + variable->get_name().getString() +
                             "_primary_" + std::to_string(++gensym_counter);
    SgExpression *address = buildExactAddressOfOp(buildVarRefExp(symbol));
    auto *address_type = isSgPointerType(address->get_type());
    ROSE_ASSERT(address_type != nullptr);
    SgVariableDeclaration *primary = buildVariableDeclaration(
        name, address_type, buildAssignInitializer(address, address_type),
        block);
    insertStatementBefore(target, primary);
    SgExpression *value = buildVarRefExp(symbol);
    SgExpression *primary_value = buildPointerDerefExp(
        buildVarRefExp(primary), address_type->get_base_type());
    SgStatement *copy = nullptr;
    if (isSgArrayType(stripTypeAliasesAndReferences(value->get_type())))
      copy = generateArrayAssignmentStatements(name, value, name + "_value",
                                               primary_value, body);
    else
      copy = buildAssignStatement(value, primary_value);
    copies.push_back(buildIfStmt(buildNotEqualOp(buildVarRefExp(primary),
                                                 copyExpression(address),
                                                 exactLogicalResultType()),
                                 copy, nullptr));
  }
  copies.push_back(buildFunctionCallStmt(
      getKmpcRuntimeFunctionName("__kmpc_barrier"), buildVoidType(),
      buildExprListExp(
          buildIntVal(0),
          buildFunctionCallExp(
              getKmpcRuntimeFunctionName("__kmpc_global_thread_num"),
              buildIntType(), buildExprListExp(buildIntVal(0)), body)),
      body));
  prependStatementList(copies, body);
}

void transOmpParallel(SgNode *node) {
  auto *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);
  auto *parallel = isSgOmpParallelStatement(node);
  ROSE_ASSERT(parallel != nullptr || isSgOmpTeamsStatement(node) != nullptr);
  const bool can_be_canceled = parallel != nullptr && cancelRegion(parallel);

  // The number of threads, or the numbers of teams and of their threads. The
  // runtime chooses a number that is 0.
  const auto copy_value = [&](VariantT kind) -> SgExpression * {
    SgExpression *value = getClauseExpression(target, kind);
    return value != nullptr ? copyExpression(value) : nullptr;
  };
  SgExpression *if_condition = copy_value(V_SgOmpIfClause);
  std::vector<SgExpression *> sizes;
  if (parallel != nullptr) {
    if (SgExpression *threads = copy_value(V_SgOmpNumThreadsClause))
      sizes = {threads};
  } else {
    SgExpression *teams = copy_value(V_SgOmpNumTeamsClause);
    SgExpression *limit = copy_value(V_SgOmpThreadLimitClause);
    if (if_condition != nullptr) {
      teams = buildConditionalExp(if_condition,
                                  teams != nullptr ? teams : buildIntVal(0),
                                  buildIntVal(1), buildIntType());
      if_condition = nullptr;
    }
    if (teams != nullptr || limit != nullptr)
      sizes = {teams != nullptr ? teams : buildIntVal(0),
               limit != nullptr ? limit : buildIntVal(0)};
  }

  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);
  // Save preprocessing info as early as possible, avoiding mess up from the
  // outliner
  AttachedPreprocessingInfoType save_buf1, save_buf2;
  cutPreprocessingInfo(target, PreprocessingInfo::before, save_buf1);
  cutPreprocessingInfo(target, PreprocessingInfo::after, save_buf2);

  if (parallel != nullptr)
    transOmpCopyin(parallel);

  //-----------------------------------------------------------------
  // step 1: generated an outlined function as the task
  std::string wrapper_name;
  ASTtools::VarSymSet_t syms; // store all variables in the outlined task ???
  ASTtools::VarSymSet_t
      pdSyms3; // store all variables which should be passed by references (pd
               // means pointer dereferencing)
  Outliner::OutlinedLocalTypeTemplatePlan type_parameters;
  SgFunctionDeclaration *outlined_func =
      generateOutlinedTask(node, wrapper_name, syms, pdSyms3, type_parameters);
  if (!can_be_canceled)
    uncanceled_functions.insert(outlined_func);
  auto *outlined_declaration =
      isSgFunctionDeclaration(outlined_func->get_firstNondefiningDeclaration());

  SgScopeStatement *p_scope = target->get_scope();
  ROSE_ASSERT(p_scope != NULL);

  //-----------------------------------------------------------------
  // step 2: generate call to the outlined function

  // Generate the parameter list for the call to the XOMP runtime function
  SgExprListExp *parameters = NULL;
  SgVariableDeclaration *global_tid = NULL;

  // add __kmpc_fork_call (0, 2, OUT_func_xxx, &a, &sum);
  // or __kmpc_fork_call (0, 0, OUT_func_xxx); // if no variables need to be
  // passed
  SgExpression *source_location_info = buildIntVal(0);
  SgExpression *outlined_function_parameter_amount = buildIntVal(syms.size());
  SgExpression *outlined_function_argument = Outliner::buildFunctionReference(
      outlined_declaration, p_scope, type_parameters);
  SgFunctionParameterTypeList *micro_parameters =
      new SgFunctionParameterTypeList();
  micro_parameters->append_argument(buildPointerType(buildIntType()));
  micro_parameters->append_argument(buildPointerType(buildIntType()));
  micro_parameters->append_argument(SgTypeEllipse::createType());
  SgType *micro_function_type =
      buildFunctionType(buildVoidType(), micro_parameters);
  outlined_function_argument = buildCastExp(
      outlined_function_argument, buildPointerType(micro_function_type),
      SgCastExp::e_C_style_cast);
  parameters =
      buildExprListExp(source_location_info, outlined_function_parameter_amount,
                       outlined_function_argument);
  ASTtools::VarSymSet_t::iterator iter;
  for (iter = syms.begin(); iter != syms.end(); iter++) {
    const SgVariableSymbol *sb = *iter;
    SgExpression *actual_arg = buildExactAddressOfOp(
        buildVarRefExp(const_cast<SgVariableSymbol *>(sb)));
    ROSE_ASSERT(actual_arg != NULL);
    appendExpression(parameters, actual_arg);
  }
  ROSE_ASSERT(parameters != NULL);

  SgStatement *outlined_function_call = buildFunctionCallStmt(
      getKmpcRuntimeFunctionName(parallel != nullptr ? "__kmpc_fork_call"
                                                     : "__kmpc_fork_teams"),
      buildVoidType(), parameters, p_scope);
  // the head of transformed code
  SgStatement *s1 = outlined_function_call;
  // the tail of transformed code
  SgStatement *s2 = s1;

  // The runtime gets the numbers of teams and threads before the call.
  SgStatement *set_num_threads_statement = NULL;
  if (!sizes.empty()) {
    global_tid = insertGlobalTid(target);
    set_num_threads_statement =
        buildThreadCallStmt(parallel != nullptr ? "__kmpc_push_num_threads"
                                                : "__kmpc_push_num_teams",
                            global_tid, p_scope, sizes);
    // set up the head of transformed code to num_threads setter
    // the tail is still the outlined function call
    s1 = set_num_threads_statement;
  };

  // transform the if clause
  // the head of transformed code will be the if statement in this case
  if (if_condition != NULL) {
    if (global_tid == nullptr)
      global_tid = insertGlobalTid(target);
    parameters = buildExprListExp(
        buildExactAddressOfOp(buildVarRefExp(global_tid)), buildIntVal(0));
    ASTtools::VarSymSet_t::iterator iter;
    for (iter = syms.begin(); iter != syms.end(); iter++) {
      const SgVariableSymbol *sb = *iter;
      SgExpression *actual_arg = buildExactAddressOfOp(
          buildVarRefExp(const_cast<SgVariableSymbol *>(sb)));
      ROSE_ASSERT(actual_arg != NULL);
      appendExpression(parameters, actual_arg);
    }
    // The team of one thread keeps the constructs of the region apart from a
    // parallel region around it.
    SgBasicBlock *false_body = buildBasicBlock(
        buildThreadCallStmt("__kmpc_serialized_parallel", global_tid, p_scope),
        buildExprStatement(buildFunctionCallExp(
            Outliner::buildFunctionReference(outlined_declaration, p_scope,
                                             type_parameters),
            buildVoidType(), parameters)),
        buildThreadCallStmt("__kmpc_end_serialized_parallel", global_tid,
                            p_scope));
    SgIfStmt *if_statement = buildIfStmt(if_condition, s1, false_body);

    // the head and tail are both changed to the if statement because all the
    // other transformed code are included as children of if statement
    s1 = if_statement;
    s2 = s1;
  };

  SageInterface::replaceStatement(target, s1, true);

  // Keep preprocessing information
  // I have to use cut-paste instead of direct move since
  // the preprocessing information may be moved to a wrong place during
  // outlining while the destination node is unknown until the outlining is
  // done.
  pastePreprocessingInfo(s1, PreprocessingInfo::before, save_buf1);

  // we can only set up the relationship between these two statements now,
  // because ROSE requires that the targeting location must have the parent
  // info, which is not available until "pastePreprocessingInfo" right above.
  if (set_num_threads_statement != NULL) {
    SageInterface::insertStatementAfter(set_num_threads_statement,
                                        outlined_function_call);
  };

  pastePreprocessingInfo(s2, PreprocessingInfo::after, save_buf2);

  retireConsumedOmpDirective(target);
  // Keep outlined procedures in the original file for C++. C++ currently hits
  // qualification/ODR issues when outlined functions are moved to a synthesized
  // source file.
  if (!enable_accelerator && !SageInterface::is_Cxx_language()) {
    // Generate a new source file for the outlined function if necessary
    if (cpu_outlined_file == NULL) {
      cpu_outlined_file = generate_outlined_function_file(outlined_func, "");
    }
    SgSourceFile *outlined_owner =
        SageInterface::getEnclosingSourceFile(outlined_func, true);
    if (outlined_owner == NULL) {
      fprintf(stderr,
              "REX_OMP_INVARIANT[cpu-outlined-function-owner]: function=%p "
              "has no exact source-file owner\n",
              static_cast<void *>(outlined_func));
      ROSE_ABORT();
    }
    if (outlined_owner == cpu_outlined_file) {
      SgGlobal *output_scope = cpu_outlined_file->get_globalScope();
      if (output_scope == NULL || outlined_func->get_parent() != output_scope ||
          outlined_func->get_scope() != output_scope ||
          !output_scope->statementExistsInScope(outlined_func) ||
          outlined_func->get_file_info() == NULL ||
          outlined_func->get_file_info()->get_physical_file_id() !=
              output_scope->get_file_info()->get_physical_file_id()) {
        fprintf(stderr,
                "REX_OMP_INVARIANT[cpu-outlined-function-owner]: nested "
                "function=%p is not published exactly in its existing output "
                "translation unit\n",
                static_cast<void *>(outlined_func));
        ROSE_ABORT();
      }
    } else {
      // The cross-file move transaction validates and commits every
      // clause-variable identity from the deep-copy map before detaching the
      // original function. A nested outline already constructed in the output
      // file has no move transaction and is validated in place above.
      move_outlined_function(outlined_func, cpu_outlined_file);
    }
  }
}

void failUnsupportedClause(SgStatement *directive, const char *unsupported) {
  int line = 0;
  // The inner parts of a combined directive have no position of their own.
  for (; directive != nullptr && line <= 0;
       directive = isSgStatement(directive->get_parent()))
    line = directive->get_startOfConstruct()->get_line();
  std::cerr << "REX_OMP_LOWERING_UNSUPPORTED[clause]: line " << line << ": "
            << unsupported << " cannot be lowered yet" << std::endl;
  ROSE_ABORT();
}

static bool isPointerOrArray(SgType *type) {
  type = stripTypeAliasesAndReferences(type);
  return isSgPointerType(type) != nullptr || isSgArrayType(type) != nullptr;
}

// The dimensions of a mapped array that a kernel addresses as one. Kernels are
// C++, where the arrays that a pointer points to have constant bounds.
static size_t flatDimensions(SgType *type) {
  const std::vector<SgExpression *> extents =
      getDeclaredArrayDimensionExtents(type, 1);
  ROSE_ASSERT(!extents.empty());
  const bool is_constant =
      std::all_of(extents.begin() + 1, extents.end(),
                  SageInterface::isIntegralConstantExpression);
  return is_constant ? 1 : extents.size();
}

// The type of an array with the values of its bounds instead of the names of
// the source, which the declaration of a kernel can precede
static SgType *buildTypeWithBoundValues(SgType *type) {
  SgArrayType *array = isSgArrayType(type);
  if (array == nullptr)
    return type;
  const auto bound =
      SageInterface::positiveIntegralConstant(array->get_index());
  ROSE_ASSERT(bound);
  return buildArrayType(buildTypeWithBoundValues(array->get_base_type()),
                        buildUnsignedLongVal(*bound));
}

// Declare the pointer that replaces a mapped array or pointer in a kernel.
//
// The device pointer is a semantic placeholder consumed by the outlining
// transaction.  It must participate in symbol lookup and copy/remapping, but it
// is not a lexical declaration in either the host driver or the outlined
// kernel.  Keep it under the scope's explicit non-output owner until every
// rewritten reference has been remapped to a kernel parameter.
static SgVariableSymbol *
declareDevicePointer(SgVariableSymbol *variable, SgBasicBlock *body,
                     GpuOffloadLoweringContext &offload_ctx) {
  const size_t dimensions = flatDimensions(variable->get_type());
  SgType *element_type = getOmpArraySectionElementType(
      variable->get_type(), dimensions, "device-placeholder");
  SgType *source_element_type = getOmpArraySectionSourceElementType(
      getExactCxxSourceType(variable->get_declaration(),
                            "device-placeholder-source"),
      element_type, dimensions, "device-placeholder-source");
  SgType *type = buildPointerType(buildTypeWithBoundValues(element_type));
  SgType *source_type =
      buildPointerType(buildTypeWithBoundValues(source_element_type));
  ROSE_ASSERT(
      SageInterface::cxxSourceTypeMatchesSemanticType(source_type, type));

  SgVariableDeclaration *declaration =
      buildSemanticAuxiliaryVariableDeclaration(
          "_dev_" + variable->get_name().getString(), type, NULL, body);
  SgInitializedName *name = SageInterface::getFirstInitializedName(declaration);
  ROSE_ASSERT(name != nullptr && name->get_type() == type);
  if (source_type != type)
    name->set_cxx_source_type(source_type);
  offload_ctx.semantic_device_placeholders.push_back(declaration);
  return getFirstVarSym(declaration);
}

// Address an element of an array with variable bounds through one dimension.
// extents are the sizes of the inner dimensions.
static void
flattenArrayElement(SgVarRefExp *reference, SgType *element_type,
                    const std::vector<SgVariableDeclaration *> &extents) {
  std::vector<SgExpression *> subscripts;
  SgExpression *element = reference;
  SgCastExp *decay = nullptr;
  while (subscripts.size() <= extents.size()) {
    SgExpression *parent = isSgExpression(element->get_parent());
    // An array is used through its address, a pointer through its value.
    if (auto *cast = isSgCastExp(parent);
        cast != nullptr &&
        cast->get_cast_type() == SgCastExp::e_implicit_cast) {
      decay = cast;
      parent = isSgExpression(cast->get_parent());
      if (isSgPntrArrRefExp(parent) == nullptr)
        break;
    }
    auto *subscript = isSgPntrArrRefExp(parent);
    if (subscript == nullptr || (subscript->get_lhs_operand() != element &&
                                 subscript->get_lhs_operand() != decay))
      break;
    subscripts.push_back(subscript->get_rhs_operand());
    element = subscript;
    decay = nullptr;
  }
  if (SgSizeOfOp *size = isSgSizeOfOp(element->get_parent());
      size != nullptr && !subscripts.empty()) {
    SgExpression *value = buildSizeOfOp(element_type, size->get_type());
    for (size_t i = subscripts.size() - 1; i < extents.size(); ++i)
      value =
          buildMultiplyOp(value, buildVarRefExp(extents[i]), size->get_type());
    // The operand is evaluated if its size varies: sizeof(a[i++])
    if (auto *part =
            isSgArrayType(stripTypeAliasesAndReferences(element->get_type()));
        part != nullptr && part->get_is_variable_length_array())
      for (SgExpression *subscript : subscripts)
        value =
            buildCommaOpExp(copyExpression(subscript), value, size->get_type());
    replaceExpression(size, value);
    return;
  }
  // The address of the first element of a row is a pointer to an element, too.
  const bool is_row = subscripts.size() == extents.size() && decay != nullptr;
  if (subscripts.size() != extents.size() + 1 && !is_row)
    failUnsupportedClause(
        getEnclosingStatement(reference),
        "a part of an array with variable bounds in a target region");

  SgType *index_type = buildLongLongType();
  SgExpression *index =
      buildCastExp(copyExpression(subscripts.front()), index_type);
  for (size_t i = 0; i < extents.size(); ++i) {
    index = buildMultiplyOp(index, buildVarRefExp(extents[i]), index_type);
    if (i + 1 < subscripts.size())
      index = buildAddOp(index, copyExpression(subscripts[i + 1]), index_type);
  }
  SgType *pointer_type = buildPointerType(element_type);
  SgExpression *start =
      buildCastExp(buildVarRefExp(reference->get_symbol()), pointer_type);
  if (is_row)
    replaceExpression(decay, buildAddOp(start, index, pointer_type));
  else
    replaceExpression(element, buildPntrArrRefExp(start, index, element_type));
}

// Kernels are C++, where the arrays that a pointer points to have constant
// bounds. The bounds of other arrays are computed ahead of the directive:
//   long long __a_extent_1 = sizeof(a[0]) / sizeof(a[0][0]);
void flattenVariableArrays(SgOmpClauseBodyStatement *target) {
  struct FlatArray {
    SgType *element_type;
    std::vector<SgVariableDeclaration *> extents;
  };
  std::map<SgVariableSymbol *, FlatArray> arrays;
  std::vector<SgVarRefExp *> references;
  for (SgVarRefExp *reference : SageInterface::querySubTree<SgVarRefExp>(
           target->get_body(), V_SgVarRefExp)) {
    SgVariableSymbol *variable = reference->get_symbol();
    SgScopeStatement *scope = variable->get_declaration()->get_scope();
    if (isPointerOrArray(variable->get_type()) &&
        flatDimensions(variable->get_type()) > 1 &&
        !isAncestor(target, scope) &&
        !shouldSkipOpenMPClauseVarRefRewrite(reference))
      references.push_back(reference);
  }
  if (references.empty())
    return;

  SgBasicBlock *block = replaceByBlock(target);
  SgType *extent_type = buildLongLongType();
  for (SgVarRefExp *reference : references) {
    SgVariableSymbol *variable = reference->get_symbol();
    const auto known = arrays.emplace(variable, FlatArray());
    if (!known.second)
      continue;
    FlatArray &array = known.first->second;
    const size_t dimensions = flatDimensions(variable->get_type());
    const std::vector<SgExpression *> bounds =
        getDeclaredArrayDimensionExtents(variable->get_type(), 1);
    for (size_t i = 1; i < dimensions; ++i) {
      array.extents.push_back(buildVariableDeclaration(
          "__" + variable->get_name().getString() + "_extent_" +
              std::to_string(i),
          extent_type,
          buildAssignInitializer(buildArrayExtent(reference, i, bounds[i]),
                                 extent_type),
          block));
      insertStatementBefore(target, array.extents.back());
    }
    array.element_type = getOmpArraySectionElementType(
        variable->get_type(), dimensions, "variable-array-element");
  }
  // Subscripts can have uses too, which come later in the list.
  for (auto it = references.rbegin(); it != references.rend(); ++it) {
    const FlatArray &array = arrays.at((*it)->get_symbol());
    flattenArrayElement(*it, array.element_type, array.extents);
  }
}

// Replace the uses of a mapped array or pointer in a kernel.
static void replaceByDevicePointer(SgVariableSymbol *variable,
                                   SgVariableSymbol *device_pointer,
                                   SgBasicBlock *body) {
  SgType *array_type =
      isSgArrayType(stripTypeAliasesAndReferences(variable->get_type()));
  const std::vector<SgVarRefExp *> references =
      SageInterface::querySubTree<SgVarRefExp>(body, V_SgVarRefExp);
  // Subscripts can have uses too, which come later in the list.
  for (auto it = references.rbegin(); it != references.rend(); ++it) {
    SgVarRefExp *reference = *it;
    if (reference->get_symbol() != variable ||
        shouldSkipOpenMPClauseVarRefRewrite(reference))
      continue;
    // Most uses of an array are uses of the address of its first element.
    SgNode *parent = reference->get_parent();
    auto *subscript = isSgPntrArrRefExp(parent);
    auto *cast = isSgCastExp(parent);
    const bool decays =
        cast != nullptr &&
        cast->get_semantic_conversion_kind() ==
            SgCastExp::e_semantic_conversion_ArrayToPointerDecay;
    if (array_type == nullptr || decays ||
        (subscript != nullptr && subscript->get_lhs_operand() == reference)) {
      rebindTransformedVariableReference(reference, variable, device_pointer,
                                         "accelerator-variable-substitution");
      if (decays)
        cast->set_semantic_conversion_kind(
            SgCastExp::e_semantic_conversion_LValueToRValue);
      continue;
    }
    replaceExpression(
        reference,
        buildPointerDerefExp(buildCastExp(buildVarRefExp(device_pointer),
                                          buildPointerType(array_type)),
                             array_type));
  }
}

static std::vector<ExpandedMapEntry>
collectExpandedMapItems(SgStatement *target,
                        MapperExpressionStorage &mapper_expressions) {
  std::vector<ExpandedMapEntry> entries;
  for (SgOmpClause *clause : getClause(target, V_SgOmpMapClause)) {
    const std::vector<ExpandedMapEntry> items =
        collectExpandedMapItemsForClause(target, isSgOmpMapClause(clause),
                                         mapper_expressions);
    entries.insert(entries.end(), items.begin(), items.end());
  }
  return entries;
}

// How a map clause reaches a list item from its variable
struct MapItemPath {
  SgVarRefExp *variable = nullptr;
  // The other pointers on the way to the item, from the variable to the item
  std::vector<SgExpression *> pointers;
  // The first access to a member of the variable or of what it points to, if
  // the item is in the same storage: SgDotExp or SgArrowExp
  SgBinaryOp *member = nullptr;
};

static MapItemPath findMapItemPath(SgExpression *item) {
  MapItemPath path;
  SgExpression *expression = item;
  auto follow_pointer = [&](SgExpression *pointer) {
    pointer = stripNoopCastsAndParens(pointer);
    // An array is the address of its first element.
    if (isSgArrayType(stripTypeAliasesAndReferences(pointer->get_type())) ==
            nullptr &&
        isSgVarRefExp(pointer) == nullptr) {
      path.pointers.insert(path.pointers.begin(), pointer);
      path.member = nullptr;
    }
    expression = pointer;
  };
  while (true) {
    expression = stripNoopCastsAndParens(expression);
    if (SgVarRefExp *variable = isSgVarRefExp(expression)) {
      path.variable = variable;
      return path;
    }
    if (auto *member = isSgDotExp(expression)) {
      path.member = member;
      expression = member->get_lhs_operand();
    } else if (auto *member = isSgArrowExp(expression)) {
      path.member = member;
      follow_pointer(member->get_lhs_operand());
    } else if (auto *element = isSgPntrArrRefExp(expression)) {
      follow_pointer(element->get_lhs_operand());
    } else if (auto *target = isSgPointerDerefExp(expression)) {
      follow_pointer(target->get_operand());
    } else {
      failUnsupportedClause(getEnclosingStatement(item),
                            "a map clause with this list item");
    }
  }
}

static SgVariableSymbol *getMember(SgBinaryOp *access) {
  SgVarRefExp *member =
      isSgVarRefExp(stripNoopCastsAndParens(access->get_rhs_operand()));
  ROSE_ASSERT(member != nullptr);
  return member->get_symbol();
}

static SgExpression *mappedExpression(const ExpandedMapEntry &entry) {
  return entry.kind == ExpandedMapEntryKind::direct_item
             ? entry.direct_item.expression
             : entry.section_base_expression;
}

static SgVariableSymbol *mappedVariable(const ExpandedMapEntry &entry) {
  return extractClauseVariableSymbol(mappedExpression(entry));
}

// Whether one list item is a part of the storage of another one
static bool isPartOf(SgExpression *part, SgExpression *item) {
  while (!isSameStorage(part, item)) {
    if (auto *member = isSgDotExp(part))
      part = member->get_lhs_operand();
    else if (auto *element = isSgPntrArrRefExp(part))
      part = element->get_lhs_operand();
    else
      return false;
    if (isPointerType(stripNoopCastsAndParens(part)->get_type()))
      return false;
    part = stripNoopCastsAndParens(part);
  }
  return true;
}

// The positions of members in their class, or nothing if the order of the
// addresses can be another one
static std::optional<std::pair<size_t, size_t>>
findMemberRange(const std::vector<SgBinaryOp *> &members) {
  std::pair<size_t, size_t> range = {0, 0};
  std::vector<SgInitializedName *> names;
  for (size_t i = 0; i < members.size(); ++i) {
    SgInitializedName *name = getMember(members[i])->get_declaration();
    SgClassDefinition *definition = isSgClassDefinition(name->get_scope());
    if (definition == nullptr ||
        definition->get_declaration()->get_class_type() ==
            SgClassDeclaration::e_union ||
        !definition->get_inheritances().empty())
      return {};
    if (i == 0) {
      for (SgDeclarationStatement *declaration : definition->get_members())
        if (auto *variables = isSgVariableDeclaration(declaration))
          names.insert(names.end(), variables->get_variables().begin(),
                       variables->get_variables().end());
    }
    const auto position = std::find(names.begin(), names.end(), name);
    if (position == names.end() ||
        members[i]->variantT() != members[0]->variantT() ||
        !isSameStorage(members[i]->get_lhs_operand(),
                       members[0]->get_lhs_operand()))
      return {};
    auto is_before = [&](size_t a, size_t b) {
      return std::find(names.begin(), names.end(),
                       getMember(members[a])->get_declaration()) <
             std::find(names.begin(), names.end(),
                       getMember(members[b])->get_declaration());
    };
    if (is_before(i, range.first))
      range.first = i;
    if (is_before(range.second, i))
      range.second = i;
  }
  return range;
}

static SgExpression *buildAddressOf(SgExpression *expression) {
  return buildExactAddressOfOp(copyExpression(expression));
}

// An argument for something else than a list item
static ExpandedMapEntry buildMapEntry(SgExpression *variable,
                                      SgExpression *base, SgExpression *address,
                                      SgExpression *size, int flags,
                                      MapperExpressionStorage &storage) {
  for (SgExpression *expression : {base, address, size})
    storage.retain(expression);
  ExpandedMapEntry entry;
  entry.direct_item.expression = variable;
  entry.direct_item.base = base;
  entry.direct_item.address = address;
  entry.direct_item.size = size;
  entry.direct_item.runtime_flag_bits = flags;
  return entry;
}

// Let the pointers on the way to a list item, except the first ones, point to
// their targets on the device.
static void appendAttachments(const ExpandedMapEntry &entry, size_t first,
                              SgStatement *directive,
                              std::vector<ExpandedMapEntry> &entries,
                              MapperExpressionStorage &storage) {
  if (isSgOmpTargetExitDataStatement(directive) ||
      isSgOmpTargetUpdateStatement(directive))
    return;
  const MapItemPath path = findMapItemPath(mappedExpression(entry));
  SgScopeStatement *scope = directive->get_scope();
  for (size_t i = first; i < path.pointers.size(); ++i) {
    SgExpression *target = nullptr;
    if (i + 1 < path.pointers.size()) {
      target = buildAddressOf(path.pointers[i + 1]);
    } else if (entry.kind != ExpandedMapEntryKind::direct_item) {
      target = copyExpression(entry.section_base_expression);
      target = buildAddOp(
          target, copyExpression(entry.section_dimensions.front().lower),
          target->get_type());
    } else {
      MapArgumentExpressions argument =
          buildResolvedMapItemArgumentExpressions(entry.direct_item, scope);
      for (SgExpression *unused :
           {argument.mapping_base_expression, argument.mapping_size_expression,
            argument.mapping_type_expression})
        SageInterface::discardAST(unused);
      target = argument.mapping_expression;
    }
    entries.push_back(buildMapEntry(
        path.variable, buildAddressOf(path.pointers[i]), target,
        buildSizeOfOp(copyExpression(path.pointers[i]),
                      SageInterface::requireTargetSizeType(scope)),
        OMP_TGT_MAPTYPE_ATTACH, storage));
  }
}

// Complete the list items of a directive for the runtime:
//
// - A pointer has to point to its target on the device, too. That takes one
//   more argument for a list item like s.p[0:n].
// - Several members of an object are in one piece of memory on the device. The
//   first argument for them is their object.
// - A kernel has one parameter for a variable, even if only parts of the
//   variable or of what it points to are list items.
//
// uses are the uses of variables in the region of a kernel.
static std::vector<ExpandedMapEntry> completeMapEntries(
    const std::vector<ExpandedMapEntry> &entries, SgStatement *directive,
    const std::vector<SgVarRefExp *> &uses, MapperExpressionStorage &storage) {
  if (isSgOmpTargetUpdateStatement(directive))
    return entries;
  SgScopeStatement *scope = directive->get_scope();
  auto retain = [&](SgExpression *expression) {
    storage.retain(expression);
    return expression;
  };
  auto is_pointer = [](SgExpression *expression) {
    return isSgPointerType(stripTypeAliasesAndReferences(
               expression->get_type())) != nullptr;
  };
  auto build_implicit = [&](SgExpression *expression,
                            SgOmpClause::omp_map_operator_enum operation) {
    ExpandedMapEntry entry;
    entry.direct_item.expression = expression;
    entry.direct_item.map_operator = operation;
    entry.direct_item.runtime_flag_bits = OMP_TGT_MAPTYPE_IMPLICIT;
    return entry;
  };

  std::vector<ExpandedMapEntry> result;
  std::set<SgVariableSymbol *> finished;
  for (const ExpandedMapEntry &first : entries) {
    SgVariableSymbol *variable = mappedVariable(first);
    if (!finished.insert(variable).second)
      continue;
    // The items that are the variable or a section of it, members, and items
    // behind other pointers
    std::vector<ExpandedMapEntry> whole, members, targets;
    SgVarRefExp *root = nullptr;
    for (const ExpandedMapEntry &entry : entries) {
      if (mappedVariable(entry) != variable)
        continue;
      const MapItemPath path = findMapItemPath(mappedExpression(entry));
      root = path.variable;
      (!path.pointers.empty()   ? targets
       : path.member != nullptr ? members
                                : whole)
          .push_back(entry);
    }
    std::vector<SgVarRefExp *> variable_uses;
    for (SgVarRefExp *use : uses)
      if (use->get_symbol() == variable)
        variable_uses.push_back(use);
    const bool is_used = !variable_uses.empty();
    const bool is_array =
        isSgArrayType(stripTypeAliasesAndReferences(root->get_type())) !=
        nullptr;

    // Map what the kernel uses of an object besides the items.
    if (is_used && whole.empty()) {
      std::vector<SgBinaryOp *> used_members;
      if (!is_pointer(root)) {
        for (SgVarRefExp *use : variable_uses) {
          SgExpression *expression = use;
          while (isSgCastExp(expression->get_parent()))
            expression = isSgExpression(expression->get_parent());
          auto *member = isSgDotExp(expression->get_parent());
          if (member == nullptr || is_array) {
            whole.push_back(
                build_implicit(root, SgOmpClause::e_omp_map_tofrom));
            break;
          }
          if (std::none_of(used_members.begin(), used_members.end(),
                           [&](SgBinaryOp *other) {
                             return getMember(other) == getMember(member);
                           }))
            used_members.push_back(member);
        }
      }
      if (whole.empty()) {
        const size_t explicit_members = members.size();
        for (SgBinaryOp *member : used_members) {
          bool is_mapped = false;
          for (size_t i = 0; i < explicit_members; ++i)
            is_mapped |=
                getMember(
                    findMapItemPath(mappedExpression(members[i])).member) ==
                getMember(member);
          if (!is_mapped)
            members.push_back(build_implicit(
                retain(copyExpression(member)),
                is_pointer(member) ? SgOmpClause::e_omp_map_to
                                   : SgOmpClause::e_omp_map_tofrom));
        }
        for (const ExpandedMapEntry &target : targets) {
          SgExpression *pointer =
              findMapItemPath(mappedExpression(target)).pointers.front();
          if (std::none_of(members.begin(), members.end(),
                           [&](const ExpandedMapEntry &member) {
                             return isPartOf(pointer, mappedExpression(member));
                           }))
            members.push_back(
                build_implicit(pointer, SgOmpClause::e_omp_map_to));
        }
      }
    }

    auto root_address = [&] {
      return is_array || is_pointer(root) ? copyExpression(root)
                                          : buildAddressOf(root);
    };
    bool needs_parameter = is_used;
    size_t object = result.size();
    bool has_object = false;
    // The kernel gets the target of a pointer, not the pointer.
    const auto parameter_item = std::find_if(
        whole.begin(), whole.end(), [&](const ExpandedMapEntry &entry) {
          return entry.kind != ExpandedMapEntryKind::direct_item ||
                 !is_pointer(entry.direct_item.expression) ||
                 entry.direct_item.is_implicit_base_pointer ||
                 isArraySectionReference(entry.direct_item.expression);
        });
    for (auto entry = whole.begin(); entry != whole.end(); ++entry) {
      // Items like a[2] and a[2][0:n]
      if (isSgVarRefExp(stripNoopCastsAndParens(getArraySectionBaseExpression(
              mappedExpression(*entry)))) == nullptr)
        entry->direct_item.base = retain(root_address());
      if (entry == parameter_item) {
        entry->direct_item.is_kernel_argument = is_used;
        needs_parameter = false;
        object = result.size();
        has_object = whole.size() == 1 &&
                     entry->kind == ExpandedMapEntryKind::direct_item;
      }
      result.push_back(*entry);
    }
    if (whole.empty() && members.size() > 1) {
      std::vector<SgBinaryOp *> accesses;
      for (const ExpandedMapEntry &entry : members) {
        if (entry.kind != ExpandedMapEntryKind::direct_item)
          failUnsupportedClause(directive,
                                "a mapper for one of several mapped members");
        accesses.push_back(findMapItemPath(mappedExpression(entry)).member);
      }
      SgType *address_type = buildPointerType(buildCharType());
      SgType *size_type = SageInterface::requireTargetSizeType(scope);
      if (const auto range = findMemberRange(accesses)) {
        const ExpandedMapEntry &last = members[range->second];
        SgType *last_type =
            stripTypeAliasesAndReferences(accesses[range->second]->get_type());
        SgArrayType *last_array = isSgArrayType(last_type);
        SgExpression *end = nullptr;
        if (last_array != nullptr &&
            (last_array->get_index() == nullptr ||
             isSgNullExpression(last_array->get_index()) != nullptr)) {
          // Only the item knows the size of an array without a bound.
          MapArgumentExpressions argument =
              buildResolvedMapItemArgumentExpressions(last.direct_item, scope);
          SageInterface::discardAST(argument.mapping_base_expression);
          SageInterface::discardAST(argument.mapping_type_expression);
          end = buildAddOp(
              buildCastExp(argument.mapping_expression, address_type),
              argument.mapping_size_expression, address_type);
        } else {
          SgExpression *address = buildAddressOf(accesses[range->second]);
          end = buildCastExp(
              buildAddOp(address, buildIntVal(1), address->get_type()),
              address_type);
        }
        result.push_back(buildMapEntry(
            root, root_address(), buildAddressOf(accesses[range->first]),
            buildSubtractOp(end,
                            buildCastExp(buildAddressOf(accesses[range->first]),
                                         address_type),
                            size_type),
            0, storage));
      } else if (!is_pointer(root)) {
        result.push_back(buildMapEntry(
            root, root_address(), root_address(),
            buildSizeOfOp(copyExpression(root), size_type), 0, storage));
      } else {
        SgBinaryOp *access = accesses.front();
        for (SgBinaryOp *other : accesses)
          if (other->variantT() != access->variantT() ||
              !isSameStorage(other->get_lhs_operand(),
                             access->get_lhs_operand()))
            failUnsupportedClause(directive,
                                  "maps of members of several objects");
        SgExpression *whole_object = copyExpression(access->get_lhs_operand());
        SgExpression *address = nullptr;
        if (isSgArrowExp(access) != nullptr) {
          address = copyExpression(whole_object);
          whole_object = buildPointerDerefExp(
              whole_object, isSgPointerType(stripTypeAliasesAndReferences(
                                                whole_object->get_type()))
                                ->get_base_type());
        } else {
          address = buildAddressOf(whole_object);
        }
        result.push_back(buildMapEntry(root, root_address(), address,
                                       buildSizeOfOp(whole_object, size_type),
                                       0, storage));
      }
      object = result.size() - 1;
      has_object = true;
      result.back().direct_item.is_kernel_argument = needs_parameter;
      needs_parameter = false;
    }
    for (ExpandedMapEntry &entry : members) {
      ResolvedMapItem &item = entry.direct_item;
      item.base = retain(root_address());
      if (has_object)
        item.object_distance = result.size() - object;
      else
        item.is_kernel_argument = needs_parameter;
      result.push_back(entry);
      needs_parameter = false;
    }
    if (needs_parameter) {
      result.push_back(buildMapEntry(root, root_address(), root_address(),
                                     buildIntVal(0), OMP_TGT_MAPTYPE_IMPLICIT,
                                     storage));
      result.back().direct_item.is_kernel_argument = true;
    }

    for (const ExpandedMapEntry &entry : targets) {
      result.push_back(entry);
      appendAttachments(entry, 0, directive, result, storage);
    }
  }
  return result;
}

static bool hasPrivateCopy(SgBasicBlock *body, SgInitializedName *variable) {
  for (SgNode *node : NodeQuery::querySubTree(body, V_SgOmpClauseBodyStatement))
    for (VariantT kind : {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause,
                          V_SgOmpLastprivateClause, V_SgOmpReductionClause})
      if (isInClauseVariableList(variable, isSgOmpClauseBodyStatement(node),
                                 kind))
        return true;
  return false;
}

// A directive in a kernel can have private copies of a mapped array. Then the
// array itself needs a variable, too:
//   int (&a_mapped)[2] = *(int (*)[2])_dev_a;
static void declareOriginal(SgVariableSymbol *variable,
                            SgVariableSymbol *device_pointer,
                            SgBasicBlock *body) {
  SgType *type = Rose::AST::referencedType(variable->get_type());
  SgExpression *value = buildVarRefExp(device_pointer);
  if (isSgArrayType(stripTypeAliasesAndReferences(type)) != nullptr)
    value =
        buildPointerDerefExp(buildCastExp(value, buildPointerType(type)), type);
  type = buildReferenceType(type);
  SgVariableDeclaration *original = buildVariableDeclaration(
      generateUniqueVariableName(
          body, variable->get_name().getString() + "_mapped"),
      type, buildAssignInitializer(value, type), body);
  replaceVariableReferences(body, {{variable, getFirstVarSym(original)}});
  prependStatement(original, body);
}

// Find the arguments for the launch of a kernel and the variables that the
// kernel gets for them. Pointers to the copies on the device replace arrays.
static ASTtools::VarSymSet_t
mapKernelVariables(SgOmpClauseBodyStatement *target, MapArguments &arguments,
                   MapperExpressionStorage &mapper_expressions,
                   GpuOffloadLoweringContext &offload_ctx) {
  std::vector<ExpandedMapEntry> entries =
      collectExpandedMapItems(target, mapper_expressions);
  // Implicit base pointers come first.
  if (!hasDynamicExpandedMapEntries(entries))
    std::stable_sort(
        entries.begin(), entries.end(),
        [](const ExpandedMapEntry &lhs, const ExpandedMapEntry &rhs) {
          return lhs.direct_item.is_implicit_base_pointer &&
                 !rhs.direct_item.is_implicit_base_pointer;
        });

  SgBasicBlock *body = ensureBasicBlockAsBodyOfOmpBodyStmt(target);
  const std::vector<SgVarRefExp *> uses =
      SageInterface::querySubTree<SgVarRefExp>(body, V_SgVarRefExp);
  // Collapsed loops use some variables only ahead of the kernel.
  entries.erase(
      std::remove_if(entries.begin(), entries.end(),
                     [&](const ExpandedMapEntry &entry) {
                       SgVariableSymbol *variable = mappedVariable(entry);
                       return isImplicitTargetMapVariable(target, variable) &&
                              std::none_of(uses.begin(), uses.end(),
                                           [&](SgVarRefExp *use) {
                                             return use->get_symbol() ==
                                                    variable;
                                           });
                     }),
      entries.end());
  entries = completeMapEntries(entries, target, uses, mapper_expressions);

  // What the kernel gets for a variable
  std::map<SgVariableSymbol *, SgVariableSymbol *> captures;
  for (const ExpandedMapEntry &entry : entries) {
    if (entry.direct_item.address != nullptr)
      continue;
    SgVariableSymbol *variable = mappedVariable(entry);
    if (std::none_of(uses.begin(), uses.end(), [&](SgVarRefExp *use) {
          return use->get_symbol() == variable;
        }))
      continue;
    SgType *type = stripTypeAliasesAndReferences(variable->get_type());
    const bool is_array =
        isSgArrayType(type) != nullptr ||
        (isSgPointerType(type) != nullptr &&
         (entry.kind != ExpandedMapEntryKind::direct_item ||
          isArraySectionReference(entry.direct_item.expression)));
    SgVariableSymbol *&capture = captures[variable];
    if (capture == nullptr)
      capture = variable;
    if (is_array && capture == variable) {
      capture = declareDevicePointer(variable, body, offload_ctx);
      if (hasPrivateCopy(body, variable->get_declaration()))
        declareOriginal(variable, capture, body);
      else
        replaceByDevicePointer(variable, capture, body);
    }
  }

  ASTtools::VarSymSet_t symbols;
  for (ExpandedMapEntry &entry : entries) {
    ResolvedMapItem &item = entry.direct_item;
    // An implicit list item can be larger than what is on the device already.
    if (item.address == nullptr &&
        isImplicitTargetMapVariable(target, mappedVariable(entry)))
      item.runtime_flag_bits |= OMP_TGT_MAPTYPE_IMPLICIT;
    if (item.direct_variable_symbol != nullptr && item.address == nullptr &&
        captures.count(item.direct_variable_symbol) != 0) {
      item.is_implicit_target_variable =
          isImplicitTargetMapVariable(target, item.direct_variable_symbol);
      // The threads share the variable of a map clause.
      item.use_literal_target_param =
          canUseLiteralTargetParam(target, item.direct_variable_symbol,
                                   item.map_operator) &&
          (item.is_implicit_target_variable ||
           !mayChange(body, item.direct_variable_symbol->get_declaration()));
      if (item.use_literal_target_param)
        offload_ctx.literal_target_param_syms.insert(
            item.direct_variable_symbol);
    }
    if (!item.is_kernel_argument)
      continue;
    SgVariableSymbol *capture = captures.at(mappedVariable(entry));
    if (!symbols.insert(capture).second) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[kernel-argument]: %s has several "
              "kernel arguments\n",
              capture->get_name().getString().c_str());
      ROSE_ABORT();
    }
    offload_ctx.argument_captures.push_back(capture);
  }
  arguments = buildMapArguments(entries, target->get_scope());
  return symbols;
}

// Collect mapping variables information in from/to clauses.
MapArguments
collectOmpTargetUpdateInfo(SgStatement *target,
                           MapperExpressionStorage &mapper_expressions) {
  ROSE_ASSERT(target != NULL);
  Rose_STL_Container<SgOmpClause *> from_clauses =
      getClause(target, V_SgOmpFromClause);
  Rose_STL_Container<SgOmpClause *> to_clauses =
      getClause(target, V_SgOmpToClause);

  std::vector<ExpandedMapEntry> expanded_entries;
  for (SgOmpClause *clause : from_clauses) {
    std::vector<ExpandedMapEntry> clause_items =
        collectExpandedMotionItemsForClause(target, clause, mapper_expressions);
    expanded_entries.insert(expanded_entries.end(), clause_items.begin(),
                            clause_items.end());
  }
  for (SgOmpClause *clause : to_clauses) {
    std::vector<ExpandedMapEntry> clause_items =
        collectExpandedMotionItemsForClause(target, clause, mapper_expressions);
    expanded_entries.insert(expanded_entries.end(), clause_items.begin(),
                            clause_items.end());
  }

  return buildMapArguments(expanded_entries, target->get_scope());
} // collectOmpTargetUpdateInfo()

// The arrays with the arguments of an offloading runtime call
struct MapArgumentArrays {
  SgVariableDeclaration *count = nullptr;
  SgVariableDeclaration *bases = nullptr;
  SgVariableDeclaration *pointers = nullptr;
  SgVariableDeclaration *sizes = nullptr;
  SgVariableDeclaration *types = nullptr;
  // The next free element of arrays that are filled at run time. They are
  // allocated.
  SgVariableDeclaration *index = nullptr;
};

SgExpression *
buildArraySectionElementIndexExpression(SgExpression *lower_bound,
                                        SgVariableSymbol *index_symbol,
                                        SgScopeStatement *scope) {
  ROSE_ASSERT(index_symbol != nullptr);

  SgExpression *index_expr = buildVarRefExp(index_symbol);
  if (lower_bound == nullptr || isSgNullExpression(lower_bound) != nullptr) {
    return index_expr;
  }

  SgType *lower_type = stripTypeAliasesAndReferences(lower_bound->get_type());
  if (lower_type != nullptr) {
    index_expr = buildCastExp(index_expr, buildLongLongType());
  }
  SgType *result_type = index_expr->get_type();
  ROSE_ASSERT(result_type != nullptr);
  return buildAddOp(copyExpression(lower_bound), index_expr, result_type);
}

SgExpression *buildArraySectionElementExpression(
    SgExpression *base_expression,
    const std::vector<ResolvedOmpArraySectionDimension> &dimensions,
    const std::vector<SgVariableSymbol *> &index_symbols,
    SgScopeStatement *scope) {
  ROSE_ASSERT(base_expression != nullptr);
  ROSE_ASSERT(dimensions.size() == index_symbols.size());

  SgExpression *result = copyExpression(base_expression);
  for (size_t i = 0; i < dimensions.size(); ++i) {
    SgType *indexed_type = stripTypeAliasesAndReferences(result->get_type());
    if (SgArrayType *array_type = isSgArrayType(indexed_type)) {
      indexed_type = array_type->get_base_type();
    } else if (SgPointerType *pointer_type = isSgPointerType(indexed_type)) {
      indexed_type = pointer_type->get_base_type();
    } else {
      MLOG_ERROR_CXX("ompLowering")
          << "array-section element base has no exact indexed type";
      ROSE_ABORT();
    }
    result = buildPntrArrRefExp(
        result,
        buildArraySectionElementIndexExpression(
            dimensions[i].lower_omitted ? nullptr : dimensions[i].lower,
            index_symbols[i], scope),
        indexed_type);
  }
  return result;
}

SgExpression *buildMallocArrayInitializer(SgType *element_type,
                                          SgExpression *element_count,
                                          SgScopeStatement *scope) {
  ROSE_ASSERT(element_type != nullptr);
  ROSE_ASSERT(element_count != nullptr);
  ROSE_ASSERT(element_count->get_parent() == nullptr);
  ROSE_ASSERT(scope != nullptr);

  SgType *size_type = SageInterface::requireTargetSizeType(scope);
  SgExpression *allocation_size = buildMultiplyOp(
      buildSizeOfOp(element_type, size_type), element_count, size_type);
  return buildCastExp(
      buildFunctionCallExp(SgName("malloc"), buildPointerType(buildVoidType()),
                           buildExprListExp(allocation_size), scope),
      buildPointerType(element_type));
}

void appendMapArgumentArrayAssignment(SgBasicBlock *block,
                                      const MapArgumentArrays &arrays,
                                      SgVariableDeclaration *array,
                                      SgExpression *value, SgType *type) {
  appendStatement(buildAssignStatement(
                      buildPntrArrRefExp(buildVarRefExp(array),
                                         buildVarRefExp(arrays.index), type),
                      buildCastExp(value, type)),
                  block);
}

// The runtime takes a literal as a pointer, whose variable is both the argument
// and its base.
void declareLiteralMapArgument(MapArgumentExpressions &argument, size_t &number,
                               SgBasicBlock *block) {
  ROSE_ASSERT(argument.is_literal);
  SgType *type = buildPointerType(buildVoidType());
  SgVariableDeclaration *declaration = buildVariableDeclaration(
      "__rex_packed_literal_arg_" + std::to_string(number++), type,
      buildAssignInitializer(argument.mapping_expression, type), block);
  appendStatement(declaration, block);
  ROSE_ASSERT(argument.mapping_base_expression->get_parent() == nullptr);
  SageInterface::discardAST(argument.mapping_base_expression);
  argument.mapping_expression = buildVarRefExp(declaration);
  argument.mapping_base_expression = buildVarRefExp(declaration);
}

void storeMapArgument(const MapArgumentExpressions &argument,
                      const MapArgumentArrays &arrays, SgBasicBlock *block) {
  SgType *pointer_type = buildPointerType(buildVoidType());
  SgType *size_type = getRuntimeInt64Type(block);
  appendMapArgumentArrayAssignment(block, arrays, arrays.bases,
                                   argument.mapping_base_expression,
                                   pointer_type);
  appendMapArgumentArrayAssignment(block, arrays, arrays.pointers,
                                   argument.mapping_expression, pointer_type);
  appendMapArgumentArrayAssignment(block, arrays, arrays.sizes,
                                   argument.mapping_size_expression, size_type);
  appendMapArgumentArrayAssignment(block, arrays, arrays.types,
                                   argument.mapping_type_expression, size_type);
  appendStatement(
      buildExprStatement(buildPlusPlusOp(
          buildVarRefExp(arrays.index),
          getFirstVariable(*arrays.index).get_type(), SgUnaryOp::postfix)),
      block);
}

enum class DynamicMapExpansionPass { count_only, populate };

void appendExpandedMapEntriesDynamicPass(
    const std::vector<ExpandedMapEntry> &entries, DynamicMapExpansionPass pass,
    SgBasicBlock *block, SgScopeStatement *scope,
    const MapArgumentArrays &arrays, size_t &loop_counter,
    size_t &literal_counter);

void appendExpandedMapEntryDynamicPass(const ExpandedMapEntry &entry,
                                       DynamicMapExpansionPass pass,
                                       SgBasicBlock *block,
                                       SgScopeStatement *scope,
                                       const MapArgumentArrays &arrays,
                                       size_t &loop_counter,
                                       size_t &literal_counter) {
  ROSE_ASSERT(block != nullptr);
  ROSE_ASSERT(scope != nullptr);
  ROSE_ASSERT(arrays.count != nullptr);

  if (entry.kind == ExpandedMapEntryKind::direct_item) {
    if (pass == DynamicMapExpansionPass::count_only) {
      appendStatement(buildExprStatement(buildPlusAssignOp(
                          buildVarRefExp(arrays.count), buildIntVal(1),
                          getFirstVariable(*arrays.count).get_type())),
                      block);
      return;
    }

    MapArgumentExpressions argument =
        buildResolvedMapItemArgumentExpressions(entry.direct_item, scope);
    if (argument.is_literal)
      declareLiteralMapArgument(argument, literal_counter, block);
    const ResolvedMapItem &item = entry.direct_item;
    if (item.object_distance != 0 || item.object_number != nullptr) {
      SgType *type = buildLongLongType();
      SgExpression *object = buildCastExp(
          buildVarRefExp(item.object_number != nullptr ? item.object_number
                                                       : arrays.index),
          type);
      if (item.object_number == nullptr)
        object = buildSubtractOp(
            object, buildIntVal(static_cast<int>(item.object_distance) - 1),
            type);
      argument.mapping_type_expression =
          buildBitOrOp(argument.mapping_type_expression,
                       buildLshiftOp(object, buildIntVal(48), type), type);
    }
    storeMapArgument(argument, arrays, block);
    return;
  }

  ROSE_ASSERT(entry.kind == ExpandedMapEntryKind::dynamic_mapper_section);
  ROSE_ASSERT(entry.section_base_expression != nullptr);
  ROSE_ASSERT(!entry.section_dimensions.empty());
  ROSE_ASSERT(entry.resolved_mapper.declaration != nullptr);
  const std::vector<ResolvedOmpArraySectionDimension> section_dimensions =
      resolveOmpArraySectionDimensions(entry.section_dimensions,
                                       entry.section_base_expression,
                                       "dynamic-mapper-section");
  if (section_dimensions.empty()) {
    failMapperLoweringIdentity(
        "dynamic mapper section has no resolved dimensions");
  }

  // The elements are in one piece of memory on the device.
  SgVariableDeclaration *object_number = entry.direct_item.object_number;
  if (object_number == nullptr) {
    MapperExpressionStorage object_expressions;
    ExpandedMapEntry object;
    object.direct_item = entry.direct_item;
    SgExpression *section = entry.section_base_expression;
    object.direct_item.expression = section;
    SgExpression *first = copyExpression(section);
    for (size_t i = 0; i < section_dimensions.size(); ++i)
      first = buildPntrArrRefExp(
          first, buildOmpArraySectionLowerExpression(section_dimensions[i]),
          getOmpArraySectionElementType(section->get_type(), i + 1,
                                        "mapper-section"));
    SgType *size_type = SageInterface::requireTargetSizeType(scope);
    if (object.direct_item.base == nullptr)
      object_expressions.retain(object.direct_item.base =
                                    copyExpression(section));
    object_expressions.retain(object.direct_item.address =
                                  buildExactAddressOfOp(first));
    object_expressions.retain(
        object.direct_item.size = buildMultiplyOp(
            buildSizeOfOp(copyExpression(first), size_type),
            buildOmpArraySectionExtentExpression(section_dimensions),
            size_type));
    appendExpandedMapEntryDynamicPass(object, pass, block, scope, arrays,
                                      loop_counter, literal_counter);
    if (pass == DynamicMapExpansionPass::populate) {
      object_number = buildVariableDeclaration(
          "__rex_mapper_object_" + std::to_string(loop_counter), buildIntType(),
          buildAssignInitializer(buildVarRefExp(arrays.index), buildIntType()),
          block);
      appendStatement(object_number, block);
    }
  }

  std::function<void(size_t, SgBasicBlock *, std::vector<SgVariableSymbol *> &)>
      build_loop_nest;
  build_loop_nest = [&](size_t dim_index, SgBasicBlock *current_block,
                        std::vector<SgVariableSymbol *> &index_symbols) {
    if (dim_index == section_dimensions.size()) {
      SgExpression *element_expr = buildArraySectionElementExpression(
          entry.section_base_expression, section_dimensions, index_symbols,
          scope);
      MapperExpressionStorage mapper_expressions;
      mapper_expressions.retain(element_expr);
      std::vector<ExpandedMapEntry> nested_entries;
      std::vector<const SgOmpDeclareMapperStatement *> active_mappers;
      collectExpandedMapEntriesUsingResolvedMapper(
          element_expr, entry.resolved_mapper, entry.use_kind, entry.use_map_op,
          entry.runtime_flag_bits, entry.anchor_stmt, nested_entries,
          active_mappers, mapper_expressions);
      const size_t depth =
          findMapItemPath(entry.section_base_expression).pointers.size();
      std::vector<ExpandedMapEntry> element_entries;
      for (ExpandedMapEntry &nested : nested_entries) {
        if (findMapItemPath(mappedExpression(nested)).pointers.size() == depth)
          nested.direct_item.object_number = object_number;
        element_entries.push_back(nested);
        appendAttachments(nested, depth, entry.anchor_stmt, element_entries,
                          mapper_expressions);
      }
      appendExpandedMapEntriesDynamicPass(element_entries, pass, current_block,
                                          scope, arrays, loop_counter,
                                          literal_counter);
      return;
    }

    const ResolvedOmpArraySectionDimension &dimension =
        section_dimensions[dim_index];
    SgExpression *length_expr = buildOmpArraySectionLengthExpression(dimension);

    const std::string index_name =
        "__rex_mapper_section_index_" + std::to_string(loop_counter++);
    SgType *index_type = buildLongLongType();
    SgType *index_cast_type = getRuntimeInt64Type(scope);
    SgForStatement *for_loop =
        new SgForStatement(static_cast<Sg_File_Info *>(nullptr));
    ROSE_ASSERT(for_loop != nullptr);
    SageInterface::beginDetachedForStatementConstruction(for_loop, scope);
    SgVariableDeclaration *index_decl = buildVariableDeclaration(
        index_name, index_type,
        buildAssignInitializer(buildLongLongIntVal(0), index_type), for_loop);
    SgVariableSymbol *index_symbol = getFirstVarSym(index_decl);
    ROSE_ASSERT(index_symbol != nullptr);
    index_symbols.push_back(index_symbol);

    SgBasicBlock *loop_body = buildBasicBlock();
    SgForInitStatement *for_init = for_loop->get_for_init_stmt();
    ROSE_ASSERT(for_init != nullptr && for_init->get_init_stmt().empty());
    for_init->append_init_stmt(index_decl);
    buildForStatement_nfi(for_loop, for_init,
                          buildExprStatement(buildLessThanOp(
                              buildVarRefExp(index_symbol),
                              buildCastExp(length_expr, index_cast_type),
                              exactLogicalResultType())),
                          buildPlusPlusOp(buildVarRefExp(index_symbol),
                                          index_type, SgUnaryOp::postfix),
                          loop_body);
    SageInterface::completeDetachedForStatementConstruction(for_loop);
    appendStatement(for_loop, current_block);
    build_loop_nest(dim_index + 1, loop_body, index_symbols);
    index_symbols.pop_back();
  };

  std::vector<SgVariableSymbol *> index_symbols;
  build_loop_nest(0, block, index_symbols);
}

void appendExpandedMapEntriesDynamicPass(
    const std::vector<ExpandedMapEntry> &entries, DynamicMapExpansionPass pass,
    SgBasicBlock *block, SgScopeStatement *scope,
    const MapArgumentArrays &arrays, size_t &loop_counter,
    size_t &literal_counter) {
  for (const ExpandedMapEntry &entry : entries) {
    appendExpandedMapEntryDynamicPass(entry, pass, block, scope, arrays,
                                      loop_counter, literal_counter);
  }
}

// Declare the argument arrays of an offloading call at the end of a block.
MapArgumentArrays buildMapArgumentArrays(MapArguments &arguments,
                                         SgBasicBlock *block) {
  MapArgumentArrays arrays;
  const bool is_dynamic = !arguments.dynamic_entries.empty();
  SgType *pointer_type = buildPointerType(buildVoidType());
  SgType *size_type = getRuntimeInt64Type(block);
  auto declare = [&](const char *name, SgType *type, SgExpression *value) {
    SgVariableDeclaration *declaration = buildVariableDeclaration(
        name, type, buildAssignInitializer(value, type), block);
    appendStatement(declaration, block);
    return declaration;
  };
  auto declare_count = [&] {
    return declare("__arg_num", buildIntType(),
                   buildIntVal(static_cast<int>(arguments.single.size())));
  };
  auto declare_array = [&](const char *name, SgType *type,
                           SgExpression *MapArgumentExpressions::*value) {
    if (is_dynamic)
      return declare(name, buildPointerType(type),
                     buildMallocArrayInitializer(
                         type, buildVarRefExp(arrays.count), block));
    SgExprListExp *values = buildExprListExp();
    for (const MapArgumentExpressions &argument : arguments.single)
      values->append_expression(argument.*value);
    SgType *array_type = buildArrayType(type);
    return declare(name, array_type,
                   buildBracedInitializer(values, array_type));
  };

  size_t loops = 0, literals = 0;
  if (is_dynamic) {
    arrays.count = declare_count();
    appendExpandedMapEntriesDynamicPass(arguments.dynamic_entries,
                                        DynamicMapExpansionPass::count_only,
                                        block, block, arrays, loops, literals);
  } else {
    for (MapArgumentExpressions &argument : arguments.single)
      if (argument.is_literal)
        declareLiteralMapArgument(argument, literals, block);
  }
  arrays.bases =
      declare_array("__args_base", pointer_type,
                    &MapArgumentExpressions::mapping_base_expression);
  arrays.pointers = declare_array("__args", pointer_type,
                                  &MapArgumentExpressions::mapping_expression);
  arrays.sizes =
      declare_array("__arg_sizes", size_type,
                    &MapArgumentExpressions::mapping_size_expression);
  arrays.types =
      declare_array("__arg_types", size_type,
                    &MapArgumentExpressions::mapping_type_expression);
  if (!is_dynamic) {
    arrays.count = declare_count();
    return arrays;
  }

  arrays.index = declare("__arg_index", buildIntType(), buildIntVal(0));
  loops = literals = 0;
  appendExpandedMapEntriesDynamicPass(arguments.dynamic_entries,
                                      DynamicMapExpansionPass::populate, block,
                                      block, arrays, loops, literals);
  for (const MapArgumentExpressions &argument : arguments.single)
    storeMapArgument(argument, arrays, block);
  return arrays;
}

void appendMapArgumentArrayCleanup(const MapArgumentArrays &arrays,
                                   SgBasicBlock *block) {
  if (arrays.index == nullptr)
    return;
  for (SgVariableDeclaration *array :
       {arrays.types, arrays.sizes, arrays.pointers, arrays.bases}) {
    appendStatement(
        buildFunctionCallStmt(
            "free", buildVoidType(),
            buildExprListExp(buildCastExp(buildVarRefExp(array),
                                          buildPointerType(buildVoidType()))),
            block),
        block);
  }
}

// Call one of the runtime functions that move data
void appendTargetDataCall(const std::string &name,
                          SgVariableDeclaration *device_id,
                          const MapArgumentArrays &arrays,
                          SgBasicBlock *block) {
  SgExprListExp *parameters = buildExprListExp();
  for (SgVariableDeclaration *parameter :
       {device_id, arrays.count, arrays.bases, arrays.pointers, arrays.sizes,
        arrays.types})
    parameters->append_expression(buildVarRefExp(parameter));
  appendStatement(
      buildFunctionCallStmt(name, buildVoidType(), parameters, block), block);
}

static SgExpression *buildKernelArgNullPtrExpr() {
  return buildCastExp(buildIntVal(0),
                      buildPointerType(buildPointerType(buildVoidType())));
}

static SgExpression *buildKernelLaunchDimInitializer(SgExpression *x_dim_expr) {
  ROSE_ASSERT(x_dim_expr != nullptr && x_dim_expr->get_parent() == nullptr);
  SgType *dimension_type = buildArrayType(buildIntType(), buildIntVal(3));
  return buildAggregateInitializer(
      buildExprListExp(x_dim_expr, buildIntVal(1), buildIntVal(1)),
      dimension_type,
      SgAggregateInitializer::e_aggregate_initializer_source_braced);
}

static SgVariableDeclaration *buildTargetKernelArgsDeclaration(
    SgGlobal *global_scope, SgScopeStatement *scope,
    const MapArgumentArrays &arrays, SgVariableDeclaration *num_blocks_decl,
    SgVariableDeclaration *threads_per_block_decl, SgExpression *tripcount,
    SgExpression *shared_memory_size) {
  ROSE_ASSERT(global_scope != NULL);
  ROSE_ASSERT(scope != NULL);
  ROSE_ASSERT(num_blocks_decl != NULL);
  ROSE_ASSERT(threads_per_block_decl != NULL);

  SgClassDeclaration *kernel_args_decl = getOrBuildRuntimeStructDeclaration(
      global_scope, "__tgt_kernel_arguments");
  ROSE_ASSERT(kernel_args_decl != NULL);

  SgType *int64_type = getRuntimeInt64Type(scope);
  ROSE_ASSERT(tripcount == nullptr || tripcount->get_parent() == nullptr);
  SgExpression *tripcount_expr =
      tripcount != NULL ? buildCastExp(tripcount, int64_type)
                        : buildCastExp(buildLongLongIntVal(0), int64_type);

  std::vector<SgExpression *> kernel_args_exprs;
  kernel_args_exprs.push_back(buildIntVal(3));
  for (SgVariableDeclaration *array :
       {arrays.count, arrays.bases, arrays.pointers, arrays.sizes,
        arrays.types})
    kernel_args_exprs.push_back(buildVarRefExp(array));
  kernel_args_exprs.push_back(buildKernelArgNullPtrExpr());
  kernel_args_exprs.push_back(buildKernelArgNullPtrExpr());
  kernel_args_exprs.push_back(tripcount_expr);
  kernel_args_exprs.push_back(buildLongLongIntVal(0));
  kernel_args_exprs.push_back(
      buildKernelLaunchDimInitializer(buildVarRefExp(num_blocks_decl)));
  kernel_args_exprs.push_back(
      buildKernelLaunchDimInitializer(buildVarRefExp(threads_per_block_decl)));
  kernel_args_exprs.push_back(shared_memory_size);

  SgType *kernel_args_type = kernel_args_decl->get_type();
  SgBracedInitializer *kernel_args_init = buildBracedInitializer(
      buildExprListExp(kernel_args_exprs), kernel_args_type);

  return buildVariableDeclaration(
      "__kernel_args", kernel_args_type,
      buildAssignInitializer(kernel_args_init, kernel_args_type), scope);
}

enum class CudaBuiltinDimensionVariable {
  block_dim,
  block_index,
  grid_dim,
  thread_index
};

static bool
hasExactCudaRuntimeDeclarationProvenance(const SgLocatedNode *node) {
  if (node == nullptr) {
    return false;
  }

  const Sg_File_Info *start = node->get_startOfConstruct();
  const Sg_File_Info *end = node->get_endOfConstruct();
  auto has_exact_runtime_position =
      [node](const Sg_File_Info *position) -> bool {
    return SageInterface::hasExactSemanticFrontendSourcePosition(node,
                                                                 position);
  };
  return node->get_file_info() == start && has_exact_runtime_position(start) &&
         has_exact_runtime_position(end);
}

static SgClassDeclaration *
requireExactCudaBuiltinDimensionType(SgGlobal *global_scope,
                                     SgClassSymbol *symbol) {
  static const SgName type_name("__rex_cuda_builtin_dimension_type");
  SgClassDeclaration *canonical =
      symbol != nullptr ? symbol->get_declaration() : nullptr;
  SgClassDeclaration *defining =
      canonical != nullptr
          ? isSgClassDeclaration(canonical->get_definingDeclaration())
          : nullptr;
  SgClassDefinition *definition =
      defining != nullptr ? defining->get_definition() : nullptr;
  SgAuxiliaryDeclarationList *owner =
      global_scope != nullptr ? global_scope->get_auxiliary_declarations()
                              : nullptr;
  const SgDeclarationStatementPtrList *auxiliary_declarations =
      owner != nullptr ? &owner->get_declarations() : nullptr;
  const size_t canonical_edges =
      auxiliary_declarations != nullptr
          ? static_cast<size_t>(std::count(auxiliary_declarations->begin(),
                                           auxiliary_declarations->end(),
                                           canonical))
          : 0;
  const size_t defining_edges =
      auxiliary_declarations != nullptr
          ? static_cast<size_t>(std::count(auxiliary_declarations->begin(),
                                           auxiliary_declarations->end(),
                                           defining))
          : 0;
  SgClassType *type = canonical != nullptr ? canonical->get_type() : nullptr;
  SgVariableSymbol *x_symbol =
      definition != nullptr ? definition->lookup_variable_symbol("x") : nullptr;
  SgInitializedName *x_name =
      x_symbol != nullptr ? x_symbol->get_declaration() : nullptr;
  SgVariableDeclaration *x_declaration =
      x_name != nullptr ? isSgVariableDeclaration(x_name->get_declaration())
                        : nullptr;
  const SgDeclarationStatementPtrList *members =
      definition != nullptr ? &definition->get_members() : nullptr;
  const size_t x_edges =
      members != nullptr ? static_cast<size_t>(std::count(
                               members->begin(), members->end(), x_declaration))
                         : 0;
  const SgAccessModifier *x_access =
      x_declaration != nullptr
          ? &x_declaration->get_declarationModifier().get_accessModifier()
          : nullptr;

  if (global_scope == nullptr || symbol == nullptr || canonical == nullptr ||
      defining == nullptr || definition == nullptr || owner == nullptr ||
      owner->get_parent() != global_scope ||
      global_scope->get_auxiliary_declarations() != owner ||
      global_scope->get_symbol_table()->find_class(type_name) != symbol ||
      global_scope->find_symbol_from_declaration(canonical) != symbol ||
      symbol->get_declaration() != canonical ||
      symbol->get_parent() != global_scope->get_symbol_table() ||
      !global_scope->get_symbol_table()->exists(symbol) ||
      canonical->get_name() != type_name || defining->get_name() != type_name ||
      !canonical->get_isUnNamed() || !defining->get_isUnNamed() ||
      canonical->get_class_type() != SgClassDeclaration::e_struct ||
      defining->get_class_type() != SgClassDeclaration::e_struct ||
      canonical->get_scope() != global_scope ||
      defining->get_scope() != global_scope ||
      canonical->get_parent() != owner || defining->get_parent() != owner ||
      canonical_edges != 1 || defining_edges != 1 ||
      global_scope->statementExistsInScope(canonical) ||
      global_scope->statementExistsInScope(defining) ||
      canonical->get_firstNondefiningDeclaration() != canonical ||
      canonical->get_definingDeclaration() != defining ||
      canonical->get_definition() != nullptr ||
      defining->get_firstNondefiningDeclaration() != canonical ||
      defining->get_definingDeclaration() != defining ||
      definition->get_declaration() != defining ||
      definition->get_parent() != defining || type == nullptr ||
      defining->get_type() != type || type->get_declaration() != canonical ||
      !hasExactCudaRuntimeDeclarationProvenance(canonical) ||
      !hasExactCudaRuntimeDeclarationProvenance(defining) ||
      !hasExactCudaRuntimeDeclarationProvenance(definition) ||
      members == nullptr || members->size() != 1 || x_edges != 1 ||
      x_symbol == nullptr || x_name == nullptr || x_declaration == nullptr ||
      x_symbol->get_declaration() != x_name ||
      x_symbol->get_parent() != definition->get_symbol_table() ||
      !definition->get_symbol_table()->exists(x_symbol) ||
      definition->find_symbol_from_declaration(x_name) != x_symbol ||
      x_name->get_name() != "x" || x_name->get_scope() != definition ||
      x_name->get_parent() != x_declaration ||
      x_name->get_declptr() != x_declaration ||
      x_declaration->get_parent() != definition ||
      x_declaration->get_variables().size() != 1 ||
      x_declaration->get_variables().front() != x_name ||
      x_name->get_type() != buildUnsignedIntType() || x_access == nullptr ||
      !x_access->isPublic() || x_access->get_is_explicit() ||
      !hasExactCudaRuntimeDeclarationProvenance(x_declaration) ||
      !hasExactCudaRuntimeDeclarationProvenance(x_name)) {
    fprintf(
        stderr,
        "REX_OMP_LOWERING_INVARIANT[cuda-builtin-dimension-type]: "
        "scope=%p symbol=%p canonical=%p defining=%p definition=%p owner=%p "
        "type=%p edges=%zu/%zu members=%zu x-symbol=%p x-name=%p "
        "x-declaration=%p x-edges=%zu does not identify one exact "
        "AST-owned CUDA runtime dimension type\n",
        static_cast<void *>(global_scope), static_cast<void *>(symbol),
        static_cast<void *>(canonical), static_cast<void *>(defining),
        static_cast<void *>(definition), static_cast<void *>(owner),
        static_cast<void *>(type), canonical_edges, defining_edges,
        members != nullptr ? members->size() : 0, static_cast<void *>(x_symbol),
        static_cast<void *>(x_name), static_cast<void *>(x_declaration),
        x_edges);
    ROSE_ABORT();
  }
  return defining;
}

static SgClassDefinition *getCudaBuiltinDimensionType(SgGlobal *global_scope) {
  ROSE_ASSERT(global_scope != nullptr);
  static const SgName type_name("__rex_cuda_builtin_dimension_type");

  SgClassSymbol *symbol =
      global_scope->get_symbol_table()->find_class(type_name);
  if (symbol != nullptr) {
    SgClassDeclaration *canonical = symbol->get_declaration();
    SgClassDeclaration *defining =
        canonical != nullptr
            ? isSgClassDeclaration(canonical->get_definingDeclaration())
            : nullptr;
    if (!hasExactCudaRuntimeDeclarationProvenance(canonical) ||
        !hasExactCudaRuntimeDeclarationProvenance(defining)) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT"
              "[cuda-builtin-dimension-type-collision]: scope=%p reserved "
              "type='%s' symbol=%p canonical=%p defining=%p is not a "
              "compiler-generated CUDA runtime declaration\n",
              static_cast<void *>(global_scope), type_name.str(),
              static_cast<void *>(symbol), static_cast<void *>(canonical),
              static_cast<void *>(defining));
      ROSE_ABORT();
    }
  } else {
    SgClassDeclaration *defining = buildAnonymousStructDeclaration(
        declaration_ownership::semanticAuxiliary(), type_name, global_scope);
    ROSE_ASSERT(defining != nullptr);

    SgClassDefinition *definition = defining->get_definition();
    ROSE_ASSERT(definition != nullptr);
    SgVariableDeclaration *x_declaration = buildVariableDeclaration_nfi(
        "x", buildUnsignedIntType(), nullptr, definition);
    ROSE_ASSERT(x_declaration != nullptr);
    initializeSemanticVariableDeclarationSourceProvenance(x_declaration);
    SgAccessModifier &x_access =
        x_declaration->get_declarationModifier().get_accessModifier();
    x_access.setPublic();
    x_access.set_is_explicit(false);
    definition->append_member(x_declaration);
    symbol = global_scope->get_symbol_table()->find_class(type_name);
  }

  return requireExactCudaBuiltinDimensionType(global_scope, symbol)
      ->get_definition();
}

static const char *
getCudaBuiltinDimensionVariableName(CudaBuiltinDimensionVariable variable) {
  switch (variable) {
  case CudaBuiltinDimensionVariable::block_dim:
    return "blockDim";
  case CudaBuiltinDimensionVariable::block_index:
    return "blockIdx";
  case CudaBuiltinDimensionVariable::grid_dim:
    return "gridDim";
  case CudaBuiltinDimensionVariable::thread_index:
    return "threadIdx";
  }
  MLOG_ERROR_CXX("ompLowering") << "Unknown CUDA builtin dimension variable";
  ROSE_ABORT();
}

static SgVariableSymbol *
getCudaBuiltinDimensionVariableSymbol(CudaBuiltinDimensionVariable variable,
                                      SgGlobal *global_scope) {
  ROSE_ASSERT(global_scope != nullptr);
  SgClassDefinition *dimension_definition =
      getCudaBuiltinDimensionType(global_scope);
  SgClassDeclaration *dimension_declaration =
      dimension_definition->get_declaration();
  ROSE_ASSERT(dimension_declaration != nullptr);
  SgClassDeclaration *dimension_canonical = isSgClassDeclaration(
      dimension_declaration->get_firstNondefiningDeclaration());
  SgClassSymbol *dimension_symbol =
      dimension_canonical != nullptr
          ? isSgClassSymbol(
                global_scope->find_symbol_from_declaration(dimension_canonical))
          : nullptr;
  if (dimension_symbol == nullptr || dimension_canonical == nullptr ||
      dimension_symbol->get_declaration() != dimension_canonical ||
      dimension_symbol->get_type() == nullptr ||
      dimension_canonical->get_definingDeclaration() != dimension_declaration) {
    MLOG_ERROR_CXX("ompLowering")
        << "CUDA builtin dimension type has no exact canonical symbol";
    ROSE_ABORT();
  }

  const SgName variable_name(getCudaBuiltinDimensionVariableName(variable));
  SgVariableSymbol *variable_symbol =
      global_scope->get_symbol_table()->find_variable(variable_name);
  if (variable_symbol == nullptr) {
    SgVariableDeclaration *variable_declaration =
        buildSemanticAuxiliaryVariableDeclaration(
            variable_name, buildConstType(dimension_symbol->get_type()),
            nullptr, global_scope);
    ROSE_ASSERT(variable_declaration != nullptr);
    variable_symbol = getFirstVarSym(variable_declaration);
  }

  if (variable_symbol == nullptr ||
      variable_symbol->get_declaration() == nullptr) {
    MLOG_ERROR_CXX("ompLowering")
        << "CUDA builtin '" << variable_name.getString()
        << "' has no variable declaration";
    ROSE_ABORT();
  }

  SgInitializedName *variable_name_declaration =
      variable_symbol->get_declaration();
  SgVariableDeclaration *variable_declaration =
      isSgVariableDeclaration(variable_name_declaration->get_declaration());
  SgAuxiliaryDeclarationList *variable_owner =
      variable_declaration != nullptr
          ? isSgAuxiliaryDeclarationList(variable_declaration->get_parent())
          : nullptr;
  SgModifierType *const_type =
      isSgModifierType(variable_name_declaration->get_type());
  SgClassType *class_type = const_type != nullptr
                                ? isSgClassType(const_type->get_base_type())
                                : nullptr;
  const SgTypeModifier *type_modifier =
      const_type != nullptr ? &const_type->get_typeModifier() : nullptr;
  if (variable_declaration == nullptr || variable_owner == nullptr ||
      variable_owner->get_parent() != global_scope ||
      global_scope->get_auxiliary_declarations() != variable_owner ||
      std::count(variable_owner->get_declarations().begin(),
                 variable_owner->get_declarations().end(),
                 variable_declaration) != 1 ||
      global_scope->statementExistsInScope(variable_declaration) ||
      variable_declaration->get_variables().size() != 1 ||
      variable_declaration->get_variables().front() !=
          variable_name_declaration ||
      variable_name_declaration->get_parent() != variable_declaration ||
      variable_name_declaration->get_declptr() != variable_declaration ||
      variable_name_declaration->get_scope() != global_scope ||
      variable_symbol->get_symbol_basis() != variable_name_declaration ||
      variable_symbol->get_parent() != global_scope->get_symbol_table() ||
      !global_scope->get_symbol_table()->exists(variable_symbol) ||
      global_scope->find_symbol_from_declaration(variable_name_declaration) !=
          variable_symbol ||
      global_scope->get_symbol_table()->find_variable(variable_name) !=
          variable_symbol ||
      !hasExactCudaRuntimeDeclarationProvenance(variable_declaration) ||
      !hasExactCudaRuntimeDeclarationProvenance(variable_name_declaration) ||
      const_type == nullptr || type_modifier == nullptr ||
      !type_modifier->get_constVolatileModifier().isConst() ||
      type_modifier->get_constVolatileModifier().isVolatile() ||
      type_modifier->isRestrict() || class_type == nullptr ||
      class_type != dimension_symbol->get_type() ||
      class_type->get_declaration() == nullptr ||
      class_type->get_declaration()->get_definingDeclaration() !=
          dimension_declaration) {
    fprintf(
        stderr,
        "REX_OMP_LOWERING_INVARIANT[cuda-builtin-dimension-variable]: "
        "name=%s symbol=%p name-declaration=%p declaration=%p owner=%p "
        "raw-type=%p const-type=%p class-type=%p class-declaration=%p "
        "class-defining=%p expected-type=%p expected-defining=%p does not "
        "identify one exact AST-owned CUDA runtime variable\n",
        variable_name.getString().c_str(), static_cast<void *>(variable_symbol),
        static_cast<void *>(variable_name_declaration),
        static_cast<void *>(variable_declaration),
        static_cast<void *>(variable_owner),
        static_cast<void *>(variable_name_declaration->get_type()),
        static_cast<void *>(const_type), static_cast<void *>(class_type),
        static_cast<void *>(
            class_type != nullptr ? class_type->get_declaration() : nullptr),
        static_cast<void *>(
            class_type != nullptr && class_type->get_declaration() != nullptr
                ? class_type->get_declaration()->get_definingDeclaration()
                : nullptr),
        static_cast<void *>(dimension_symbol->get_type()),
        static_cast<void *>(dimension_declaration));
    ROSE_ABORT();
  }
  return variable_symbol;
}

static SgExpression *buildCudaDimXRef(CudaBuiltinDimensionVariable variable,
                                      SgScopeStatement *scope) {
  ROSE_ASSERT(scope != nullptr);
  SgGlobal *global_scope = getGlobalScope(scope);
  ROSE_ASSERT(global_scope != nullptr);
  SgVariableSymbol *variable_symbol =
      getCudaBuiltinDimensionVariableSymbol(variable, global_scope);
  SgClassDefinition *dimension_definition =
      getCudaBuiltinDimensionType(global_scope);

  SgVariableSymbol *x_symbol =
      dimension_definition->lookup_variable_symbol("x");
  ROSE_ASSERT(x_symbol != nullptr);
  ROSE_ASSERT(x_symbol->get_type() != nullptr);
  return buildDotExp(buildVarRefExp(variable_symbol), buildVarRefExp(x_symbol),
                     x_symbol->get_type());
}

static SgExpression *buildCudaGlobalThreadIdXExpr(SgScopeStatement *scope) {
  SgExpression *block_dimension =
      buildCudaDimXRef(CudaBuiltinDimensionVariable::block_dim, scope);
  SgType *result_type = block_dimension->get_type();
  ROSE_ASSERT(result_type != nullptr);
  return buildAddOp(
      buildMultiplyOp(
          block_dimension,
          buildCudaDimXRef(CudaBuiltinDimensionVariable::block_index, scope),
          result_type),
      buildCudaDimXRef(CudaBuiltinDimensionVariable::thread_index, scope),
      result_type);
}

static SgExpression *buildCudaGlobalThreadCountXExpr(SgScopeStatement *scope) {
  SgExpression *grid_dimension =
      buildCudaDimXRef(CudaBuiltinDimensionVariable::grid_dim, scope);
  SgType *result_type = grid_dimension->get_type();
  ROSE_ASSERT(result_type != nullptr);
  return buildMultiplyOp(
      grid_dimension,
      buildCudaDimXRef(CudaBuiltinDimensionVariable::block_dim, scope),
      result_type);
}

static SageInterface::CanonicalLoopHeader
normalizeTargetLoopForGpu(SgForStatement *for_loop) {
  // In target-offloading outlined kernels, loop indices can appear as pointer
  // dereferences (e.g., *ip__). Rewrite them to local scalar indices first so
  // canonical-loop analysis and normalization can proceed.
  rewritePointerBasedForIndices(for_loop);

  // For the init statement: for (int i=0;... ) becomes int i; for (i=0;..)
  // For test expression: i<x is normalized to i<= (x-1) and i>x is normalized
  // to i>= (x+1). For increment expression: i++ is normalized to i+=1 and
  // i-- is normalized to i+=-1.
  SageInterface::forLoopNormalization(for_loop);

  SageInterface::CanonicalLoopHeader header;
  const bool is_canonical = SageInterface::isCanonicalForLoop(for_loop, header);
  ROSE_ASSERT(is_canonical);
  // GPU lowering permanently consumes this normalization. Retire its saved
  // source declaration before moving the normalized index to another scope.
  SageInterface::retireForLoopInitNormalization(for_loop);
  return header;
}

static bool expressionDependsOnVarsDeclaredInside(SgExpression *expr,
                                                  SgNode *region_root) {
  ROSE_ASSERT(expr != nullptr && region_root != nullptr);

  Rose_STL_Container<SgNode *> refs =
      NodeQuery::querySubTree(expr, V_SgVarRefExp);
  for (Rose_STL_Container<SgNode *>::const_iterator it = refs.begin();
       it != refs.end(); ++it) {
    SgVarRefExp *ref = isSgVarRefExp(*it);
    ROSE_ASSERT(ref != nullptr && ref->get_symbol() != nullptr);
    SgInitializedName *decl = ref->get_symbol()->get_declaration();
    ROSE_ASSERT(decl != nullptr);
    if (isAncestor(region_root, decl)) {
      return true;
    }
  }
  return false;
}

static SgVariableDeclaration *
findHoistedTargetLoopIndexDeclaration(SgForStatement *for_loop,
                                      SgInitializedName *index) {
  SgVariableDeclaration *index_decl =
      isSgVariableDeclaration(index->get_declaration());
  if (index_decl == nullptr) {
    return nullptr;
  }

  // forLoopNormalization() and rewritePointerBasedForIndices() both hoist
  // the loop index declaration to the statement immediately preceding the
  // transformed loop. Only move that tightly-coupled declaration.
  if (SageInterface::getPreviousStatement(for_loop, false) != index_decl) {
    return nullptr;
  }

  const SgInitializedNamePtrList &decl_vars = index_decl->get_variables();
  if (decl_vars.size() != 1 || decl_vars.front() != index) {
    return nullptr;
  }

  return index_decl;
}

// Let all threads take turns in running the iterations of a loop. They count
// the iterations, because the index can leave the range of its type when it
// skips the iterations of other threads.
static void lowerTargetLoopDirectGridStride(
    SgForStatement *for_loop, SgBasicBlock *bb1,
    const SageInterface::CanonicalLoopHeader &loop) {
  auto declare = [](const char *name, SgType *type, SgExpression *value,
                    SgScopeStatement *scope) {
    return buildVariableDeclaration(name, type,
                                    buildAssignInitializer(value, type), scope);
  };
  SgType *count_type = SageInterface::getCanonicalLoopCountType(loop);
  SgVariableDeclaration *thread_num =
      declare("_dev_thread_num", buildIntType(),
              buildCudaGlobalThreadCountXExpr(bb1), bb1);
  appendStatement(thread_num, bb1);
  SgVariableDeclaration *thread_id = declare(
      "_dev_thread_id", buildIntType(), buildCudaGlobalThreadIdXExpr(bb1), bb1);
  appendStatement(thread_id, bb1);
  SgVariableDeclaration *trip_count = declare(
      "_dev_trip_count", count_type,
      SageInterface::buildCanonicalLoopTripCount(loop, count_type), bb1);
  appendStatement(trip_count, bb1);
  appendStatement(for_loop, bb1);

  SgVariableDeclaration *iteration = declare(
      "_dev_iteration", count_type, buildVarRefExp(thread_id), for_loop);
  SgExprStatement *set_index =
      buildAssignStatement(buildVarRefExp(isSgVariableSymbol(
                               loop.index->get_symbol_from_symbol_table())),
                           SageInterface::buildCanonicalLoopIndexAfter(
                               loop, buildVarRefExp(iteration), count_type));
  auto replace = [](SgStatement *old_statement, SgStatement *new_statement) {
    replaceStatement(old_statement, new_statement);
    SageInterface::discardAST(old_statement);
  };
  replace(for_loop->get_init_stmt().front(), iteration);
  replace(for_loop->get_test(),
          buildExprStatement(buildLessThanOp(buildVarRefExp(iteration),
                                             buildVarRefExp(trip_count),
                                             exactLogicalResultType())));
  replaceExpression(for_loop->get_increment(),
                    buildPlusAssignOp(buildVarRefExp(iteration),
                                      buildVarRefExp(thread_num), count_type));
  prependStatement(set_index, ensureBasicBlockAsBodyOfFor(for_loop));
}

static void
moveExactTargetLoopIndexDeclaration(SgVariableDeclaration *declaration,
                                    SgBasicBlock *target_scope) {
  if (declaration == NULL || target_scope == NULL ||
      declaration->get_variables().size() != 1) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[target-loop-index-move]: "
            "declaration=%p target=%p is not one exact variable move\n",
            static_cast<void *>(declaration),
            static_cast<void *>(target_scope));
    ROSE_ABORT();
  }

  SgInitializedName *name = declaration->get_variables().front();
  SgScopeStatement *source_scope = name != NULL ? name->get_scope() : NULL;
  SgVariableSymbol *symbol =
      source_scope != NULL
          ? isSgVariableSymbol(source_scope->find_symbol_from_declaration(name))
          : NULL;
  if (name == NULL || source_scope == NULL || source_scope == target_scope ||
      declaration->get_parent() != source_scope ||
      !source_scope->statementExistsInScope(declaration) || symbol == NULL ||
      symbol->get_declaration() != name ||
      symbol->get_parent() != source_scope->get_symbol_table() ||
      !source_scope->get_symbol_table()->exists(symbol) ||
      target_scope->get_symbol_table()->exists(name->get_name())) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[target-loop-index-move]: "
            "declaration=%p source=%p target=%p symbol=%p has no isolated "
            "move identity\n",
            static_cast<void *>(declaration), static_cast<void *>(source_scope),
            static_cast<void *>(target_scope), static_cast<void *>(symbol));
    ROSE_ABORT();
  }

  SageInterface::removeStatement(declaration, false);
  if (declaration->get_parent() != NULL) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[target-loop-index-move]: "
            "declaration=%p remained structurally owned after detachment\n",
            static_cast<void *>(declaration));
    ROSE_ABORT();
  }
  source_scope->remove_symbol(symbol);
  if (source_scope->get_symbol_table()->exists(symbol)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[target-loop-index-move]: symbol=%p "
            "remained in source scope=%p\n",
            static_cast<void *>(symbol), static_cast<void *>(source_scope));
    ROSE_ABORT();
  }

  name->set_scope(target_scope);
  target_scope->insert_symbol(name->get_name(), symbol);
  appendStatement(declaration, target_scope);
  if (declaration->get_parent() != target_scope ||
      name->get_scope() != target_scope ||
      symbol->get_parent() != target_scope->get_symbol_table() ||
      !target_scope->get_symbol_table()->exists(symbol) ||
      target_scope->find_symbol_from_declaration(name) != symbol) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[target-loop-index-move]: "
            "declaration=%p symbol=%p was not published exactly in target=%p\n",
            static_cast<void *>(declaration), static_cast<void *>(symbol),
            static_cast<void *>(target_scope));
    ROSE_ABORT();
  }
}

// Distribute the iterations of a loop in a target region over the threads.
static void transOmpTargetLoopBlock(SgForStatement *for_loop) {
  const SageInterface::CanonicalLoopHeader header =
      normalizeTargetLoopForGpu(for_loop);

  // A block in the place of the loop holds the loop variables.
  SgVariableDeclaration *hoisted_index_decl =
      findHoistedTargetLoopIndexDeclaration(for_loop, header.index);
  SgBasicBlock *block = SageBuilder::buildBasicBlock();
  replaceStatement(for_loop, block, true);
  if (hoisted_index_decl != NULL) {
    moveExactTargetLoopIndexDeclaration(hoisted_index_decl, block);
  }
  lowerTargetLoopDirectGridStride(for_loop, block, header);
}

namespace {
size_t requireExactCollapseFactor(SgOmpClauseBodyStatement *target) {
  if (target == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-preflight]: target is null\n");
    ROSE_ABORT();
  }
  Rose_STL_Container<SgOmpClause *> clauses =
      getClause(target, V_SgOmpCollapseClause);
  if (clauses.size() != 1 || clauses.front() == nullptr ||
      clauses.front()->get_parent() != getOmpClauseList(target)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-preflight]: expected one "
            "exactly owned collapse clause, found %zu\n",
            clauses.size());
    ROSE_ABORT();
  }
  SgOmpCollapseClause *collapse = isSgOmpCollapseClause(clauses.front());
  SgExpression *expression =
      collapse != nullptr ? collapse->get_expression() : nullptr;
  if (expression == nullptr || expression->get_parent() != collapse) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-preflight]: clause has no "
            "exact expression edge\n");
    ROSE_ABORT();
  }
  const std::vector<SgNode *> expression_edges =
      collapse->get_traversalSuccessorContainer();
  if (std::count(expression_edges.begin(), expression_edges.end(),
                 expression) != 1) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-preflight]: expression is "
            "not published on one exact structural edge\n");
    ROSE_ABORT();
  }
  const size_t factor =
      static_cast<size_t>(requireExactPositiveIntegralConstant(
          expression, static_cast<unsigned long long>(INT_MAX),
          "collapse-factor"));
  return factor;
}

size_t requireExactCollapsePreflight(SgOmpClauseBodyStatement *target,
                                     SgForStatement *outer_loop) {
  if (outer_loop == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-preflight]: C/C++ loop is "
            "null\n");
    ROSE_ABORT();
  }
  const size_t factor = requireExactCollapseFactor(target);
  const size_t available_loops =
      SageInterface::querySubTree<SgForStatement>(outer_loop, V_SgForStatement)
          .size();
  if (factor > available_loops) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-preflight]: factor=%zu "
            "exceeds the %zu loops in the exact associated subtree\n",
            factor, available_loops);
    ROSE_ABORT();
  }
  std::vector<size_t> identity_tiles(factor, 1);
  (void)SageInterface::requireCheckedLoopTilingPlan(
      outer_loop, identity_tiles, "omp-collapse-preflight",
      SageInterface::LoopInvariance::guaranteed);
  return factor;
}
} // namespace

// transformation for combined directive
// omp target parallel for
// omp target teams distribute parallel for
// The iterations of the loop that a kernel runs, or null if they depend on
// variables of the kernel
static SgExpression *buildKernelTripCount(SgForStatement *loop,
                                          SgBasicBlock *kernel_body) {
  SageInterface::CanonicalLoopHeader header;
  if (!SageInterface::isCanonicalForLoop(loop, header)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[target-gpu-loop-analysis]: loop=%p "
            "is not one exact canonical C/C++ loop\n",
            static_cast<void *>(loop));
    ROSE_ABORT();
  }
  for (SgExpression *part : {header.lower, header.upper, header.stride})
    if (part != nullptr &&
        expressionDependsOnVarsDeclaredInside(part, kernel_body))
      return nullptr;
  return SageInterface::buildCanonicalLoopTripCount(header,
                                                    buildLongLongType());
}

// Declare a variable of a kernel that tells whether the thread runs the last
// iteration of a loop. The threads of all blocks take turns.
static SgVariableDeclaration *declareLastIterationTest(SgForStatement *loop,
                                                       SgBasicBlock *body) {
  ROSE_ASSERT(loop != nullptr);
  SgExpression *count = buildKernelTripCount(loop, body);
  ROSE_ASSERT(count != nullptr);
  SgType *count_type = buildLongLongType();
  SgVariableDeclaration *last = buildVariableDeclaration(
      "_dev_last_iteration", count_type,
      buildAssignInitializer(buildSubtractOp(count, buildIntVal(1), count_type),
                             count_type),
      body);
  SgType *logical_type = exactLogicalResultType();
  SgVariableDeclaration *test = buildVariableDeclaration(
      "_dev_is_last", buildIntType(),
      buildAssignInitializer(
          buildAndOp(
              buildGreaterOrEqualOp(buildVarRefExp(last), buildIntVal(0),
                                    logical_type),
              buildEqualityOp(buildModOp(buildVarRefExp(last),
                                         buildCudaGlobalThreadCountXExpr(body),
                                         count_type),
                              buildCudaGlobalThreadIdXExpr(body), logical_type),
              logical_type),
          buildIntType()),
      body);
  prependStatement(test, body);
  prependStatement(last, body);
  return test;
}

// Start no more threads per block than the loop of a kernel can use.
static void limitThreadsPerBlock(SgVariableDeclaration *threads_per_block,
                                 SgVariableDeclaration *tripcount,
                                 int nested_loop_depth, SgBasicBlock *block) {
  SgType *counter_type = buildLongLongType();
  auto threads = [&] {
    return buildCastExp(buildVarRefExp(threads_per_block), counter_type);
  };
  auto build_if = [](SgExpression *condition, SgBasicBlock *body) {
    return buildIfStmt(condition, body, NULL);
  };

  if (tripcount != nullptr) {
    // Round the number of iterations up to whole warps of 32 threads.
    SgBasicBlock *round_body = buildBasicBlock();
    SgVariableDeclaration *granularity = buildVariableDeclaration(
        "__rex_launch_granularity", counter_type,
        buildAssignInitializer(buildLongLongIntVal(32), counter_type),
        round_body);
    round_body->append_statement(granularity);
    round_body->append_statement(
        build_if(buildLessThanOp(threads(), buildLongLongIntVal(32),
                                 exactLogicalResultType()),
                 buildBasicBlock(buildAssignStatement(
                     buildVarRefExp(granularity), threads()))));

    SgExpression *warps = buildDivideOp(
        buildSubtractOp(buildAddOp(buildVarRefExp(tripcount),
                                   buildVarRefExp(granularity), counter_type),
                        buildLongLongIntVal(1), counter_type),
        buildVarRefExp(granularity), counter_type);
    SgVariableDeclaration *rounded = buildVariableDeclaration(
        "__rex_rounded_threads", counter_type,
        buildAssignInitializer(
            buildMultiplyOp(warps, buildVarRefExp(granularity), counter_type),
            counter_type),
        round_body);
    round_body->append_statement(rounded);
    round_body->append_statement(
        build_if(buildGreaterThanOp(buildVarRefExp(rounded), threads(),
                                    exactLogicalResultType()),
                 buildBasicBlock(buildAssignStatement(buildVarRefExp(rounded),
                                                      threads()))));
    round_body->append_statement(buildAssignStatement(
        buildVarRefExp(threads_per_block),
        buildCastExp(buildVarRefExp(rounded), buildIntType())));

    SgIfStmt *round =
        build_if(buildGreaterThanOp(threads(), buildVarRefExp(tripcount),
                                    exactLogicalResultType()),
                 round_body);
    appendStatement(build_if(buildGreaterThanOp(buildVarRefExp(tripcount),
                                                buildLongLongIntVal(0),
                                                exactLogicalResultType()),
                             buildBasicBlock(round)),
                    block);
  }

  if (nested_loop_depth > 0) {
    const int limit = nested_loop_depth >= 2 ? 128 : 256;
    appendStatement(
        build_if(buildGreaterThanOp(buildVarRefExp(threads_per_block),
                                    buildIntVal(limit),
                                    exactLogicalResultType()),
                 buildBasicBlock(buildAssignStatement(
                     buildVarRefExp(threads_per_block), buildIntVal(limit)))),
        block);
  }
}

// Lower a target region to a kernel function and a launch of the kernel. The
// iterations of a loop are distributed over all threads of all teams.
static void transOmpTargetSpmd(SgOmpClauseBodyStatement *target,
                               SgExpression *omp_num_teams,
                               SgExpression *omp_num_threads,
                               SgExpression *kernel_launch_bounds, bool is_loop,
                               bool has_explicit_num_threads) {
  GpuOffloadLoweringContext offload_ctx;

  // Validate the original source association and target-loop contract before
  // allocating a default clause expression, wrapping/collapsing the body, or
  // cutting preprocessing information.
  if (is_loop) {
    SgForStatement *source_loop = requireExactAssociatedForLoop(
        target, target->get_body(), AssociatedLoopPathContract::Target,
        "target-spmd-associated-loop-preflight");
    (void)SageInterface::requireCheckedCanonicalLoopPlan(
        source_loop, "target-spmd-canonical-loop-preflight",
        SageInterface::LoopInvariance::guaranteed);
    if (hasClause(target, V_SgOmpCollapseClause))
      (void)requireExactCollapsePreflight(target, source_loop);
  }

  // The declarations of the kernel need a block of their own.
  ensureBasicBlockAsBodyOfOmpBodyStmt(target);
  SgForStatement *loop = nullptr;
  if (is_loop) {
    if (hasClause(target, V_SgOmpCollapseClause))
      transOmpCollapse(target);
    loop = requireExactAssociatedForLoop(target, target->get_body(),
                                         AssociatedLoopPathContract::Target,
                                         "target-spmd-associated-loop");
  }

  // Save preprocessing info as early as possible, avoiding mess up from the
  // outliner.
  AttachedPreprocessingInfoType save_buf1, save_buf2, save_buf_inside;
  cutPreprocessingInfo(target, PreprocessingInfo::before, save_buf1);
  cutPreprocessingInfo(target, PreprocessingInfo::after, save_buf2);

  // 1/15/2009, Liao, also handle the last #endif, which is attached inside of
  // the target
  cutPreprocessingInfo(target, PreprocessingInfo::inside, save_buf_inside);

  // The host launch scope survives outlining. Publish it around the directive
  // before constructing host-only bindings; the outlined body owns neither.
  SgBasicBlock *outlined_driver_body = replaceByBlock(target);

  // step 1: generate an outlined function and make it a CUDA function
  Outliner::enable_classic = true;
  SgBasicBlock *body_block = Outliner::preprocess(target->get_body());

  SgType *launch_dimension_type = buildIntType();
  SgVariableDeclaration *num_blocks_decl = buildVariableDeclaration(
      "_num_blocks_", launch_dimension_type,
      buildAssignInitializer(omp_num_teams, launch_dimension_type),
      outlined_driver_body);
  appendStatement(num_blocks_decl, outlined_driver_body);
  offload_ctx.num_blocks = num_blocks_decl;

  // The combined directive only has one code block and should only process omp
  // variables once
  transOmpVariablesWithContext(target, body_block,
                               hasClause(target, V_SgOmpLastprivateClause)
                                   ? declareLastIterationTest(loop, body_block)
                                   : nullptr,
                               true, &offload_ctx);

  // The loop belongs to the kernel after outlining.
  SgExpression *tripcount =
      is_loop ? buildKernelTripCount(loop, body_block) : nullptr;
  const int nested_loop_depth =
      is_loop ? computeMaxNestedForDepth(loop->get_loop_body()) : 0;

  ASTtools::VarSymSet_t all_syms; // all generated or remaining variables to be
                                  // passed to the outliner
  // This addressOf_syms does not apply to CUDA kernel generation: since we
  // cannot use pass-by-reference for CUDA kernel. If we want to copy back
  // value, we have to use memory copy  since they are in two different memory
  // spaces.
  ASTtools::VarSymSet_t
      addressOf_syms; // generated or remaining variables should be passed by
                      // using their addresses

  MapArguments map_arguments;
  MapperExpressionStorage mapper_expressions;
  all_syms = mapKernelVariables(target, map_arguments, mapper_expressions,
                                offload_ctx);

  for (const GpuReductionBinding &reduction : offload_ctx.reductions) {
    ROSE_ASSERT(reduction.buffer != nullptr && reduction.source != nullptr);
    SgVariableSymbol *buffer = getFirstVarSym(reduction.buffer);
    ROSE_ASSERT(buffer != nullptr);
    all_syms.insert(buffer);
    offload_ctx.argument_captures.push_back(buffer);
  }

  SgFunctionDeclaration *enclosing_function =
      getEnclosingFunctionDeclaration(target);
  const string func_name = outlinedFunctionName(target, enclosing_function);

  SgGlobal *g_scope = SageInterface::getGlobalScope(body_block);
  ROSE_ASSERT(g_scope != NULL);

  // pass all the parameters by reference
  for (std::set<const SgVariableSymbol *>::iterator iter = all_syms.begin();
       iter != all_syms.end(); iter++) {
    if (!isPointerType((*iter)->get_type()) &&
        !isSgArrayType((*iter)->get_type()) &&
        offload_ctx.literal_target_param_syms.find(
            const_cast<SgVariableSymbol *>(*iter)) ==
            offload_ctx.literal_target_param_syms.end()) {
      addressOf_syms.insert(*iter);
    };
  };

  std::set<SgInitializedName *> restoreVars;
  Outliner::OutlinedLocalTypeTemplatePlan local_type_template_plan =
      Outliner::planTypeParameters(body_block, all_syms);
  Outliner::OutlinedFunctionParameterBindings parameter_bindings;
  SgFunctionDeclaration *result = Outliner::generateFunction(
      body_block, func_name + "kernel__", all_syms, addressOf_syms, restoreVars,
      NULL, g_scope, local_type_template_plan, parameter_bindings);
  if (!local_type_template_plan.entries.empty()) {
    fprintf(stderr, "REX_OMP_INVARIANT[target-local-type-call]: target kernel "
                    "requires explicit local type template arguments\n");
    ROSE_ABORT();
  }
  SgFunctionDeclaration *result_decl =
      isSgFunctionDeclaration(result->get_firstNondefiningDeclaration());
  ROSE_ASSERT(result_decl != NULL);
  lowerTargetKernelParameters(result, offload_ctx.argument_captures,
                              offload_ctx.literal_target_param_syms,
                              parameter_bindings);
  retireConsumedTargetDevicePlaceholders(offload_ctx);
  recordTargetKernelLaunchBounds(result, kernel_launch_bounds);
  result_decl->get_functionModifier()
      .setCudaKernel(); // add __global__ modifier

  result->get_functionModifier().setCudaKernel();

  SgGlobal *glob_scope = getGlobalScope(target);
  if (glob_scope == NULL || glob_scope != g_scope ||
      result->get_parent() != glob_scope || result->get_scope() != glob_scope ||
      !glob_scope->statementExistsInScope(result)) {
    fprintf(stderr,
            "REX_OMP_INVARIANT[target-kernel-publication]: function=%p "
            "parent=%p scope=%p target-global=%p construction-global=%p was "
            "not published exactly once by the outliner\n",
            static_cast<void *>(result),
            static_cast<void *>(result->get_parent()),
            static_cast<void *>(result->get_scope()),
            static_cast<void *>(glob_scope), static_cast<void *>(g_scope));
    ROSE_ABORT();
  }
  SgFunctionSymbol *func_symbol =
      glob_scope->lookup_function_symbol(result->get_name());
  ROSE_ASSERT(func_symbol != NULL);

  if (is_loop) {
    // The exact associated loop identity is preserved when the outliner moves
    // the body into the generated function; never rediscover it by descendant
    // search.
    if (!isAncestor(result, loop)) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[target-spmd-associated-loop]: "
              "outlined function=%p does not own exact loop=%p\n",
              static_cast<void *>(result), static_cast<void *>(loop));
      ROSE_ABORT();
    }
    transOmpTargetLoopBlock(loop);
  }

  SgVariableDeclaration *device_id_decl =
      buildDeviceIdDeclaration(target, outlined_driver_body);
  appendStatement(device_id_decl, outlined_driver_body);

  SgVariableDeclaration *threads_per_block_decl = buildVariableDeclaration(
      "_threads_per_block_", launch_dimension_type,
      buildAssignInitializer(omp_num_threads, launch_dimension_type),
      outlined_driver_body);
  appendStatement(threads_per_block_decl, outlined_driver_body);

  SgVariableDeclaration *tripcount_decl = nullptr;
  if (tripcount != nullptr) {
    SgType *tripcount_type = buildLongLongType();
    tripcount_decl = buildVariableDeclaration(
        "__rex_tripcount", tripcount_type,
        buildAssignInitializer(tripcount, tripcount_type),
        outlined_driver_body);
    appendStatement(tripcount_decl, outlined_driver_body);
  }
  if (is_loop && !has_explicit_num_threads)
    limitThreadsPerBlock(threads_per_block_decl, tripcount_decl,
                         nested_loop_depth, outlined_driver_body);

  // Now we have num_block declaration, we can insert the per block declaration
  // used for reduction variables
  for (const GpuReductionBinding &reduction : offload_ctx.reductions) {
    SgVariableDeclaration *decl = reduction.buffer;
    ROSE_ASSERT(decl != nullptr);
    insertStatementAfter(num_blocks_decl, decl);
    SgVariableSymbol *sym = getFirstVarSym(decl);
    SgPointerType *pointer_type = isSgPointerType(sym->get_type());
    ROSE_ASSERT(pointer_type != NULL);
    SgType *base_type = pointer_type->get_base_type();
    SgType *size_type =
        SageInterface::requireTargetSizeType(outlined_driver_body);
    MapArgumentExpressions buffer;
    buffer.mapping_expression = buildVarRefExp(sym);
    buffer.mapping_base_expression = buildVarRefExp(sym);
    buffer.mapping_size_expression = buildCastExp(
        buildMultiplyOp(buildVarRefExp(num_blocks_decl),
                        buildSizeOfOp(base_type, size_type), size_type),
        buildLongLongType());
    buffer.mapping_type_expression =
        buildIntVal(OMP_TGT_MAPTYPE_TARGET_PARAM | OMP_TGT_MAPTYPE_FROM);
    map_arguments.single.push_back(buffer);
  }

  // generate the cuda kernel launch statement
  // e.g.  axpy_ompacc_cuda <<<numBlocks, threadsPerBlock>>>(dev_x,  dev_y,
  // VEC_LEN, a);

  ROSE_ASSERT(func_symbol != NULL);
  // in the original function, we call the outlined driver and pass all the
  // required variables by reference prepare all the parameters for using LLVM
  // GPU offloading
  SgClassDeclaration *tgt_offload_entry = getOrBuildRuntimeStructDeclaration(
      getGlobalScope(target), "__tgt_offload_entry");

  SgType *kernel_id_type = buildCharType();
  SgVariableDeclaration *outlined_kernel_id_decl = buildVariableDeclaration(
      func_name + "id__", kernel_id_type,
      buildAssignInitializer(buildIntVal(0), kernel_id_type), g_scope);

  // define the entry point
  SgExprListExp *offload_entry_parameters = buildExprListExp(
      buildCastExp(
          buildExactAddressOfOp(buildVarRefExp(outlined_kernel_id_decl)),
          buildPointerType(buildVoidType())),
      buildStringVal(func_name + "kernel__"), buildIntVal(0), buildIntVal(0),
      buildIntVal(0));
  SgType *offload_entry_type = tgt_offload_entry->get_type();
  SgBracedInitializer *offload_entry_initilization =
      buildBracedInitializer(offload_entry_parameters, offload_entry_type);
  SgVariableDeclaration *offload_entry_decl = buildVariableDeclaration(
      func_name + "omp_offload_entry__", offload_entry_type,
      buildAssignInitializer(offload_entry_initilization, offload_entry_type),
      g_scope);
  addGnuAttribute(offload_entry_decl->get_decl_item(
                      SgName(func_name + "omp_offload_entry__")),
                  "section", {buildStringVal("omp_offloading_entries")});

  prependGlobalDeclPreservingLeadingPreproc(offload_entry_decl, g_scope);
  prependGlobalDeclPreservingLeadingPreproc(outlined_kernel_id_decl, g_scope);

  SgType *host_pointer_type = buildPointerType(buildVoidType());
  SgVariableDeclaration *host_point_decl = buildVariableDeclaration(
      "__host_ptr", host_pointer_type,
      buildAssignInitializer(buildCastExp(buildExactAddressOfOp(buildVarRefExp(
                                              outlined_kernel_id_decl)),
                                          host_pointer_type),
                             host_pointer_type),
      outlined_driver_body);
  appendStatement(host_point_decl, outlined_driver_body);

  MapArgumentArrays argument_arrays =
      buildMapArgumentArrays(map_arguments, outlined_driver_body);

  // A block reduces the values of its threads in shared memory. The largest
  // type of a reduction has eight bytes.
  SgExpression *shared_memory_size =
      offload_ctx.reductions.empty()
          ? static_cast<SgExpression *>(buildIntVal(0))
          : buildMultiplyOp(buildVarRefExp(threads_per_block_decl),
                            buildIntVal(8), launch_dimension_type);
  SgVariableDeclaration *kernel_args_decl = buildTargetKernelArgsDeclaration(
      g_scope, outlined_driver_body, argument_arrays, num_blocks_decl,
      threads_per_block_decl,
      tripcount_decl != nullptr ? buildVarRefExp(tripcount_decl) : nullptr,
      shared_memory_size);
  appendStatement(kernel_args_decl, outlined_driver_body);

  // call __tgt_target_kernel to execute the CUDA kernel
  SgVariableSymbol *kernel_args_sym = getFirstVarSym(kernel_args_decl);
  ROSE_ASSERT(kernel_args_sym != NULL);
  SgExprListExp *parameters = buildExprListExp(
      buildVarRefExp(device_id_decl), buildVarRefExp(num_blocks_decl),
      buildVarRefExp(threads_per_block_decl), buildVarRefExp(host_point_decl),
      buildExactAddressOfOp(buildVarRefExp(kernel_args_sym)));
  SgExprStatement *func_offloading_stmt = buildFunctionCallStmt(
      "__tgt_target_kernel", buildIntType(), parameters, outlined_driver_body);
  setSourcePositionForTransformation(func_offloading_stmt);
  appendStatement(func_offloading_stmt, outlined_driver_body);

  appendMapArgumentArrayCleanup(argument_arrays, outlined_driver_body);

  for (const GpuReductionBinding &reduction : offload_ctx.reductions) {
    SgVariableSymbol *current_symbol = getFirstVarSym(reduction.buffer);
    ROSE_ASSERT(current_symbol != nullptr && reduction.source != nullptr);
    SgType *type = isSgPointerType(current_symbol->get_type())->get_base_type();
    SgVariableDeclaration *host_value = buildVariableDeclaration(
        "__reduction_host_" + reduction.source->get_name().getString(), type,
        buildAssignInitializer(buildVarRefExp(reduction.source), type),
        outlined_driver_body);
    appendStatement(host_value, outlined_driver_body);
    auto append_call = [&](const char *function, SgExprListExp *arguments) {
      arguments->append_expression(buildSizeOfOp(
          type, SageInterface::requireTargetSizeType(outlined_driver_body)));
      appendStatement(buildFunctionCallStmt(function, buildVoidType(),
                                            arguments, outlined_driver_body),
                      outlined_driver_body);
    };
    append_call("rex_omp_begin_reduction",
                buildExprListExp(
                    buildVarRefExp(device_id_decl),
                    buildExactAddressOfOp(buildVarRefExp(reduction.source))));
    appendStatement(generateTargetReduceOnCPU(
                        reduction.source, current_symbol, num_blocks_decl,
                        reduction.operation, outlined_driver_body),
                    outlined_driver_body);
    append_call("rex_omp_end_reduction",
                buildExprListExp(
                    buildVarRefExp(device_id_decl),
                    buildExactAddressOfOp(buildVarRefExp(reduction.source)),
                    buildExactAddressOfOp(buildVarRefExp(host_value))));

    // The host owns and releases its per-block result buffer.
    SgFunctionCallExp *func_call_exp2 = buildFunctionCallExp(
        "free", buildVoidType(),
        buildExprListExp(
            buildVarRefExp(const_cast<SgVariableSymbol *>(current_symbol))),
        outlined_driver_body);
    appendStatement(buildExprStatement(func_call_exp2), outlined_driver_body);
  }

  //------------now remove omp parallel since everything within it has been
  // outlined to a function
  removeStatement(target, false);
  attachComment(device_id_decl, "Launch CUDA kernel ...",
                PreprocessingInfo::C_StyleComment);

  // Restore preprocessing info attached to the original directive.
  if (!save_buf_inside.empty()) {
    for (PreprocessingInfo *info : save_buf_inside) {
      if (info != nullptr) {
        info->setRelativePosition(PreprocessingInfo::after);
      }
    }
    SageInterface::pastePreprocessingInfo(
        outlined_driver_body, PreprocessingInfo::after, save_buf_inside);
  }
  SageInterface::pastePreprocessingInfo(outlined_driver_body,
                                        PreprocessingInfo::before, save_buf1);
  SageInterface::pastePreprocessingInfo(outlined_driver_body,
                                        PreprocessingInfo::after, save_buf2);

  recordTargetOutlinedFunction(isSgFunctionDeclaration(result),
                               enclosing_function);
  retireConsumedOmpDirective(target);
}

// The value of the only clause of one kind on a directive
static SgExpression *copyOnlyClauseExpression(SgOmpClauseBodyStatement *target,
                                              VariantT kind) {
  Rose_STL_Container<SgOmpClause *> clauses = getClause(target, kind);
  ROSE_ASSERT(clauses.size() == 1);
  SgOmpExpressionClause *clause = isSgOmpExpressionClause(clauses[0]);
  ROSE_ASSERT(clause != nullptr && clause->get_expression() != nullptr);
  return copyExpression(clause->get_expression());
}

//! Translate a target region or a directive that combines target with teams,
//! parallel and a loop.
static void transOmpTargetRegion(SgNode *node) {
  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != nullptr);
  waitForDependences(target);

  const unsigned constructs = leafConstructs(target);
  ROSE_ASSERT((constructs & kTarget) != 0);
  const bool has_teams = (constructs & kTeams) != 0;
  const bool has_threads = (constructs & kParallel) != 0;
  const bool is_loop = (constructs & (kDistribute | kFor)) != 0;
  auto clause_or_one = [target](bool has_clause, VariantT kind) {
    return has_clause ? copyOnlyClauseExpression(target, kind)
                      : static_cast<SgExpression *>(buildIntVal(1));
  };
  // The kernel can only be compiled for a number of threads that is constant.
  SgExpression *launch_bounds =
      clause_or_one(has_threads, V_SgOmpNumThreadsClause);
  if (!SageInterface::isIntegralConstantExpression(launch_bounds) ||
      !NodeQuery::querySubTree(launch_bounds, V_SgVarRefExp).empty()) {
    SageInterface::deleteAST(launch_bounds);
    launch_bounds = nullptr;
  }
  transOmpTargetSpmd(target, clause_or_one(has_teams, V_SgOmpNumTeamsClause),
                     clause_or_one(has_threads, V_SgOmpNumThreadsClause),
                     launch_bounds, is_loop, has_threads);
}

// The threads of a parallel region in a kernel wait for each other.
static SgStatement *buildKernelBarrier(SgScopeStatement *scope) {
  return buildFunctionCallStmt("__syncthreads", buildVoidType(),
                               buildExprListExp(), scope);
}

void transOmpLoopInTargetRegion(SgNode *node) {
  // Sanity check first
  ROSE_ASSERT(node != NULL);
  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);

  SgForStatement *loop = requireExactAssociatedForLoop(
      target, target->get_body(), AssociatedLoopPathContract::Target,
      "target-region-loop");
  deleteAST(takeLoopAttributes(loop));
  ensureBasicBlockAsBodyOfOmpBodyStmt(target);
  SgBasicBlock *body = isSgBasicBlock(target->get_body());
  ROSE_ASSERT(body != nullptr);
  transOmpVariables(target, body);
  transOmpTargetLoopBlock(loop);
  const bool has_barrier = !hasClause(target, V_SgOmpNowaitClause);
  replaceOmpDirectiveWithBody(target, "target-region-loop");
  if (has_barrier)
    insertStatementAfter(body, buildKernelBarrier(body->get_scope()));
}

// Run the iterations of a simd construct in order. The copies of the
// lastprivate variables have the results then if there was an iteration.
static void transOmpSimdWithoutVectors(SgOmpClauseBodyStatement *target) {
  SgBasicBlock *body =
      isSgBasicBlock(ensureBasicBlockAsBodyOfOmpBodyStmt(target));
  ROSE_ASSERT(body != nullptr);
  SgVariableDeclaration *has_results = nullptr;
  if (hasClause(target, V_SgOmpLastprivateClause)) {
    has_results = buildVariableDeclaration(
        generateUniqueVariableName(body, "has_results"), buildIntType(),
        buildAssignInitializer(buildIntVal(0), buildIntType()), body);
    prependStatement(has_results, body);
    prependStatement(
        buildAssignStatement(buildVarRefExp(has_results), buildIntVal(1)),
        ensureBasicBlockAsBodyOfFor(getAffectedForLoops(target).back()));
  }
  transOmpVariables(target, body, has_results);
  replaceOmpDirectiveWithBody(target, "simd-without-vectors");
}

// Lower the clauses of a simd construct that say when or how well it can use
// vectors.  Only the condition changes the program:
//   if (condition)
//     #pragma omp simd ...
//   else
//     the iterations in order
static void transOmpSimdHints(SgOmpClauseBodyStatement *target) {
  for (VariantT kind :
       {V_SgOmpOrderClause, V_SgOmpAlignedClause, V_SgOmpNontemporalClause})
    removeClause(target, kind);
  const auto conditions = getClause(target, V_SgOmpIfClause);
  if (conditions.empty())
    return;
  ROSE_ASSERT(conditions.size() == 1);
  SgExpression *condition =
      copyExpression(isSgOmpIfClause(conditions.front())->get_expression());
  removeClause(target, V_SgOmpIfClause);
  auto *in_order = isSgOmpClauseBodyStatement(copyStatement(target));
  SgBasicBlock *vector_block = buildBasicBlock();
  replaceStatement(target,
                   buildIfStmt(buildExprStatement(condition), vector_block,
                               buildBasicBlock(in_order)),
                   true);
  appendStatement(target, vector_block);
  transOmpSimdWithoutVectors(in_order);
}

// The outer loops of a simd construct can run in order.  Only the innermost
// loop needs vectors, so that no index has to be computed from another one.
static void moveSimdToInnermostLoop(SgOmpClauseBodyStatement *target) {
  const std::vector<size_t> tiles(requireExactCollapseFactor(target), 1);
  const auto plan = SageInterface::requireCheckedLoopTilingPlan(
      requireExactAssociatedForLoop(target, target->get_body(),
                                    AssociatedLoopPathContract::Simd,
                                    "simd-collapse-loop"),
      tiles, "simd-collapse", SageInterface::LoopInvariance::guaranteed);
  SgForStatement *loop = &plan.loops().back().loop();
  removeClause(target, V_SgOmpCollapseClause);
  if (tiles.size() == 1)
    return;
  SgStatement *body = target->get_body();
  target->set_body(nullptr);
  body->set_parent(nullptr);
  replaceStatement(target, body, true);
  replaceStatement(loop, target);
  target->set_body(loop);
  loop->set_parent(target);
}

/*
 * Expected AST layout:
 *  SgOmpSectionsStatement
 *    SgBasicBlock
 *      SgOmpSectionStatement (1 or more section statements here)
 *        SgBasicBlock
 *          SgStatement
 *
 * Lowering strategy:
 *   Translate sections as a static-scheduled iteration space [0, N-1] using
 *   __kmpc_for_static_init_4/__kmpc_for_static_fini so host lowering uses the
 *   LLVM OpenMP runtime.
 * */
void transOmpSections(SgNode *node) {
  //    cout<<"Entering transOmpSections() ..."<<endl;
  ROSE_ASSERT(node != NULL);
  // verify the AST is expected
  SgOmpSectionsStatement *target = isSgOmpSectionsStatement(node);
  ROSE_ASSERT(target != NULL);
  const KmpcGlobalTidSourceContext tid_context =
      require_kmpc_global_tid_source_context(target);
  SgScopeStatement *scope = target->get_scope();
  ROSE_ASSERT(scope != NULL);
  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);

  SgBasicBlock *bb1 = buildBasicBlock();

  SgBasicBlock *sections_block = isSgBasicBlock(body);
  ROSE_ASSERT(sections_block != NULL);
  // Move every source section while the directive is still attached to its
  // source file. The detached destination blocks are exact pending
  // transformation transactions; they acquire the replacement block's output
  // owner when their case statements are attached below.
  const SgStatementPtrList section_list = sections_block->get_statements();
  const int section_count = static_cast<int>(section_list.size());
  std::vector<SgBasicBlock *> moved_section_bodies;
  moved_section_bodies.reserve(section_list.size());
  for (SgStatement *statement : section_list) {
    SgBasicBlock *source_block = nullptr;
    if (auto *section = isSgOmpSectionStatement(statement)) {
      source_block =
          isSgBasicBlock(ensureBasicBlockAsBodyOfOmpBodyStmt(section));
    } else {
      // The directive of the first section is optional.
      ROSE_ASSERT(statement == section_list.front());
      source_block = replaceByBlock(statement);
    }
    ROSE_ASSERT(source_block != nullptr);
    moved_section_bodies.push_back(buildBasicBlock());
    moveStatementsBetweenBlocks(source_block, moved_section_bodies.back());
  }

  std::string sec_var_name = "xomp_section_";

  sec_var_name += StringUtility::numberToString(++gensym_counter);
  const int sec_max_value = section_count - 1;
  std::string sec_lower_name = sec_var_name + "_lower";
  std::string sec_upper_name = sec_var_name + "_upper";
  std::string sec_stride_name = sec_var_name + "_stride";
  std::string sec_last_iter_name = sec_var_name + "_last_iter";

  replaceStatement(target, bb1, true);

  SgVariableDeclaration *global_tid = get_kmpc_global_tid(tid_context, bb1);
  appendStatement(global_tid, bb1);

  // Declare a variable to store the current section id
  // Only used to support lastprivate
  SgScopeStatement *section_declaration_scope = bb1;
  SgType *section_index_type = buildIntType();
  SgVariableDeclaration *sec_var_decl = buildVariableDeclaration(
      sec_var_name, section_index_type, NULL, section_declaration_scope);
  SgVariableDeclaration *sec_lower_decl = buildVariableDeclaration(
      sec_lower_name, section_index_type, NULL, section_declaration_scope);
  SgVariableDeclaration *sec_upper_decl = buildVariableDeclaration(
      sec_upper_name, section_index_type, NULL, section_declaration_scope);
  SgVariableDeclaration *sec_stride_decl = buildVariableDeclaration(
      sec_stride_name, section_index_type, NULL, section_declaration_scope);
  SgVariableDeclaration *sec_last_iter_decl = buildVariableDeclaration(
      sec_last_iter_name, section_index_type, NULL, section_declaration_scope);

  appendStatement(sec_var_decl, bb1);

  appendStatement(sec_lower_decl, bb1);
  appendStatement(sec_upper_decl, bb1);
  appendStatement(sec_stride_decl, bb1);
  appendStatement(sec_last_iter_decl, bb1);

  appendStatement(
      buildAssignStatement(buildVarRefExp(sec_lower_decl), buildIntVal(0)),
      bb1);
  appendStatement(buildAssignStatement(buildVarRefExp(sec_upper_decl),
                                       buildIntVal(sec_max_value)),
                  bb1);
  appendStatement(
      buildAssignStatement(buildVarRefExp(sec_stride_decl), buildIntVal(1)),
      bb1);
  appendStatement(
      buildAssignStatement(buildVarRefExp(sec_last_iter_decl), buildIntVal(0)),
      bb1);

  appendCopyBarrier(target, global_tid, bb1);

  appendStatement(
      buildThreadCallStmt(
          "__kmpc_for_static_init_4", global_tid, bb1,
          {buildIntVal(kmp_sched_static_chunk),
           buildExactAddressOfOp(buildVarRefExp(sec_last_iter_decl)),
           buildExactAddressOfOp(buildVarRefExp(sec_lower_decl)),
           buildExactAddressOfOp(buildVarRefExp(sec_upper_decl)),
           buildExactAddressOfOp(buildVarRefExp(sec_stride_decl)),
           buildIntVal(1), buildIntVal(1)}),
      bb1);

  SgIfStmt *clamp_upper = buildIfStmt(
      buildGreaterThanOp(buildVarRefExp(sec_upper_decl),
                         buildIntVal(sec_max_value), exactLogicalResultType()),
      buildAssignStatement(buildVarRefExp(sec_upper_decl),
                           buildIntVal(sec_max_value)),
      NULL);
  appendStatement(clamp_upper, bb1);

  SgIfStmt *init_section_id = buildIfStmt(
      buildLessOrEqualOp(buildVarRefExp(sec_lower_decl),
                         buildVarRefExp(sec_upper_decl),
                         exactLogicalResultType()),
      buildAssignStatement(buildVarRefExp(sec_var_decl),
                           buildVarRefExp(sec_lower_decl)),
      buildAssignStatement(buildVarRefExp(sec_var_decl), buildIntVal(-1)));
  appendStatement(init_section_id, bb1);

  // while (_section_1 >=0) {}
  SgWhileStmt *while_stmt = buildWhileStmt(
      buildGreaterOrEqualOp(buildVarRefExp(sec_var_decl), buildIntVal(0),
                            exactLogicalResultType()),
      buildBasicBlock());
  appendStatement(while_stmt, bb1);
  // switch () {}
  SgSwitchStatement *switch_stmt = buildSwitchStatement(
      buildExprStatement(buildVarRefExp(sec_var_decl)), buildBasicBlock());
  appendStatement(switch_stmt, isSgBasicBlock(while_stmt->get_body()));
  // case 0, case 1, ...
  for (int i = 0; i < section_count; i++) {
    SgBasicBlock *target_bb = moved_section_bodies[i];
    ROSE_ASSERT(target_bb != NULL);
    SgCaseOptionStmt *option_stmt =
        buildCaseOptionStmt(buildIntVal(i), target_bb);
    appendStatement(option_stmt, isSgBasicBlock(switch_stmt->get_body()));
    ROSE_ASSERT(option_stmt->get_body() == target_bb &&
                target_bb->get_parent() == option_stmt);
    appendStatement(buildBreakStmt(), target_bb);

  } // end case 0, 1, ...
  // default option:
  SgDefaultOptionStmt *default_stmt = buildDefaultOptionStmt(buildBasicBlock(
      buildFunctionCallStmt("abort", buildVoidType(), NULL, scope)));
  appendStatement(default_stmt, isSgBasicBlock(switch_stmt->get_body()));

  SgBasicBlock *while_body = isSgBasicBlock(while_stmt->get_body());
  appendStatement(
      buildAssignStatement(buildVarRefExp(sec_var_decl),
                           buildAddOp(buildVarRefExp(sec_var_decl),
                                      buildIntVal(1), section_index_type)),
      while_body);

  // Build the conditional body as one detached subtree.  Its physical output
  // identity is published with the enclosing if statement below.
  SgBasicBlock *advance_block = buildBasicBlock(
      buildAssignStatement(buildVarRefExp(sec_lower_decl),
                           buildAddOp(buildVarRefExp(sec_lower_decl),
                                      buildVarRefExp(sec_stride_decl),
                                      section_index_type)),
      buildAssignStatement(buildVarRefExp(sec_upper_decl),
                           buildAddOp(buildVarRefExp(sec_upper_decl),
                                      buildVarRefExp(sec_stride_decl),
                                      section_index_type)),
      buildIfStmt(buildGreaterThanOp(buildVarRefExp(sec_upper_decl),
                                     buildIntVal(sec_max_value),
                                     exactLogicalResultType()),
                  buildAssignStatement(buildVarRefExp(sec_upper_decl),
                                       buildIntVal(sec_max_value)),
                  NULL),
      buildIfStmt(
          buildLessOrEqualOp(buildVarRefExp(sec_lower_decl),
                             buildVarRefExp(sec_upper_decl),
                             exactLogicalResultType()),
          buildAssignStatement(buildVarRefExp(sec_var_decl),
                               buildVarRefExp(sec_lower_decl)),
          buildAssignStatement(buildVarRefExp(sec_var_decl), buildIntVal(-1))));
  appendStatement(buildIfStmt(buildGreaterThanOp(buildVarRefExp(sec_var_decl),
                                                 buildVarRefExp(sec_upper_decl),
                                                 exactLogicalResultType()),
                              advance_block, NULL),
                  while_body);

  const bool can_be_canceled = canBeCanceled(while_stmt);
  cancelWorksharing(while_stmt, nullptr, bb1);

  // This should happen before the barrier is inserted.
  transOmpVariables(target, bb1, sec_last_iter_decl);

  appendStatement(
      buildThreadCallStmt("__kmpc_for_static_fini", global_tid, bb1), bb1);

  if (!hasClause(target, V_SgOmpNowaitClause))
    appendStatement(can_be_canceled ? buildEndOfCancellation(target, bb1)
                                    : buildBarrierCall(global_tid, bb1),
                    bb1);
  SgStatementPtrList consumed_sections;
  consumed_sections.swap(sections_block->get_statements());
  for (SgStatement *section : consumed_sections) {
    section->set_parent(nullptr);
    retireConsumedOmpDirective(section);
  }
  retireConsumedOmpDirective(target);
}

// Put the body of a directive in its place, between two calls.
static void enterAndLeaveBody(SgOmpBodyStatement *target, const char *owner,
                              SgStatement *enter, SgStatement *leave) {
  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != nullptr);
  replaceOmpDirectiveWithBody(target, owner);
  insertStatementBefore(body, enter);
  insertStatementAfter(body, leave);
}

static SgStatement *buildAtomicCall(const char *name, SgScopeStatement *scope) {
  return buildFunctionCallStmt(getKmpcRuntimeFunctionName(name),
                               buildVoidType(), NULL, scope);
}

// Whether a node belongs to the function of a target region
static bool isInOmpTargetOffloadingFunc(SgNode *node) {
  return target_outlined_function_list != nullptr &&
         std::find(target_outlined_function_list->begin(),
                   target_outlined_function_list->end(),
                   getEnclosingFunctionDeclaration(node)) !=
             target_outlined_function_list->end();
}

void transOmpAtomic(SgNode *node) {
  SgOmpAtomicStatement *target = isSgOmpAtomicStatement(node);
  ROSE_ASSERT(target != NULL);
  if (isInOmpTargetOffloadingFunc(target))
    return lowerKernelAtomic(target);
  if (hasClause(target, V_SgOmpCompareClause))
    compareRepresentations(target->get_body());
  SgScopeStatement *scope = target->get_scope();
  SgStatement *body = target->get_body();
  SgStatement *enter = buildAtomicCall("__kmpc_atomic_start", scope);
  enterAndLeaveBody(target, "atomic-owner", enter,
                    buildAtomicCall("__kmpc_atomic_end", scope));
  // this is actually sensitive to the type of preprocessing Info
  // In most cases, we want to move up them (such as #ifdef etc)
  movePreprocessingInfo(body, enter, PreprocessingInfo::before);
}

//! Translate the ordered directive, (not the ordered clause)
void transOmpOrdered(SgNode *node) {
  SgOmpOrderedStatement *target = isSgOmpOrderedStatement(node);
  ROSE_ASSERT(target != NULL);
  SgScopeStatement *scope = target->get_scope();
  SgVariableDeclaration *global_tid = insertGlobalTid(target);
  enterAndLeaveBody(
      target, "ordered-owner",
      buildThreadCallStmt("__kmpc_ordered", global_tid, scope),
      buildThreadCallStmt("__kmpc_end_ordered", global_tid, scope));
}

static const int kKmpCriticalNameBytes = 32; // kmp_critical_name is int32_t[8]
static const int kKmpCriticalNameAlignment = alignof(void *);

void transOmpCritical(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpCriticalStatement *target = isSgOmpCriticalStatement(node);
  ROSE_ASSERT(target != NULL);
  SgScopeStatement *scope = target->get_scope();
  ROSE_ASSERT(scope != NULL);

  string c_name = target->get_name().getString();

  // Assign a default lock variable name for unnamed critical directives.
  string g_lock_name = "xomp_critical_user_" + c_name;
  SgVariableSymbol *sym = NULL;
  SgGlobal *global = getGlobalScope(target);
  ROSE_ASSERT(global != NULL);
  sym = global->get_symbol_table()->find_variable(SgName(g_lock_name));
  if (sym == NULL) {
    SgType *lock_type =
        buildArrayType(buildIntType(), buildIntVal(kKmpCriticalNameBytes /
                                                   sizeof(std::int32_t)));
    SgVariableDeclaration *vardecl =
        buildVariableDeclaration(g_lock_name, lock_type, NULL, global);
    // The regions with this name in all files exclude each other.
    if (SgInitializedName *lock_decl = getFirstInitializedName(vardecl)) {
      lock_decl->set_gnu_attribute_alignment(kKmpCriticalNameAlignment);
      addGnuAttribute(lock_decl, "aligned",
                      {buildIntVal(kKmpCriticalNameAlignment)});
      addGnuAttribute(lock_decl, "weak");
    }
    prependGlobalDeclPreservingLeadingPreproc(vardecl, global);
    sym = getFirstVarSym(vardecl);
  }
  ROSE_ASSERT(sym != NULL);

  auto build_lock = [&]() -> SgExpression * {
    return buildCastExp(buildVarRefExp(sym), buildPointerType(buildVoidType()),
                        SgCastExp::e_C_style_cast);
  };
  SgVariableDeclaration *global_tid = insertGlobalTid(target);
  enterAndLeaveBody(
      target, "critical-owner",
      buildThreadCallStmt("__kmpc_critical", global_tid, scope, {build_lock()}),
      buildThreadCallStmt("__kmpc_end_critical", global_tid, scope,
                          {build_lock()}));
}

// Replace a directive without a body by a call.
static void
replaceByThreadCall(SgStatement *target, const char *name,
                    const std::vector<SgExpression *> &arguments = {}) {
  SgVariableDeclaration *global_tid = insertGlobalTid(target);
  replaceStatement(
      target,
      buildThreadCallStmt(name, global_tid, target->get_scope(), arguments),
      true);
  retireConsumedOmpDirective(target);
}

void transOmpTaskwait(SgNode *node) {
  SgOmpTaskwaitStatement *target = isSgOmpTaskwaitStatement(node);
  ROSE_ASSERT(target != NULL);
  if (!hasClause(target, V_SgOmpDependClause))
    return replaceByThreadCall(target, "__kmpc_omp_taskwait");
  waitForDependences(target);
  removeStatement(target, false);
  retireConsumedOmpDirective(target);
}

//! Lower one taskgroup to the exact LLVM OpenMP runtime scope operations.
void transOmpTaskgroup(SgNode *node) {
  if (node == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[taskgroup-owner]: directive is null\n");
    ROSE_ABORT();
  }
  SgOmpTaskgroupStatement *target = isSgOmpTaskgroupStatement(node);
  SgScopeStatement *scope = target != nullptr ? target->get_scope() : nullptr;
  SgStatement *body = target != nullptr ? target->get_body() : nullptr;
  SgOmpClauseList *clause_list =
      target != nullptr ? getOmpClauseList(target) : nullptr;
  if (target == nullptr || scope == nullptr || body == nullptr ||
      body->get_parent() != target || clause_list == nullptr ||
      clause_list->get_parent() != target) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[taskgroup-owner]: node=%p does not "
            "own one exact scoped body and clause list\n",
            static_cast<void *>(node));
    ROSE_ABORT();
  }
  if (!clause_list->get_clauses().empty()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[taskgroup-clause]: task reductions "
            "require their own exact runtime reduction lowering\n");
    ROSE_ABORT();
  }

  SgVariableDeclaration *global_tid = insertGlobalTid(target);
  AttachedPreprocessingInfoType before, after;
  cutPreprocessingInfo(target, PreprocessingInfo::before, before);
  cutPreprocessingInfo(target, PreprocessingInfo::after, after);
  SgBasicBlock *block = isSgBasicBlock(body);
  if (block == nullptr)
    block = ensureBasicBlockAsBodyOfOmpBodyStmt(target);
  target->set_body(nullptr);
  block->set_parent(nullptr);
  replaceStatement(target, block, true);
  prependStatement(buildThreadCallStmt("__kmpc_taskgroup", global_tid, block),
                   block);
  appendStatement(
      buildThreadCallStmt("__kmpc_end_taskgroup", global_tid, block), block);
  pastePreprocessingInfo(block, PreprocessingInfo::before, before);
  pastePreprocessingInfo(block, PreprocessingInfo::after, after);
  retireConsumedOmpDirective(target);
}

void transOmpBarrier(SgNode *node) {
  SgOmpBarrierStatement *target = isSgOmpBarrierStatement(node);
  ROSE_ASSERT(target != NULL);
  if (isInOmpTargetOffloadingFunc(target)) {
    replaceStatement(target, buildKernelBarrier(target->get_scope()), true);
    retireConsumedOmpDirective(target);
    return;
  }
  if (!canRegionBeCanceled(target))
    return replaceByThreadCall(target, "__kmpc_barrier");
  replaceStatement(target, buildBarrierCall(nullptr, target->get_scope()),
                   true);
  retireConsumedOmpDirective(target);
}

//! Simply replace the pragma with a function call to __sync_synchronize ();
void transOmpFlush(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpFlushStatement *target = isSgOmpFlushStatement(node);
  ROSE_ASSERT(target != NULL);
  SgScopeStatement *scope = target->get_scope();
  ROSE_ASSERT(scope != NULL);

  SgExprStatement *func_call_stmt = NULL;
  func_call_stmt =
      buildFunctionCallStmt("__sync_synchronize", buildVoidType(), NULL, scope);
  replaceStatement(target, func_call_stmt, true);
  retireConsumedOmpDirective(target);
}

// Lower a directive that only copies data between the host and a device.
static void transOmpTargetDataTransfer(SgNode *node) {
  SgStatement *target = isSgStatement(node);
  ROSE_ASSERT(target != nullptr);
  waitForDependences(target);
  MapperExpressionStorage mapper_expressions;
  MapArguments arguments =
      isSgOmpTargetUpdateStatement(target)
          ? collectOmpTargetUpdateInfo(target, mapper_expressions)
          : buildMapArguments(
                completeMapEntries(
                    collectExpandedMapItems(target, mapper_expressions), target,
                    {}, mapper_expressions),
                target->get_scope());

  SgBasicBlock *block = replaceByBlock(target);
  SgVariableDeclaration *device_id = buildDeviceIdDeclaration(target, block);
  appendStatement(device_id, block);
  const MapArgumentArrays arrays = buildMapArgumentArrays(arguments, block);
  MapArgumentArrays transferred = arrays;
  // Nothing is transferred if the condition of the directive is false.
  for (SgOmpClause *clause : getClause(target, V_SgOmpIfClause)) {
    SgVariableDeclaration *count = buildVariableDeclaration(
        "__transfer_num", buildIntType(),
        buildAssignInitializer(
            buildConditionalExp(
                copyExpression(isSgOmpIfClause(clause)->get_expression()),
                buildVarRefExp(arrays.count), buildIntVal(0), buildIntType()),
            buildIntType()),
        block);
    appendStatement(count, block);
    transferred.count = count;
  }

  switch (target->variantT()) {
  case V_SgOmpTargetUpdateStatement:
    appendTargetDataCall("__tgt_target_data_update", device_id, transferred,
                         block);
    break;
  case V_SgOmpTargetEnterDataStatement:
    appendTargetDataCall("__tgt_target_data_begin", device_id, transferred,
                         block);
    break;
  case V_SgOmpTargetExitDataStatement:
    appendTargetDataCall("__tgt_target_data_end", device_id, transferred,
                         block);
    break;
  case V_SgOmpTargetDataStatement: {
    appendTargetDataCall("__tgt_target_data_begin", device_id, transferred,
                         block);
    auto *region = isSgOmpTargetDataStatement(target);
    SgStatement *body = region->get_body();
    body->set_parent(nullptr);
    region->set_body(nullptr);
    appendStatement(body, block);
    appendTargetDataCall("__tgt_target_data_end", device_id, transferred,
                         block);
    break;
  }
  default:
    ROSE_ABORT();
  }
  appendMapArgumentArrayCleanup(arrays, block);
  removeStatement(target, false);
  retireConsumedOmpDirective(target);
}

// An allocator only says which memory suits a variable, but the variable needs
// the alignment.
static void transOmpAllocate(SgNode *node) {
  SgOmpAllocateStatement *target = isSgOmpAllocateStatement(node);
  ROSE_ASSERT(target != nullptr);
  for (SgOmpClause *clause : getClause(target, V_SgOmpAlignClause)) {
    const auto alignment = SageInterface::positiveIntegralConstant(
        isSgOmpAlignClause(clause)->get_expression());
    ROSE_ASSERT(alignment);
    for (SgExpression *item : target->get_variables()) {
      SgInitializedName *variable =
          isSgVarRefExp(item)->get_symbol()->get_declaration();
      variable->set_gnu_attribute_alignment(
          std::max<long>(*alignment, variable->get_gnu_attribute_alignment()));
      addGnuAttribute(variable, "aligned", {buildIntVal(*alignment)});
    }
  }
  removeStatement(target);
  retireConsumedOmpDirective(target);
}

// Give an atomic construct without a memory order the default of the file, as
// far as it applies to the construct.
static void
setMemoryOrder(SgOmpAtomicStatement *directive,
               SgOmpClause::omp_atomic_default_mem_order_kind_enum order) {
  for (VariantT kind :
       {V_SgOmpSeqCstClause, V_SgOmpAcqRelClause, V_SgOmpAcquireClause,
        V_SgOmpReleaseClause, V_SgOmpRelaxedClause})
    if (hasClause(directive, kind))
      return;
  const bool reads = !hasClause(directive, V_SgOmpWriteClause);
  const bool writes = !hasClause(directive, V_SgOmpReadClause);
  const bool both =
      order == SgOmpClause::e_omp_atomic_default_mem_order_kind_acq_rel;
  SgOmpClause *clause = nullptr;
  if (order == SgOmpClause::e_omp_atomic_default_mem_order_kind_seq_cst)
    clause = new SgOmpSeqCstClause();
  else if (both && reads && writes)
    clause = new SgOmpAcqRelClause();
  else if (reads &&
           (both ||
            order == SgOmpClause::e_omp_atomic_default_mem_order_kind_acquire))
    clause = new SgOmpAcquireClause();
  else if (writes &&
           (both ||
            order == SgOmpClause::e_omp_atomic_default_mem_order_kind_release))
    clause = new SgOmpReleaseClause();
  else
    return;
  setOneSourcePositionForTransformation(clause);
  getOmpClauseList(directive)->append_clause(clause);
}

namespace {
bool isAllowedLoopTransformationWrapper(SgOmpBodyStatement *wrapper) {
  return isSgOmpUnrollStatement(wrapper) != nullptr ||
         isSgOmpTileStatement(wrapper) != nullptr;
}

void requireOneExactStructuralEdge(SgNode *owner, SgNode *child,
                                   const char *contract) {
  if (owner == nullptr || child == nullptr || child->get_parent() != owner) {
    fprintf(
        stderr,
        "REX_OMP_LOWERING_INVARIANT[%s]: child=%p kind=%s parent=%p "
        "does not match exact owner=%p\n",
        contract, static_cast<void *>(child),
        child != nullptr ? child->sage_class_name() : "null",
        static_cast<void *>(child != nullptr ? child->get_parent() : nullptr),
        static_cast<void *>(owner));
    ROSE_ABORT();
  }
  const std::vector<SgNode *> successors =
      owner->get_traversalSuccessorContainer();
  const size_t matches =
      std::count(successors.begin(), successors.end(), child);
  if (matches != 1) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[%s]: child=%p kind=%s has %zu "
            "structural edges from exact owner=%p kind=%s instead of one\n",
            contract, static_cast<void *>(child), child->sage_class_name(),
            matches, static_cast<void *>(owner), owner->sage_class_name());
    ROSE_ABORT();
  }
}
} // namespace

SgStatement *requireExactAssociatedLoop(
    SgOmpBodyStatement *directive, SgStatement *expected_root,
    AssociatedLoopPathContract path_contract, const char *contract) {
  if (directive == nullptr || expected_root == nullptr || contract == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[%s]: associated-loop contract "
            "requires one directive and expected body root\n",
            contract != nullptr ? contract : "null-associated-loop-contract");
    ROSE_ABORT();
  }
  if (directive->get_body() != expected_root) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[%s]: expected root=%p does not match "
            "directive=%p exact body=%p\n",
            contract, static_cast<void *>(expected_root),
            static_cast<void *>(directive),
            static_cast<void *>(directive->get_body()));
    ROSE_ABORT();
  }
  requireOneExactStructuralEdge(directive, expected_root, contract);

  std::unordered_set<SgStatement *> visited;
  SgStatement *cursor = expected_root;
  while (true) {
    if (!visited.insert(cursor).second) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[%s]: associated-loop owner chain "
              "is cyclic at node=%p kind=%s\n",
              contract, static_cast<void *>(cursor), cursor->sage_class_name());
      ROSE_ABORT();
    }
    if (isSgForStatement(cursor) != nullptr) {
      return cursor;
    }

    SgStatement *next = nullptr;
    if (SgBasicBlock *block = isSgBasicBlock(cursor)) {
      const SgStatementPtrList &statements = block->get_statements();
      if (statements.size() != 1 || statements.front() == nullptr ||
          std::count(statements.begin(), statements.end(),
                     statements.front()) != 1) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[%s]: associated-loop block=%p "
                "contains %zu statements instead of one exact child\n",
                contract, static_cast<void *>(block), statements.size());
        ROSE_ABORT();
      }
      next = statements.front();
    } else if (SgAttributedStatement *attributed =
                   isSgAttributedStatement(cursor)) {
      next = attributed->get_statement();
    } else if (SgOmpBodyStatement *wrapper = isSgOmpBodyStatement(cursor)) {
      if (path_contract != AssociatedLoopPathContract::LoopTransformation ||
          !isAllowedLoopTransformationWrapper(wrapper)) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[%s]: OpenMP wrapper=%p kind=%s "
                "is not admitted by associated-loop path contract=%d\n",
                contract, static_cast<void *>(wrapper),
                wrapper->sage_class_name(), static_cast<int>(path_contract));
        ROSE_ABORT();
      }
      next = wrapper->get_body();
      if (next == nullptr) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[%s]: loop-transformation "
                "wrapper=%p kind=%s has no exact body\n",
                contract, static_cast<void *>(wrapper),
                wrapper->sage_class_name());
        ROSE_ABORT();
      }
    } else {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[%s]: associated-loop path reaches "
              "unsupported node=%p kind=%s\n",
              contract, static_cast<void *>(cursor), cursor->sage_class_name());
      ROSE_ABORT();
    }
    requireOneExactStructuralEdge(cursor, next, contract);
    cursor = next;
  }
}

SgForStatement *requireExactAssociatedForLoop(
    SgOmpBodyStatement *directive, SgStatement *expected_root,
    AssociatedLoopPathContract path_contract, const char *contract) {
  SgStatement *loop = requireExactAssociatedLoop(directive, expected_root,
                                                 path_contract, contract);
  if (SgForStatement *for_loop = isSgForStatement(loop)) {
    return for_loop;
  }
  fprintf(stderr,
          "REX_OMP_LOWERING_INVARIANT[%s]: associated loop=%p kind=%s is "
          "not one exact C/C++ for loop\n",
          contract, static_cast<void *>(loop), loop->sage_class_name());
  ROSE_ABORT();
}

namespace {
size_t requireFullUnrollFactor(
    const SageInterface::CheckedCanonicalLoopPlan &loop_plan) {
  const std::optional<unsigned long long> trip_count =
      SageInterface::exactCanonicalLoopTripCount(loop_plan);
  if (!trip_count) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[unroll-factor]: full unroll requires "
            "one exact target-typed constant trip count\n");
    ROSE_ABORT();
  }
  if (*trip_count > static_cast<unsigned long long>(SIZE_MAX)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[unroll-factor]: exact trip count "
            "cannot be represented as a transformation factor\n");
    ROSE_ABORT();
  }
  // A zero- or one-trip loop is already fully unrolled semantically; factor
  // one is the checked identity representation and preserves the loop header.
  return *trip_count <= 1 ? 1 : static_cast<size_t>(*trip_count);
}

} // namespace

void requireExactIntegralConstantExpression(SgExpression *expression,
                                            const char *contract) {
  if (expression == nullptr || contract == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[integral-constant-request]: "
            "expression=%p contract=%s is invalid\n",
            static_cast<void *>(expression),
            contract != nullptr ? contract : "null");
    ROSE_ABORT();
  }
  if (!SageInterface::isIntegralConstantExpression(expression)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[%s]: expression=%p kind=%s is not "
            "one exact target-ABI integral constant expression\n",
            contract, static_cast<void *>(expression),
            expression->sage_class_name());
    ROSE_ABORT();
  }
}

unsigned long long
requireExactPositiveIntegralConstant(SgExpression *expression,
                                     unsigned long long maximum,
                                     const char *contract) {
  if (expression == nullptr || maximum == 0 || contract == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[integral-constant-request]: "
            "expression=%p maximum=%llu contract=%s is invalid\n",
            static_cast<void *>(expression), maximum,
            contract != nullptr ? contract : "null");
    ROSE_ABORT();
  }
  const std::optional<unsigned long long> value =
      SageInterface::positiveIntegralConstant(expression);
  if (!value || *value > maximum) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[%s]: expression=%p kind=%s is not "
            "one exact positive target-ABI integral constant in [1,%llu]\n",
            contract, static_cast<void *>(expression),
            expression->sage_class_name(), maximum);
    ROSE_ABORT();
  }
  return *value;
}

// Make the variables of a threadprivate directive thread-local in all their
// declarations.
static void setThreadLocal(SgOmpThreadprivateStatement *directive) {
  const auto first_declaration = [](SgInitializedName *variable) {
    while (SgInitializedName *previous = variable->get_prev_decl_item())
      variable = previous;
    return variable;
  };
  std::set<SgInitializedName *> variables;
  for (SgExpression *item : directive->get_variables()) {
    auto *reference = isSgVarRefExp(item);
    ROSE_ASSERT(reference != nullptr);
    variables.insert(
        first_declaration(reference->get_symbol()->get_declaration()));
  }
  for (SgNode *candidate : NodeQuery::querySubTree(
           getEnclosingSourceFile(directive), V_SgVariableDeclaration)) {
    auto *declaration = isSgVariableDeclaration(candidate);
    if (variables.count(
            first_declaration(declaration->get_variables().front())) == 0)
      continue;
    // Its neighbors in the same declaration are not thread-local.
    if (auto *group = isSgDeclarationGroupStatement(declaration->get_parent()))
      separateDeclarations(group);
    declaration->get_declarationModifier()
        .get_storageModifier()
        .set_thread_local_storage(true);
    declaration->set_isModified(true);
  }
}

// Lower the directives among the declarations of a file that can be about code
// anywhere in it.  The other requirements than the order of atomic constructs
// are about devices.
static void lowerDeclarativeDirectives(const OpenMPNodes &openmp) {
  for (SgOmpClause *clause : openmp.clauses)
    if (auto *order = isSgOmpAtomicDefaultMemOrderClause(clause))
      for (SgNode *node : openmp.directives)
        if (auto *atomic = isSgOmpAtomicStatement(node))
          setMemoryOrder(atomic, order->get_kind());
  for (SgNode *node : openmp.directives) {
    auto *directive = isSgStatement(node);
    if (!directive->isOutputInCodeGeneration() || hasAuxiliaryOwner(directive))
      continue;
    if (auto *threadprivate = isSgOmpThreadprivateStatement(directive))
      setThreadLocal(threadprivate);
    else if (isSgOmpRequiresStatement(directive) == nullptr)
      continue;
    removeStatement(directive);
    retireConsumedOmpDirective(directive);
  }
}

static size_t requireUnrollFactor(SgOmpUnrollStatement *target,
                                  SgForStatement *loop) {
  SgOmpClauseList *clause_list = getOmpClauseList(target);
  if (clause_list == nullptr || clause_list->get_parent() != target) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[unroll-clause]: directive has no "
            "exact clause-list ownership\n");
    ROSE_ABORT();
  }
  const SgOmpClausePtrList &clauses = clause_list->get_clauses();
  if (clauses.size() != 1 || clauses.front() == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[unroll-clause]: directive has %zu "
            "clauses instead of one exact full or partial clause\n",
            clauses.size());
    ROSE_ABORT();
  }
  SgOmpClause *clause = clauses.front();
  if (clause->get_parent() != clause_list ||
      std::count(clauses.begin(), clauses.end(), clause) != 1) {
    fprintf(stderr, "REX_OMP_LOWERING_INVARIANT[unroll-clause]: clause has "
                    "no exact clause-list ownership\n");
    ROSE_ABORT();
  }
  if (clause->variantT() == V_SgOmpFullClause) {
    return requireFullUnrollFactor(
        SageInterface::requireCheckedCanonicalLoopPlan(
            loop, "omp-unroll", SageInterface::LoopInvariance::guaranteed));
  }
  if (clause->variantT() == V_SgOmpPartialClause) {
    SgOmpPartialClause *partial = static_cast<SgOmpPartialClause *>(clause);
    SgExpression *partial_expr = partial->get_expression();
    if (partial_expr == nullptr || partial_expr->get_parent() != partial) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[unroll-factor]: partial clause has "
              "no exact expression edge\n");
      ROSE_ABORT();
    }
    requireOneExactStructuralEdge(partial, partial_expr, "unroll-factor");
    return static_cast<size_t>(requireExactPositiveIntegralConstant(
        partial_expr, static_cast<unsigned long long>(SIZE_MAX),
        "unroll-factor"));
  }
  fprintf(stderr,
          "REX_OMP_LOWERING_INVARIANT[unroll-clause]: unsupported clause "
          "kind=%s\n",
          clause->sage_class_name());
  ROSE_ABORT();
}

// Without a factor the compiler decides how it unrolls a loop.  The loop stays
// as it is then.
static bool leavesLoop(SgOmpUnrollStatement *directive) {
  const SgOmpClausePtrList &clauses = directive->get_clauses();
  auto *partial =
      clauses.empty() ? nullptr : isSgOmpPartialClause(clauses.front());
  return clauses.empty() ||
         (partial != nullptr && partial->get_expression() == nullptr);
}

//! Lowers the OMP unroll statement
void transOmpUnroll(SgNode *node) {
  if (node == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[unroll-owner]: directive is null\n");
    ROSE_ABORT();
  }
  SgOmpUnrollStatement *target = isSgOmpUnrollStatement(node);
  SgNode *target_parent = target != nullptr ? target->get_parent() : nullptr;
  if (target == nullptr || target->get_scope() == nullptr ||
      target_parent == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[unroll-owner]: node=%p is not one "
            "attached scoped unroll directive\n",
            static_cast<void *>(node));
    ROSE_ABORT();
  }
  requireOneExactStructuralEdge(target_parent, target, "unroll-owner");

  if (leavesLoop(target))
    return replaceOmpDirectiveWithBody(target, "unroll-owner");

  SgStatement *body = target->get_body();
  SgForStatement *for_loop = requireExactAssociatedForLoop(
      target, body, AssociatedLoopPathContract::LoopTransformation,
      "unroll-loop");
  const SageInterface::CheckedLoopUnrollPlan unroll_plan =
      SageInterface::requireCheckedLoopUnrollPlan(
          for_loop, requireUnrollFactor(target, for_loop), "omp-unroll",
          SageInterface::LoopInvariance::guaranteed);
  SageInterface::commitLoopUnrolling(unroll_plan);
  replaceOmpDirectiveWithBody(target, "unroll-owner");
}

static std::vector<size_t> requireTileSizes(SgOmpTileStatement *target) {
  SgOmpClauseList *clause_list = getOmpClauseList(target);
  if (clause_list == nullptr || clause_list->get_parent() != target) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[tile-sizes]: directive has no exact "
            "clause-list ownership\n");
    ROSE_ABORT();
  }
  const SgOmpClausePtrList &clauses = clause_list->get_clauses();
  if (clauses.size() != 1 || clauses.front() == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[tile-sizes]: tile directive has "
            "%zu clauses instead of one exact sizes clause\n",
            clauses.size());
    ROSE_ABORT();
  }
  SgOmpClause *clause = clauses.front();
  if (clause->get_parent() != clause_list ||
      std::count(clauses.begin(), clauses.end(), clause) != 1) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[tile-sizes]: sizes clause has no "
            "exact clause-list ownership\n");
    ROSE_ABORT();
  }
  SgOmpSizesClause *sizes = isSgOmpSizesClause(clause);
  if (sizes == NULL) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[tile-sizes]: tile directive clause "
            "is not SgOmpSizesClause\n");
    ROSE_ABORT();
  }
  SgExprListExp *list = isSgExprListExp(sizes->get_expression());
  if (list == NULL || list->get_parent() != sizes ||
      list->get_expressions().empty()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[tile-sizes]: sizes clause has no "
            "nonempty exact expression list\n");
    ROSE_ABORT();
  }
  requireOneExactStructuralEdge(sizes, list, "tile-sizes");

  std::vector<size_t> tile_sizes;
  tile_sizes.reserve(list->get_expressions().size());
  for (size_t level = 0; level < list->get_expressions().size(); ++level) {
    SgExpression *size_expression = list->get_expressions()[level];
    if (size_expression == nullptr || size_expression->get_parent() != list ||
        std::count(list->get_expressions().begin(),
                   list->get_expressions().end(), size_expression) != 1) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[tile-size]: loop level=%zu has no "
              "one exact size-expression edge\n",
              level + 1);
      ROSE_ABORT();
    }
    requireOneExactStructuralEdge(list, size_expression, "tile-size");
    tile_sizes.push_back(
        static_cast<size_t>(requireExactPositiveIntegralConstant(
            size_expression, static_cast<unsigned long long>(SIZE_MAX),
            "tile-size")));
  }

  return tile_sizes;
}

//! Collect variables from OpenMP clauses: including private, firstprivate,
//! lastprivate, reduction, etc.
SgInitializedNamePtrList collectClauseVariables(SgStatement *clause_stmt,
                                                const VariantT &vt) {
  return collectClauseVariables(clause_stmt, VariantVector(vt));
}

// Collect variables from an OpenMP clause: including private, firstprivate,
// lastprivate, reduction, etc.
SgInitializedNamePtrList collectClauseVariables(SgStatement *clause_stmt,
                                                const VariantVector &vvt) {
  SgInitializedNamePtrList result;
  ROSE_ASSERT(clause_stmt != NULL);
  auto *task = isSgOmpTaskStatement(clause_stmt);
  Rose_STL_Container<SgOmpClause *> p_clause = getClause(clause_stmt, vvt);
  for (size_t i = 0; i < p_clause.size();
       i++) // can have multiple reduction clauses of different reduction
            // operations
  {
    if (task != nullptr && (isSgOmpFirstprivateClause(p_clause[i]) ||
                            isSgOmpPrivateClause(p_clause[i])))
      continue;
    SgOmpVariablesClause *vars_clause = isSgOmpVariablesClause(p_clause[i]);
    if (vars_clause == NULL) {
      std::ostringstream requested_variants;
      for (VariantT requested_variant : vvt) {
        requested_variants << ' ' << static_cast<int>(requested_variant);
      }
      MLOG_ERROR_CXX("ompLowering")
          << "Requested OpenMP variable-clause kind is not represented by "
             "SgOmpVariablesClause: "
          << p_clause[i]->class_name() << " (variant "
          << static_cast<int>(p_clause[i]->variantT())
          << "); requested variants:" << requested_variants.str();
      ROSE_ABORT();
    }
    SgExprListExp *vars = vars_clause->get_variables();
    if (vars == NULL) {
      MLOG_ERROR_CXX("ompLowering")
          << "OpenMP variable clause has no expression list";
      ROSE_ABORT();
    }
    for (SgExpression *reference : vars->get_expressions()) {
      SgVariableSymbol *symbol = extractClauseVariableSymbol(reference);
      if (symbol == NULL) {
        MLOG_ERROR_CXX("ompLowering")
            << "OpenMP variable clause contains an unresolved semantic "
               "expression";
        ROSE_ABORT();
      }
      ROSE_ASSERT(symbol->get_declaration() != NULL);
      result.push_back(symbol->get_declaration());
    }
  }
  if (auto *task = isSgOmpTaskStatement(clause_stmt)) {
    for (const auto &entry :
         {std::make_pair(V_SgOmpFirstprivateClause,
                         &task->get_semantic_firstprivate_variables()),
          std::make_pair(V_SgOmpPrivateClause,
                         &task->get_semantic_private_variables())}) {
      if (std::find(vvt.begin(), vvt.end(), entry.first) == vvt.end())
        continue;
      task->validate_semantic_data_environment();
      for (SgInitializedName *variable : *entry.second)
        if (std::find(result.begin(), result.end(), variable) == result.end())
          result.push_back(variable);
    }
  }
  return result;
}

SgExpression *getClauseExpression(SgStatement *clause_stmt,
                                  const VariantVector &vvt) {
  // It is possible that the requested clauses are not found. We allow returning
  // NULL expression. Liao, 6/16/2015
  const auto clauses = getClause(clause_stmt, vvt);
  return clauses.empty()
             ? nullptr
             : isSgOmpExpressionClause(clauses.front())->get_expression();
}

//! Collect all variables from OpenMP clauses associated with an omp statement:
//! private, reduction, etc
SgInitializedNamePtrList collectAllClauseVariables(SgStatement *clause_stmt) {
  ROSE_ASSERT(clause_stmt != NULL);

  VariantVector vvt;
  vvt.push_back(V_SgOmpCopyinClause);
  vvt.push_back(V_SgOmpCopyprivateClause);
  vvt.push_back(V_SgOmpFirstprivateClause);
  vvt.push_back(V_SgOmpLastprivateClause);
  vvt.push_back(V_SgOmpLinearClause);
  vvt.push_back(V_SgOmpPrivateClause);
  vvt.push_back(V_SgOmpReductionClause);

  return collectClauseVariables(clause_stmt, vvt);
}

bool isInClauseVariableList(SgInitializedName *var,
                            SgOmpClauseBodyStatement *clause_stmt,
                            const VariantVector &vvt) {
  ROSE_ASSERT(var != nullptr);
  SgInitializedNamePtrList var_list = collectClauseVariables(clause_stmt, vvt);
  return find(var_list.begin(), var_list.end(), var) != var_list.end();
}

// The item of a reduction clause for a variable, and the operation
static SgExpression *
findReductionItem(SgInitializedName *variable,
                  SgOmpClauseBodyStatement *clause_stmt,
                  SgOmpClause::omp_reduction_identifier_enum &operation) {
  for (SgOmpClause *clause : getClause(clause_stmt, V_SgOmpReductionClause)) {
    auto *reduction = isSgOmpReductionClause(clause);
    ROSE_ASSERT(reduction != nullptr);
    for (SgExpression *item : reduction->get_variables()->get_expressions()) {
      SgVariableSymbol *symbol = extractClauseVariableSymbol(item);
      ROSE_ASSERT(symbol != nullptr);
      if (symbol->get_declaration() == variable) {
        operation = reduction->get_identifier();
        return item;
      }
    }
  }
  return nullptr;
}

SgVarRefExp *findArrayPart(SgExpression *part,
                           std::vector<SgPntrArrRefExp *> &subscripts) {
  while (true) {
    if (auto *cast = isSgCastExp(part)) {
      part = cast->get_operand();
    } else if (auto *subscript = isSgPntrArrRefExp(part)) {
      subscripts.insert(subscripts.begin(), subscript);
      part = subscript->get_lhs_operand();
    } else {
      return isSgVarRefExp(part);
    }
  }
}

// The largest or the lowest value of an arithmetic type
static SgExpression *buildTypeLimit(SgType *type, bool largest,
                                    SgNode *context) {
  type = Rose::AST::unspelledType(Rose::AST::referencedType(type));
  SgExpression *limit = isSgTypeFloat(type)    ? buildFloatVal(FLT_MAX)
                        : isSgTypeDouble(type) ? buildDoubleVal(DBL_MAX)
                        : isSgTypeLongDouble(type)
                            ? buildLongDoubleVal(LDBL_MAX)
                            : static_cast<SgExpression *>(nullptr);
  if (limit != nullptr)
    return largest ? limit : buildMinusOp(limit, type);

  bool is_unsigned = false;
  unsigned width = 0;
  requireTargetIntegerDomain(type, context, is_unsigned, width);
  ROSE_ASSERT(width > 1 && width <= 64);
  if (is_unsigned)
    return largest ? buildUnsignedLongLongIntVal(~0ULL >> (64 - width))
                   : static_cast<SgExpression *>(buildIntVal(0));
  const auto maximum = static_cast<long long>(~0ULL >> (65 - width));
  limit = width > 32 ? buildLongLongIntVal(maximum)
                     : static_cast<SgExpression *>(buildIntVal(maximum));
  if (largest)
    return limit;
  SgType *limit_type = limit->get_type();
  return buildSubtractOp(buildMinusOp(limit, limit_type), buildIntVal(1),
                         limit_type);
}

// Whether a reduction selects a value of a type that only the instances of a
// template know
static bool
selectsDependentValue(SgOmpClause::omp_reduction_identifier_enum operation,
                      SgType *type) {
  type = Rose::AST::unspelledType(Rose::AST::referencedType(type));
  return (operation == SgOmpClause::e_omp_reduction_max ||
          operation == SgOmpClause::e_omp_reduction_min) &&
         (isSgTemplateType(type) || isSgNonrealType(type));
}

//! The value that a reduction operator starts from: it changes no other value.
SgExpression *
createInitialValueExp(SgOmpClause::omp_reduction_identifier_enum r_operator,
                      SgType *type, SgNode *context) {
  switch (r_operator) {
  case SgOmpClause::e_omp_reduction_plus:
  case SgOmpClause::e_omp_reduction_minus:
  case SgOmpClause::e_omp_reduction_bitor:
  case SgOmpClause::e_omp_reduction_bitxor:
  case SgOmpClause::e_omp_reduction_logor:
    return buildIntVal(0);
  case SgOmpClause::e_omp_reduction_mul:
  case SgOmpClause::e_omp_reduction_logand:
    return buildIntVal(1);
  case SgOmpClause::e_omp_reduction_bitand:
    return buildBitComplementOp(buildIntVal(0), buildIntType());
  case SgOmpClause::e_omp_reduction_max:
    return buildTypeLimit(type, false, context);
  case SgOmpClause::e_omp_reduction_min:
    return buildTypeLimit(type, true, context);
  default:
    cerr << "Illegal or unhandled reduction operator kind: " << r_operator
         << endl;
    ROSE_ABORT();
  }
}

static SgStatement *
buildInitialAssignment(SgOmpClause::omp_reduction_identifier_enum operation,
                       SgExpression *copy, SgType *type,
                       SgScopeStatement *scope) {
  if (selectsDependentValue(operation, type))
    return buildFunctionCallStmt(
        operation == SgOmpClause::e_omp_reduction_max ? "rex_omp_set_lowest"
                                                      : "rex_omp_set_largest",
        buildVoidType(), buildExprListExp(copy), scope);
  return buildAssignStatement(copy,
                              createInitialValueExp(operation, type, scope));
}

//! Check if a variable is in a variable list of a given clause type
bool isInClauseVariableList(SgInitializedName *var,
                            SgOmpClauseBodyStatement *clause_stmt,
                            const VariantT &vt) {
  return isInClauseVariableList(var, clause_stmt, VariantVector(vt));
}

// lastprivate can be used with loop constructs or sections.
using ExpressionBuilder = std::function<SgExpression *()>;

// Run a statement for each element of arrays of the same shape:
//   {
//     T *a_ap = (T *)a;
//     int _p_i;
//     for (_p_i = 0; _p_i < count; _p_i++)
//       ... *(a_ap + _p_i) ...;
//   }
static SgBasicBlock *buildElementLoop(
    const std::vector<std::pair<std::string, SgExpression *>> &arrays,
    SgType *element_type, SgExpression *count, SgType *index_type,
    const std::function<SgStatement *(const std::vector<ExpressionBuilder> &)>
        &build_body,
    SgScopeStatement *scope) {
  // The variables of the block must not hide those that its expressions name.
  std::set<std::string> used_names;
  const auto collect_names = [&](SgExpression *expression) {
    for (SgNode *node : NodeQuery::querySubTree(expression, V_SgVarRefExp))
      used_names.insert(isSgVarRefExp(node)->get_symbol()->get_name());
  };
  collect_names(count);
  for (const auto &array : arrays)
    collect_names(array.second);
  const auto unused_name = [&](std::string name) {
    while (!used_names.insert(name).second)
      name += "_";
    return name;
  };

  SgBasicBlock *bb = buildBasicBlock();
  SgType *pointer_type = buildPointerType(element_type);
  std::vector<SgVariableDeclaration *> pointers;
  for (const auto &[name, array] : arrays) {
    pointers.push_back(buildVariableDeclaration(
        unused_name(name + "_ap"), pointer_type,
        buildAssignInitializer(buildCastExp(array, pointer_type), pointer_type),
        bb));
    bb->append_statement(pointers.back());
  }
  SgVariableDeclaration *index =
      buildVariableDeclaration(unused_name("_p_i"), index_type, NULL, bb);
  bb->append_statement(index);

  std::vector<ExpressionBuilder> elements;
  for (SgVariableDeclaration *pointer : pointers)
    elements.push_back([=]() -> SgExpression * {
      return buildPointerDerefExp(buildAddOp(buildVarRefExp(pointer),
                                             buildVarRefExp(index),
                                             pointer_type),
                                  element_type);
    });
  bb->append_statement(buildForStatement(
      buildAssignStatement(buildVarRefExp(index), buildIntVal(0)),
      buildExprStatement(buildLessThanOp(buildVarRefExp(index), count,
                                         exactLogicalResultType())),
      buildPlusPlusOp(buildVarRefExp(index), index_type, SgUnaryOp::postfix),
      build_body(elements)));

  // The block is intentionally assembled off-tree so private-variable
  // rewriting cannot visit its generated references.  Publish the completed
  // transaction against the caller's attached output boundary before placing
  // it in the deferred insertion list.
  SageInterface::publishGeneratedSubtreeOutputOwner(bb, scope);
  return bb;
}

SgType *changeElementType(SgType *type,
                          const std::function<SgType *(SgType *)> &change) {
  auto *array = isSgArrayType(stripTypeAliasesAndReferences(type));
  if (array == nullptr)
    return typeForNewOwner(change(typeForNewOwner(type)));
  SgExpression *bound = array->get_index();
  return buildArrayType(changeElementType(array->get_base_type(), change),
                        bound != nullptr ? copyExpression(bound) : nullptr);
}

static SgType *findArrayElementType(SgType *type) {
  while (auto *array = isSgArrayType(stripTypeAliasesAndReferences(type)))
    type = array->get_base_type();
  return type;
}

// typedef int row[3];  const row values = {1, 2, 3};
static bool hasConstElements(SgType *type) {
  while (!isConstType(type)) {
    auto *array = isSgArrayType(stripTypeAliasesAndReferences(type));
    if (array == nullptr)
      return false;
    type = array->get_base_type();
  }
  return true;
}

static SgType *removeConstFromElements(SgType *type) {
  if (!hasConstElements(type))
    return type;
  return changeElementType(type, [](SgType *element) {
    while (isConstType(element)) {
      auto *alias = isSgTypedefType(element);
      element =
          alias != nullptr ? alias->get_base_type() : removeConst(element);
    }
    return element;
  });
}

// The type of an index for the elements of an array. Their number is not known
// here if a bound is variable or depends on a template.
static SgType *findIndexType(SgExpression *array, SgScopeStatement *scope) {
  unsigned long long count = 1;
  for (auto *type =
           isSgArrayType(stripTypeAliasesAndReferences(array->get_type()));
       type != nullptr; type = isSgArrayType(stripTypeAliasesAndReferences(
                            type->get_base_type()))) {
    SgExpression *bound = type->get_index();
    if (isSgIntVal(bound) == nullptr && isSgUnsignedLongVal(bound) == nullptr &&
        isSgUnsignedLongLongIntVal(bound) == nullptr)
      return SageInterface::requireTargetSizeType(scope);
    count *= SageInterface::positiveIntegralConstant(bound).value_or(0);
    if (count > static_cast<unsigned int>(std::numeric_limits<int>::max()))
      return SageInterface::requireTargetSizeType(scope);
  }
  return buildIntType();
}

static SgExpression *buildElementCount(SgExpression *array,
                                       SgType *index_type) {
  auto *type = isSgArrayType(stripTypeAliasesAndReferences(array->get_type()));
  ROSE_ASSERT(type != nullptr);
  if (isSgTypeInt(index_type) == nullptr)
    return buildDivideOp(buildSizeOfOp(copyExpression(array), index_type),
                         buildSizeOfOp(findArrayElementType(type), index_type),
                         index_type);
  const size_t count = getArrayElementCount(type);
  ROSE_ASSERT(count <= static_cast<size_t>(std::numeric_limits<int>::max()));
  return buildIntVal(static_cast<int>(count));
}

// The elements of an array that a reduction combines
struct ReducedElements {
  SgType *type = nullptr;
  SgType *index_type = nullptr;
  ExpressionBuilder original;
  ExpressionBuilder copy;
  ExpressionBuilder count;
};

//! Generate copy-back statements for reduction variables
// end_stmt_list: the statement lists to be appended
// bb1: the affected code block by the reduction clause
// orig_var: the reduction variable's original copy
// local_decl: the local copy of the reduction variable
static void insertOmpReductionCopyBackStmts(
    SgOmpClause::omp_reduction_identifier_enum r_operator,
    vector<SgStatement *> &end_stmt_list, SgBasicBlock *bb1,
    SgInitializedName *orig_var, SgVariableDeclaration *local_decl,
    const ReducedElements &elements, SgStatement *directive) {
  // One thread executes a simd construct.
  const bool needs_lock = isSgOmpSimdStatement(directive) == nullptr;
  if (needs_lock)
    end_stmt_list.push_back(buildAtomicCall("__kmpc_atomic_start", bb1));
  if (elements.type != nullptr) {
    const std::string name = orig_var->get_name().getString();
    end_stmt_list.push_back(buildElementLoop(
        {{name, elements.original()}, {name + "_copy", elements.copy()}},
        elements.type, elements.count(), elements.index_type,
        [&](const std::vector<ExpressionBuilder> &element) {
          return buildReductionStatement(r_operator, element[0], element[1]());
        },
        bb1));
  } else {
    auto *orig_var_symbol =
        isSgVariableSymbol(orig_var->get_symbol_from_symbol_table());
    end_stmt_list.push_back(buildReductionStatement(
        r_operator, [&] { return buildClauseVariableValue(orig_var_symbol); },
        buildVarRefExp(local_decl)));
  }
  if (needs_lock)
    end_stmt_list.push_back(buildAtomicCall("__kmpc_atomic_end", bb1));
}

// Declare the copy of a variable for a reduction of a part of an array, and the
// elements. The bounds of the part are evaluated once. The names below are
// simplified.
//   T *_p_a__first = &a[lower];
//   size_t _p_a__count = length;
// The thread's copy of an array has all of its elements:
//   T _p_a[N];
//   T *_p_a__copy = (T *)((char *)_p_a + ((char *)_p_a__first - (char *)a));
// If the variable is a pointer, the thread has the elements of the part only:
//   T _p_a__copy[_p_a__count];
//   T *_p_a = (T *)((char *)_p_a__copy - ((char *)_p_a__first - (char *)a));
static SgVariableDeclaration *declareReducedPart(
    const std::vector<SgPntrArrRefExp *> &subscripts, SgExpression *variable,
    const std::string &name, SgType *type, SgBasicBlock *block,
    vector<SgStatement *> &declarations, ReducedElements &elements) {
  auto declare = [&](const std::string &suffix, SgType *type,
                     SgExpression *value) {
    SgVariableDeclaration *declaration = buildVariableDeclaration(
        suffix.empty() ? name
                       : generateUniqueVariableName(block, name + suffix),
        type, value != nullptr ? buildAssignInitializer(value, type) : nullptr,
        block);
    declarations.push_back(declaration);
    return declaration;
  };

  elements.index_type = SageInterface::requireTargetSizeType(block);
  SgExpression *first = copyExpression(variable);
  SgExpression *count = nullptr;
  auto multiply = [&](SgExpression *length) {
    count = count == nullptr
                ? length
                : buildMultiplyOp(buildCastExp(count, elements.index_type),
                                  length, elements.index_type);
  };
  for (SgPntrArrRefExp *subscript : subscripts) {
    SgType *part_type = stripTypeAliasesAndReferences(first->get_type());
    SgExpression *lower = subscript->get_rhs_operand();
    if (auto *section = isSgSubscriptExpression(lower)) {
      lower = section->get_lowerBound();
      SgExpression *length = section->get_upperBound();
      if (isSgNullExpression(length) == nullptr) {
        length = copyExpression(length);
      } else {
        auto *array = isSgArrayType(part_type);
        ROSE_ASSERT(array != nullptr);
        length = copyExpression(array->get_index());
        if (isSgNullExpression(lower) == nullptr)
          length = buildSubtractOp(length, copyExpression(lower),
                                   elements.index_type);
      }
      multiply(length);
    }
    first = buildPntrArrRefExp(first,
                               isSgNullExpression(lower) != nullptr
                                   ? buildIntVal(0)
                                   : copyExpression(lower),
                               SageInterface::getElementType(part_type));
  }
  elements.type = findArrayElementType(first->get_type());
  if (isSgArrayType(stripTypeAliasesAndReferences(first->get_type())))
    multiply(buildElementCount(first, findIndexType(first, block)));
  if (count == nullptr)
    count = buildIntVal(1);

  SgType *element_pointer = buildPointerType(elements.type);
  SgType *byte_pointer = buildPointerType(buildCharType());
  SgVariableDeclaration *first_element =
      declare("__first", element_pointer,
              buildCastExp(buildExactAddressOfOp(first), element_pointer));
  SgVariableDeclaration *length =
      declare("__count", elements.index_type, count);
  auto build_bytes = [&](SgExpression *address) {
    return buildCastExp(address, byte_pointer);
  };
  SgExpression *distance =
      buildSubtractOp(build_bytes(buildVarRefExp(first_element)),
                      build_bytes(copyExpression(variable)), buildLongType());
  SgVariableDeclaration *result = nullptr;
  SgVariableDeclaration *copy = nullptr;
  if (isSgArrayType(stripTypeAliases(type))) {
    result = declare("", type, nullptr);
    copy = declare("__copy", element_pointer,
                   buildCastExp(buildAddOp(build_bytes(buildVarRefExp(result)),
                                           distance, byte_pointer),
                                element_pointer));
  } else {
    SgArrayType *storage =
        buildArrayType(elements.type, buildVarRefExp(length));
    storage->set_is_variable_length_array(true);
    copy = declare("__copy", storage, nullptr);
    result =
        declare("", type,
                buildCastExp(buildSubtractOp(build_bytes(buildVarRefExp(copy)),
                                             distance, byte_pointer),
                             type));
  }
  elements.original = [=] { return buildVarRefExp(first_element); };
  elements.copy = [=] { return buildVarRefExp(copy); };
  elements.count = [=] { return buildVarRefExp(length); };
  return result;
}

// The name of a type in the functions that reduce the values of a block of
// threads, or null if there is none for the type
static const char *blockReductionType(SgType *type) {
  switch (stripTypeAliasesAndReferences(type)->variantT()) {
  case V_SgTypeBool:
    return "bool";
  case V_SgTypeChar:
    return "char";
  case V_SgTypeSignedChar:
    return "schar";
  case V_SgTypeUnsignedChar:
    return "uchar";
  case V_SgTypeShort:
    return "short";
  case V_SgTypeUnsignedShort:
    return "ushort";
  case V_SgTypeInt:
    return "int";
  case V_SgTypeUnsignedInt:
    return "uint";
  case V_SgTypeLong:
    return "long";
  case V_SgTypeUnsignedLong:
    return "ulong";
  case V_SgTypeLongLong:
    return "longlong";
  case V_SgTypeUnsignedLongLong:
    return "ulonglong";
  case V_SgTypeFloat:
    return "float";
  case V_SgTypeDouble:
    return "double";
  default:
    return nullptr;
  }
}

//! Liao 2/12/2013. Insert the thread-block inner level reduction statement into
//! the end of the end_stmt_list
// e.g.  xomp_inner_block_reduction_float (local_error, per_block_error,
// XOMP_REDUCTION_PLUS);
static void insertInnerThreadBlockReduction(
    SgOmpClause::omp_reduction_identifier_enum r_operator,
    vector<SgStatement *> &end_stmt_list, SgBasicBlock *bb1,
    SgInitializedName *orig_var, SgVariableDeclaration *local_decl,
    SgVariableDeclaration *per_block_decl,
    GpuOffloadLoweringContext *offload_ctx) {
  ROSE_ASSERT(bb1 && orig_var && local_decl && per_block_decl);
  ROSE_ASSERT(offload_ctx != NULL);
  // The XOMP_REDUCTION_* values of libxomp.h
  int op_value = 0;
  switch (r_operator) {
  case SgOmpClause::e_omp_reduction_plus:
    op_value = 6;
    break;
  case SgOmpClause::e_omp_reduction_minus:
    op_value = 7;
    break;
  case SgOmpClause::e_omp_reduction_mul:
    op_value = 8;
    break;
  case SgOmpClause::e_omp_reduction_bitand:
    op_value = 9;
    break;
  case SgOmpClause::e_omp_reduction_bitor:
    op_value = 10;
    break;
  case SgOmpClause::e_omp_reduction_bitxor:
    op_value = 11;
    break;
  case SgOmpClause::e_omp_reduction_logand:
    op_value = 12;
    break;
  case SgOmpClause::e_omp_reduction_logor:
    op_value = 13;
    break;
  case SgOmpClause::e_omp_reduction_max:
    op_value = 14;
    break;
  case SgOmpClause::e_omp_reduction_min:
    op_value = 15;
    break;
  default:
    ROSE_ABORT();
  }

  SgVariableSymbol *var_sym = getFirstVarSym(per_block_decl);
  ROSE_ASSERT(var_sym != NULL);
  SgPointerType *var_type = isSgPointerType(var_sym->get_type());
  ROSE_ASSERT(var_type != NULL);
  SgType *reduction_type =
      stripTypeAliasesAndReferences(var_type->get_base_type());
  ROSE_ASSERT(reduction_type != nullptr);
  const char *type_suffix = blockReductionType(reduction_type);
  ROSE_ASSERT(type_suffix != nullptr);
  SgIntVal *reduction_op = buildIntVal(op_value);
  SgExprListExp *parameter_list = buildExprListExp(
      buildVarRefExp(local_decl), buildVarRefExp(per_block_decl), reduction_op);
  SgStatement *func_call_stmt = buildFunctionCallStmt(
      std::string("xomp_inner_block_reduction_") + type_suffix, buildVoidType(),
      parameter_list, bb1);
  end_stmt_list.push_back(func_call_stmt);
}
// Generate element-by-element assignment between arrays.
static SgBasicBlock *generateArrayAssignmentStatements(
    const std::string &left_name, SgExpression *left_operand,
    const std::string &right_name, SgExpression *right_operand,
    SgScopeStatement *scope) {
  ROSE_ASSERT(scope != NULL);
  ROSE_ASSERT(left_operand != NULL);
  ROSE_ASSERT(right_operand != NULL);

  SgArrayType *left_type =
      isSgArrayType(stripTypeAliasesAndReferences(left_operand->get_type()));
  SgArrayType *right_type =
      isSgArrayType(stripTypeAliasesAndReferences(right_operand->get_type()));
  ROSE_ASSERT(left_type != NULL);
  ROSE_ASSERT(right_type != NULL);
  ROSE_ASSERT(
      isTypeOrCopy(getElementType(left_type), getElementType(right_type)) ||
      isEquivalentType(removeConstFromElements(getElementType(left_type)),
                       removeConstFromElements(getElementType(right_type))));
  ROSE_ASSERT(getDimensionCount(left_type) == getDimensionCount(right_type));

  SgType *index_type = findIndexType(left_operand, scope);
  SgExpression *count = buildElementCount(left_operand, index_type);
  ROSE_ASSERT(isSgIntVal(count) == nullptr ||
              getArrayElementCount(left_type) ==
                  getArrayElementCount(right_type));
  return buildElementLoop(
      {{right_name, right_operand}, {left_name, left_operand}},
      findArrayElementType(left_type), count, index_type,
      [](const std::vector<ExpressionBuilder> &elements) {
        return buildAssignStatement(elements[1](), elements[0]());
      },
      scope);
}

// Whether the elements of an array need their copy constructor.  An array whose
// extent only the program knows can't be a member of a structure.
static bool hasCopiedElements(SgArrayType *array) {
  if (!SageInterface::is_Cxx_language() || Outliner::namesArrayBound(array))
    return false;
  SgType *element = array;
  while (auto *part = isSgArrayType(element)) {
    if (part->get_is_variable_length_array())
      return false;
    element = stripTypeAliases(part->get_base_type());
  }
  return !isScalarType(element);
}

// Copies an array of objects with their copy constructor.
//   __rex_copy__p_a __rex_object__p_a = rex_omp_copy(a);
//   Item (&_p_a)[2] = __rex_object__p_a.value;
static SgVariableDeclaration *
declareArrayCopy(const std::string &name, SgClassDeclaration *structure,
                 SgExpression *original, SgScopeStatement *scope,
                 std::vector<SgStatement *> &statements) {
  SgType *type = structure->get_type();
  SgVariableDeclaration *object = buildVariableDeclaration(
      "__rex_object_" + name, type,
      buildAssignInitializer(
          buildFunctionCallExp("rex_omp_copy", type,
                               buildExprListExp(copyExpression(original)),
                               scope),
          type),
      scope);
  SgVariableSymbol *value =
      isSgClassDeclaration(structure->get_definingDeclaration())
          ->get_definition()
          ->lookup_variable_symbol("value");
  ROSE_ASSERT(value != nullptr);
  SgType *reference = buildReferenceType(value->get_type());
  SgVariableDeclaration *result = buildVariableDeclaration(
      name, reference,
      buildAssignInitializer(buildDotExp(buildVarRefExp(object),
                                         buildVarRefExp(value),
                                         value->get_type()),
                             reference),
      scope);
  statements.insert(statements.end(), {object, result});
  return result;
}

// The thread that ran the last iteration or section assigns its copy of a
// lastprivate variable to the original variable.  The runtime sets last_iter in
// that thread.
static SgStatement *buildOmpLastprivateCopyBack(
    SgInitializedName *orig_var, SgVariableDeclaration *local_decl,
    SgVariableDeclaration *last_iter, SgBasicBlock *bb1) {
  ROSE_ASSERT(local_decl != nullptr && last_iter != nullptr);
  SgExpression *original = buildClauseVariableValue(
      isSgVariableSymbol(orig_var->get_symbol_from_symbol_table()));
  SgExpression *copy = buildVarRefExp(local_decl);
  SgStatement *assignment = nullptr;
  if (isSgArrayType(stripTypeAliasesAndReferences(original->get_type()))) {
    const std::string name = orig_var->get_name().getString();
    assignment = generateArrayAssignmentStatements(name, original,
                                                   name + "_last", copy, bb1);
  } else {
    assignment = buildAssignStatement(original, copy);
  }
  return buildIfStmt(buildNotEqualOp(buildVarRefExp(last_iter), buildIntVal(0),
                                     exactLogicalResultType()),
                     assignment, nullptr);
}

struct ExactOmpPrivateNameReservations {
  SgScopeStatement *targetScope = nullptr;
  std::map<SgVariableSymbol *, std::string> namesBySource;
  std::map<std::string, SgVariableSymbol *> sourcesByName;
};

static std::string
allocateExactOmpPrivateName(SgVariableSymbol *sourceSymbol,
                            SgScopeStatement *targetScope,
                            ExactOmpPrivateNameReservations &reservations) {
  if (sourceSymbol == NULL || sourceSymbol->get_declaration() == NULL ||
      targetScope == NULL || targetScope->get_symbol_table() == NULL) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[private-name-identity]: source=%p "
            "target=%p has no exact symbol/scope identity\n",
            static_cast<void *>(sourceSymbol),
            static_cast<void *>(targetScope));
    ROSE_ABORT();
  }
  if (reservations.targetScope == nullptr) {
    reservations.targetScope = targetScope;
  } else if (reservations.targetScope != targetScope) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[private-name-identity]: one name "
            "transaction spans distinct target scopes=%p,%p\n",
            static_cast<void *>(reservations.targetScope),
            static_cast<void *>(targetScope));
    ROSE_ABORT();
  }

  const auto existingSource = reservations.namesBySource.find(sourceSymbol);
  if (existingSource != reservations.namesBySource.end()) {
    const auto existingName =
        reservations.sourcesByName.find(existingSource->second);
    if (existingName == reservations.sourcesByName.end() ||
        existingName->second != sourceSymbol) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[private-name-identity]: source=%p "
              "has an inconsistent transaction-local reservation\n",
              static_cast<void *>(sourceSymbol));
      ROSE_ABORT();
    }
    return existingSource->second;
  }

  const std::string sourceName = sourceSymbol->get_name().getString();
  if (sourceName.empty()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[private-name-identity]: source=%p "
            "has an empty semantic name\n",
            static_cast<void *>(sourceSymbol));
    ROSE_ABORT();
  }

  const std::string baseName = "_p_" + sourceName;
  for (size_t suffix = 0;; ++suffix) {
    const std::string candidate =
        suffix == 0 ? baseName
                    : baseName + "__rex_private_" + std::to_string(suffix);
    SgSymbolTable *targetTable = targetScope->get_symbol_table();
    if (targetTable->exists(SgName(candidate))) {
      size_t exactOccupants = 0;
      const auto range =
          targetTable->get_table()->equal_range(SgName(candidate));
      for (auto current = range.first; current != range.second; ++current) {
        SgSymbol *occupied = current->second;
        if (occupied == nullptr || occupied->get_parent() != targetTable ||
            !targetTable->exists(occupied) ||
            occupied->get_scope() != targetScope) {
          fprintf(stderr,
                  "REX_OMP_LOWERING_INVARIANT[private-name-identity]: "
                  "candidate=%s is occupied by malformed symbol=%p in "
                  "target=%p\n",
                  candidate.c_str(), static_cast<void *>(occupied),
                  static_cast<void *>(targetScope));
          ROSE_ABORT();
        }
        ++exactOccupants;
      }
      if (exactOccupants == 0) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[private-name-identity]: "
                "candidate=%s is reported occupied without an exact table "
                "entry in target=%p\n",
                candidate.c_str(), static_cast<void *>(targetScope));
        ROSE_ABORT();
      }
      continue;
    }

    if (reservations.sourcesByName.count(candidate) != 0)
      continue;

    if (!reservations.namesBySource.emplace(sourceSymbol, candidate).second ||
        !reservations.sourcesByName.emplace(candidate, sourceSymbol).second) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[private-name-identity]: failed to "
              "reserve candidate=%s for exact source=%p\n",
              candidate.c_str(), static_cast<void *>(sourceSymbol));
      ROSE_ABORT();
    }
    return candidate;
  }
}

static void requireExactOmpPrivateNamePublication(
    const ExactOmpPrivateNameReservations &reservations,
    SgVariableSymbol *source, SgVariableSymbol *generated,
    SgScopeStatement *targetScope) {
  const auto reservation = reservations.namesBySource.find(source);
  if (reservation == reservations.namesBySource.end() || generated == nullptr ||
      targetScope == nullptr || reservations.targetScope != targetScope ||
      generated->get_name().getString() != reservation->second ||
      generated->get_parent() != targetScope->get_symbol_table() ||
      !targetScope->get_symbol_table()->exists(generated) ||
      generated->get_declaration() == nullptr ||
      generated->get_declaration()->get_scope() != targetScope) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[private-name-identity]: source=%p "
            "generated=%p target=%p does not publish its exact reserved "
            "identity\n",
            static_cast<void *>(source), static_cast<void *>(generated),
            static_cast<void *>(targetScope));
    ROSE_ABORT();
  }
}

static void recordExactOmpPrivateSymbolMapping(
    VariableSymbolMap_t &mapping, SgVariableSymbol *source,
    SgVariableSymbol *target, SgScopeStatement *targetScope,
    std::set<SgVariableSymbol *> &generatedTargets, bool registerTarget) {
  if (source == NULL || target == NULL || targetScope == NULL ||
      target->get_declaration() == NULL ||
      target->get_declaration()->get_scope() != targetScope ||
      target->get_parent() != targetScope->get_symbol_table() ||
      !targetScope->get_symbol_table()->exists(target)) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[private-symbol-identity]: source=%p "
            "target=%p scope=%p has no exact generated symbol identity\n",
            static_cast<void *>(source), static_cast<void *>(target),
            static_cast<void *>(targetScope));
    ROSE_ABORT();
  }

  VariableSymbolMap_t::const_iterator existing = mapping.find(source);
  if (existing != mapping.end()) {
    if (existing->second != target) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[private-symbol-identity]: source="
              "%p maps to distinct generated symbols=%p,%p\n",
              static_cast<void *>(source),
              static_cast<void *>(existing->second),
              static_cast<void *>(target));
      ROSE_ABORT();
    }
    return;
  }
  if (registerTarget) {
    if (!generatedTargets.insert(target).second) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[private-symbol-identity]: generated "
              "symbol=%p was allocated more than once\n",
              static_cast<void *>(target));
      ROSE_ABORT();
    }
  } else if (generatedTargets.count(target) != 1) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[private-symbol-identity]: alias "
            "source=%p targets unregistered generated symbol=%p\n",
            static_cast<void *>(source), static_cast<void *>(target));
    ROSE_ABORT();
  }
  mapping.insert(VariableSymbolMap_t::value_type(source, target));
}

//! Translate clauses with variable lists, such as private, firstprivate,
//! lastprivate, reduction, etc.
// bb1 is the affected code block by the clause.
// Command steps are: insert local declarations for the variables:(all)
//                    initialize the local declaration:(firstprivate, reduction)
//                    variable substitution for the variables:(all)
//                    save local copy back to its global one:(reduction,
//                    lastprivate)
//  Note that a variable could be both firstprivate and lastprivate
//  Parameters:
//      ompStmt: the OpenMP statement node with variable clauses
//      bb1: the translation-generated basic block to implement ompStmt
//      last_iter:
//        for a loop or a sections construct, the variable that the runtime sets
//        in the thread that runs the last iteration or section
//  This function is later extended to support OpenMP accelerator model. In this
//  model,
//     We have no concept of firstprivate or lastprivate
//     reduction is implemented using a two-level reduction algorithm
static void transOmpVariablesWithContext(
    SgStatement *ompStmt, SgBasicBlock *bb1,
    SgVariableDeclaration *last_iter /*= NULL*/,
    bool isAcceleratorModel /*= false*/,
    GpuOffloadLoweringContext *offload_ctx /*= NULL*/) {
  ROSE_ASSERT(ompStmt != NULL);
  ROSE_ASSERT(bb1 != NULL);
  SgOmpClauseBodyStatement *clause_stmt = isSgOmpClauseBodyStatement(ompStmt);
  ROSE_ASSERT(clause_stmt != NULL);

  // collect variables
  SgInitializedNamePtrList var_list = collectAllClauseVariables(clause_stmt);
  // Each variable once, in the order of the clauses
  std::unordered_set<SgInitializedName *> seen;
  var_list.erase(std::remove_if(var_list.begin(), var_list.end(),
                                [&seen](SgInitializedName *variable) {
                                  return !seen.insert(variable).second;
                                }),
                 var_list.end());
  VariableSymbolMap_t var_map;
  ASTtools::VarSymSet_t var_set;
  std::set<SgVariableSymbol *> generated_private_symbols;
  ExactOmpPrivateNameReservations private_name_reservations;

  vector<SgStatement *> front_stmt_list, end_stmt_list;
  // The structures for copies of arrays stand in front of these statements.
  SgStatement *last_structure = nullptr;

  for (size_t i = 0; i < var_list.size(); i++) {
    SgInitializedName *orig_var = var_list[i];
    ROSE_ASSERT(orig_var != NULL);
    // A task copies its firstprivate variables when it captures them.  Only a
    // value behind a pointer needs its own variable ahead of the task.
    if (isSgOmpTaskStatement(clause_stmt)) {
      const bool is_captured = isInClauseVariableList(
          orig_var, clause_stmt, V_SgOmpFirstprivateClause);
      const bool is_ahead = isAncestor(bb1, clause_stmt);
      if (is_ahead ? !is_captured || Outliner::capturedValueDepth(orig_var) == 0
                   : is_captured)
        continue;
    }
    string orig_name = orig_var->get_name().getString();
    SgVariableSymbol *active_symbol =
        isSgVariableSymbol(orig_var->get_symbol_from_symbol_table());
    ROSE_ASSERT(active_symbol != nullptr &&
                active_symbol->get_declaration() == orig_var);
    SgType *orig_type = orig_var->get_type();
    SgType *base_type = stripTypeAliases(orig_type);
    ROSE_ASSERT(base_type != nullptr && isSgTypeUnknown(base_type) == nullptr &&
                isSgTypeDefault(base_type) == nullptr);
    SgExpression *orig_var_exp = buildClauseVariableValue(active_symbol);

    VariantVector vvt(V_SgOmpPrivateClause);
    vvt.push_back(V_SgOmpReductionClause);
    vvt.push_back(V_SgOmpFirstprivateClause);

    vvt.push_back(V_SgOmpLastprivateClause);
    if (isSgOmpForStatement(clause_stmt))
      vvt.push_back(V_SgOmpLinearClause);

    // a local private copy
    SgVariableDeclaration *local_decl = NULL;
    SgOmpClause::omp_reduction_identifier_enum r_operator =
        SgOmpClause::e_omp_reduction_unknown;
    SgExpression *reduction_item =
        findReductionItem(orig_var, clause_stmt, r_operator);
    const bool isReductionVar = reduction_item != nullptr;
    std::vector<SgPntrArrRefExp *> subscripts;
    if (isReductionVar)
      findArrayPart(reduction_item, subscripts);
    ReducedElements elements;
    // A parameter that is declared as an array is a pointer.  One that refers
    // to an array isn't.
    const bool is_array_parameter =
        isSgArrayType(base_type) != nullptr &&
        isSgFunctionDefinition(orig_var->get_scope()) != nullptr;
    bool copies_elements = false;

    // step 1. Insert local declaration for private, firstprivate, lastprivate
    // and reduction Sara, 5/31/2013: if variable is in Function Scope ( a
    // parameter ) and array, we don't want a private copy, since the only thing
    // private is the pointer, not the pointed data We had a variable passed as
    // private that has to be used as shared We create a pointer to the variable
    // and replace all the occurrences of the variable by the pointer Example:
    // source code:
    // void outlining( int M[10][10] ) {
    //   #pragma omp task firstprivate( M )
    //   M[0][0] = 4;
    // }
    // outlined parameters struct
    // struct OUT__17__7038___data {
    //   int (*M)[10UL];
    // };
    // outlined function:
    // static void OUT__17__7038__(void *__out_argv) {
    //   int (**M)[10UL] = (int (**)[10UL])(&(((struct OUT__17__7038___data
    //   *)__out_argv) -> M));
    //   (*M)[0][0] = 4;
    // }
    if (isInClauseVariableList(orig_var, clause_stmt, vvt)) {
      SgType *effective_type = buildCopyType(orig_var_exp);
      if (isSgTypeUnknown(stripTypeAliases(effective_type)) != nullptr) {
        MLOG_ERROR_CXX("ompLowering")
            << "OpenMP clause variable '" << orig_name
            << "' has no exact semantic expression type";
        ROSE_ABORT();
      }

      const bool is_firstprivate =
          isInClauseVariableList(orig_var, clause_stmt,
                                 V_SgOmpFirstprivateClause) ||
          isInClauseVariableList(orig_var, clause_stmt, V_SgOmpLinearClause);
      const bool is_copyin =
          isInClauseVariableList(orig_var, clause_stmt, V_SgOmpCopyinClause);
      auto *array_type = isSgArrayType(stripTypeAliases(effective_type));

      if (is_copyin) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[copyin-variable]: variable '%s' "
                "is not one exact threadprivate object\n",
                orig_name.c_str());
        ROSE_ABORT();
      }

      if (!is_array_parameter || is_firstprivate || !subscripts.empty()) {
        // C/C++ function parameters declared as arrays decay to pointers. For
        // firstprivate, create a local pointer copy instead of rewriting uses
        // with an extra dereference, which can create invalid forms such as
        // *(*M) or *(*v2) after outlining.
        SgType *local_type = effective_type;
        if (is_array_parameter)
          local_type = buildPointerType(array_type->get_base_type());
        else if (array_type != nullptr)
          // The elements are assigned below.
          local_type = removeConstFromElements(local_type);
        string private_name = allocateExactOmpPrivateName(
            active_symbol, bb1, private_name_reservations);
        if (!subscripts.empty()) {
          local_decl =
              declareReducedPart(subscripts, orig_var_exp, private_name,
                                 local_type, bb1, front_stmt_list, elements);
        } else if (is_firstprivate && !is_array_parameter &&
                   !isAcceleratorModel && array_type != nullptr &&
                   hasCopiedElements(array_type)) {
          SgClassDeclaration *structure = Outliner::addCopyStructure(
              private_name, effective_type, nullptr, bb1);
          if (last_structure == nullptr)
            last_structure = structure;
          copies_elements = true;
          local_decl = declareArrayCopy(private_name, structure, orig_var_exp,
                                        bb1, front_stmt_list);
        } else {
          SgInitializer *init = NULL;
          // use copy constructor for firstprivate on C++ class object variables
          // For simplicity, we handle C and C++ scalar variables the same way
          //
          // But here is one exception: an array type firstprivate variable
          // should be initialized element-by-element
          // Liao, 4/12/2010
          if (is_firstprivate &&
              (array_type == nullptr || is_array_parameter)) {
            init = buildAssignInitializer(copyExpression(orig_var_exp),
                                          local_type);
          }
          local_decl =
              buildVariableDeclaration(private_name, local_type, init, bb1);
          front_stmt_list.push_back(local_decl);
        }
        // record the map from old to new symbol
        SgVariableSymbol *local_symbol = getFirstVarSym(local_decl);
        ROSE_ASSERT(local_symbol != NULL);
        requireExactOmpPrivateNamePublication(private_name_reservations,
                                              active_symbol, local_symbol, bb1);
        SgScopeStatement *local_symbol_scope = local_symbol->get_scope();
        if (local_symbol_scope == nullptr ||
            local_symbol->get_declaration() == nullptr ||
            local_symbol->get_declaration()->get_scope() !=
                local_symbol_scope) {
          fprintf(stderr,
                  "REX_OMP_LOWERING_INVARIANT[private-symbol-identity]: "
                  "generated symbol=%p has no exact declaration scope\n",
                  static_cast<void *>(local_symbol));
          ROSE_ABORT();
        }

        recordExactOmpPrivateSymbolMapping(var_map, active_symbol, local_symbol,
                                           local_symbol_scope,
                                           generated_private_symbols, true);
      } else {
        var_set.insert(active_symbol);
      }
    }
    // step 2. Initialize the local copy for array-type firstprivate variables
    if (isInClauseVariableList(orig_var, clause_stmt,
                               V_SgOmpFirstprivateClause) &&
        isSgArrayType(
            stripTypeAliasesAndReferences(orig_var_exp->get_type())) &&
        !is_array_parameter && !copies_elements) {
      SgInitializedName *leftArray = getFirstInitializedName(local_decl);
      SgBasicBlock *arrayAssign = generateArrayAssignmentStatements(
          leftArray->get_name().getString(), buildVarRefExp(leftArray),
          orig_name, copyExpression(orig_var_exp), bb1);
      front_stmt_list.push_back(arrayAssign);
    }
    if (isReductionVar) // create initial value assignment for the local
                        // reduction variable
    {
      if (subscripts.empty() && isSgArrayType(stripTypeAliasesAndReferences(
                                    orig_var_exp->get_type()))) {
        elements.type = findArrayElementType(orig_var_exp->get_type());
        SgType *index_type = findIndexType(orig_var_exp, bb1);
        elements.index_type = index_type;
        elements.original = [=] { return copyExpression(orig_var_exp); };
        elements.copy = [=] { return buildVarRefExp(local_decl); };
        elements.count = [=] {
          return buildElementCount(orig_var_exp, index_type);
        };
      }
      if (elements.type != nullptr) {
        front_stmt_list.push_back(buildElementLoop(
            {{orig_name, elements.copy()}}, elements.type, elements.count(),
            elements.index_type,
            [&](const std::vector<ExpressionBuilder> &element) {
              return buildInitialAssignment(r_operator, element[0](),
                                            elements.type, bb1);
            },
            bb1));
      } else {
        SgVarRefExp *local = buildVarRefExp(local_decl);
        front_stmt_list.push_back(
            buildInitialAssignment(r_operator, local, local->get_type(), bb1));
      }
    }

    SgVariableDeclaration *per_block_decl = NULL;
    if (isReductionVar && isAcceleratorModel) {
      ROSE_ASSERT(offload_ctx != NULL);
      ROSE_ASSERT(offload_ctx->num_blocks != nullptr);
      SgScopeStatement *scope_for_insertion =
          offload_ctx->num_blocks->get_scope();
      ROSE_ASSERT(scope_for_insertion != nullptr);
      SgVarRefExp *num_block_ref = buildVarRefExp(offload_ctx->num_blocks);
      SgType *size_type =
          SageInterface::requireTargetSizeType(scope_for_insertion);
      SgType *value_type = Rose::AST::referencedType(orig_type);
      SgExpression *multi_exp = buildMultiplyOp(
          num_block_ref, buildSizeOfOp(value_type, size_type), size_type);
      SgExprListExp *parameter_list = buildExprListExp(multi_exp);
      SgExpression *init_exp =
          buildCastExp(buildFunctionCallExp(
                           SgName("malloc"), buildPointerType(buildVoidType()),
                           parameter_list, scope_for_insertion),
                       buildPointerType(value_type));
      SgType *per_block_type = buildPointerType(value_type);
      per_block_decl = buildVariableDeclaration(
          "__reduction_buffer_" + orig_name, per_block_type,
          buildAssignInitializer(init_exp, per_block_type),
          scope_for_insertion);
      offload_ctx->reductions.push_back({per_block_decl, orig_var, r_operator});
    }

    // step 3. Save the value back for lastprivate and reduction
    if (isInClauseVariableList(orig_var, clause_stmt,
                               V_SgOmpLastprivateClause) ||
        (isSgOmpForStatement(clause_stmt) &&
         isInClauseVariableList(orig_var, clause_stmt, V_SgOmpLinearClause))) {
      end_stmt_list.push_back(
          buildOmpLastprivateCopyBack(orig_var, local_decl, last_iter, bb1));
    } else if (isReductionVar) {
      // two-level reduction is used for accelerator model
      if (isAcceleratorModel)
        insertInnerThreadBlockReduction(r_operator, end_stmt_list, bb1,
                                        orig_var, local_decl, per_block_decl,
                                        offload_ctx);
      else
        insertOmpReductionCopyBackStmts(r_operator, end_stmt_list, bb1,
                                        orig_var, local_decl, elements,
                                        ompStmt);
    }

    if (orig_var_exp != NULL) {
      SageInterface::discardAST(orig_var_exp);
    }

  } // end for (each variable)

  // step 4. Variable replacement for all original bb1
  replaceVariableReferences(bb1, var_map);
  for (SgNode *node : NodeQuery::querySubTree(bb1, V_SgVarRefExp)) {
    SgVarRefExp *reference = isSgVarRefExp(node);
    ROSE_ASSERT(reference != NULL);
    VariableSymbolMap_t::const_iterator stale =
        var_map.find(isSgVariableSymbol(reference->get_symbol()));
    if (stale != var_map.end()) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[private-reference-identity]: "
              "reference=%p retained source symbol=%p instead of exact "
              "generated symbol=%p\n",
              static_cast<void *>(reference),
              static_cast<void *>(reference->get_symbol()),
              static_cast<void *>(stale->second));
      ROSE_ABORT();
    }
  }
  replaceVariablesWithPointerDereference(
      bb1,
      var_set); // Variables that must be replaced by a pointer to the variable

  // We delay the insertion of declaration, initialization , and save-back
  // statements until variable replacement is done in order to avoid replacing
  // variables of these newly generated statements.
  if (last_structure != nullptr)
    insertStatementListAfter(last_structure, front_stmt_list);
  else
    prependStatementList(front_stmt_list, bb1);
  appendStatementList(end_stmt_list, bb1);
  // Liao 1/7/2010 , add assertion here, useful when generating outlined
  // functions by moving statements to a function body
  SgStatementPtrList &srcStmts = bb1->get_statements();
  for (SgStatementPtrList::iterator i = srcStmts.begin(); i != srcStmts.end();
       i++) {
    SgDeclarationStatement *declaration = isSgDeclarationStatement(*i);
    if (declaration != NULL)
      switch (declaration->variantT()) {
      case V_SgVariableDeclaration: {
        // Reset the scopes on any SgInitializedName objects.
        SgVariableDeclaration *varDecl = isSgVariableDeclaration(declaration);
        bool is_extern_decl =
            varDecl->get_declarationModifier().get_storageModifier().isExtern();
        SgInitializedNamePtrList &l = varDecl->get_variables();
        for (SgInitializedNamePtrList::iterator i = l.begin(); i != l.end();
             i++) {
          // This might be an issue for extern variable declaration that have a
          // scope in a separate namespace of a static class member defined
          // external to its class, etc. I don't want to worry about those cases
          // right now.
          if (!is_extern_decl && (*i)->get_scope() != bb1) {
            (*i)->set_scope(bb1);
          }
          ROSE_ASSERT((*i)->get_scope() == bb1);
        }
        break;
      }

      default:
        break;
      }

  } // end for
} // end void transOmpVariablesWithContext()

void transOmpVariables(SgStatement *ompStmt, SgBasicBlock *bb1,
                       SgVariableDeclaration *last_iter /*= NULL*/,
                       bool isAcceleratorModel /*= false*/) {
  transOmpVariablesWithContext(ompStmt, bb1, last_iter, isAcceleratorModel,
                               NULL);
}

// A master or masked construct:
//   if (__kmpc_masked(0, tid, filter)) {
//     ...
//     __kmpc_end_masked(0, tid);
//   }
void transOmpMaster(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  auto *target = isSgOmpBodyStatement(node);
  ROSE_ASSERT(target != NULL);
  const std::string name =
      isSgOmpMaskedStatement(target) != nullptr ? "masked" : "master";
  std::vector<SgExpression *> filter;
  if (name == "masked") {
    SgExpression *thread = getClauseExpression(target, V_SgOmpFilterClause);
    filter.push_back(thread != nullptr ? copyExpression(thread)
                                       : buildIntVal(0));
  }
  SgScopeStatement *scope = target->get_scope();
  ROSE_ASSERT(scope != NULL);
  bool isLast =
      isLastStatement(target); // check this now before any transformation

  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);
  target->set_body(nullptr);

  SgVariableDeclaration *global_tid = insertGlobalTid(target);
  SgIfStmt *if_stmt =
      buildIfStmt(buildThreadCall("__kmpc_" + name, buildIntType(), global_tid,
                                  scope, filter),
                  body, NULL);
  replaceStatement(target, if_stmt, true);
  SgBasicBlock *true_body = ensureBasicBlockAsTrueBodyOfIf(if_stmt);
  appendStatement(buildThreadCallStmt("__kmpc_end_" + name, global_tid, scope),
                  true_body);
  movePreprocessingInfo(target, if_stmt, PreprocessingInfo::before);
  if (isLast) // the preprocessing info after the last statement may be attached
              // to the inside of its parent scope
  {
    // move preprecessing info. from inside position to an after position
    movePreprocessingInfo(scope, if_stmt, PreprocessingInfo::inside,
                          PreprocessingInfo::after);
  }
  retireConsumedOmpDirective(target);
}

SgBasicBlock *replaceByRegion(SgOmpClauseBodyStatement *directive,
                              SgVariableDeclaration *is_last) {
  SgBasicBlock *region = ensureBasicBlockAsBodyOfOmpBodyStmt(directive);
  transOmpVariables(directive, region, is_last);
  directive->set_body(nullptr);
  region->set_parent(nullptr);
  replaceStatement(directive, region, true);
  retireConsumedOmpDirective(directive);
  return region;
}

// All threads run the region of a scope construct, with their own copies of the
// variables in its clauses, and then wait for each other.
void transOmpScope(SgNode *node) {
  auto *target = isSgOmpScopeStatement(node);
  ROSE_ASSERT(target != nullptr);
  SgScopeStatement *scope = target->get_scope();
  SgStatement *barrier = hasClause(target, V_SgOmpNowaitClause)
                             ? nullptr
                             : buildBarrierCall(canRegionBeCanceled(scope)
                                                    ? nullptr
                                                    : insertGlobalTid(target),
                                                scope);
  SgBasicBlock *region = replaceByRegion(target);
  if (barrier != nullptr)
    insertStatementAfter(region, barrier);
}

// The thread that ran the single region leaves the addresses of its copyprivate
// variables for the others:
//   void *list[2];
//   void **source = 0;
//   if (__kmpc_single(0, tid)) {
//     ...
//     __kmpc_end_single(0, tid);
//     list[0] = (void *)&a;
//     list[1] = (void *)&b;
//     source = (void **)list;
//   }
//   source = (void **)__kmpc_copyprivate_light(0, tid, source);
//   if (source != (void **)list) {
//     a = *((int *)source[0]);
//     b = *((int *)source[1]);
//   }
static void transOmpCopyprivate(SgOmpSingleStatement *target, SgIfStmt *if_stmt,
                                SgBasicBlock *true_body,
                                SgVariableDeclaration *global_tid) {
  const SgInitializedNamePtrList variables =
      collectClauseVariables(target, V_SgOmpCopyprivateClause);
  if (variables.empty())
    return;

  SgScopeStatement *scope = if_stmt->get_scope();
  SgType *address_type = buildPointerType(buildVoidType());
  SgType *list_type = buildPointerType(address_type);
  const std::string name =
      "copyprivate_" + StringUtility::numberToString(++gensym_counter);
  SgVariableDeclaration *list = buildVariableDeclaration(
      name, buildArrayType(address_type, buildIntVal(variables.size())),
      nullptr, scope);
  SgVariableDeclaration *source = buildVariableDeclaration(
      name + "_source", list_type,
      buildAssignInitializer(buildIntVal(0), list_type), scope);
  insertStatementBefore(if_stmt, list);
  insertStatementBefore(if_stmt, source);
  auto build_item = [&](SgVariableDeclaration *owner, size_t index) {
    return buildPntrArrRefExp(buildVarRefExp(owner), buildIntVal(index),
                              address_type);
  };
  auto build_list = [&]() {
    return buildCastExp(buildVarRefExp(list), list_type);
  };

  SgBasicBlock *copies = buildBasicBlock();
  SgExpression *published =
      canRegionBeCanceled(scope)
          ? buildFunctionCallExp("rex_omp_copyprivate", address_type,
                                 buildExprListExp(buildVarRefExp(source)),
                                 scope)
          : buildThreadCall("__kmpc_copyprivate_light", address_type,
                            global_tid, scope, {buildVarRefExp(source)});
  SgStatement *publish = buildAssignStatement(
      buildVarRefExp(source), buildCastExp(published, list_type));
  insertStatementAfter(if_stmt, publish);
  insertStatementAfter(
      publish, buildIfStmt(buildNotEqualOp(buildVarRefExp(source), build_list(),
                                           exactLogicalResultType()),
                           copies, nullptr));

  for (size_t index = 0; index < variables.size(); ++index) {
    auto *symbol =
        isSgVariableSymbol(variables[index]->get_symbol_from_symbol_table());
    SgExpression *value = buildClauseVariableValue(symbol);
    SgExpression *address = buildExactAddressOfOp(copyExpression(value));
    auto *pointer_type = isSgPointerType(address->get_type());
    ROSE_ASSERT(pointer_type != nullptr);
    SgType *type = pointer_type->get_base_type();
    SgExpression *original = buildPointerDerefExp(
        buildCastExp(build_item(source, index), pointer_type), type);
    appendStatement(buildAssignStatement(build_item(list, index),
                                         buildCastExp(address, address_type)),
                    true_body);
    if (isSgArrayType(stripTypeAliases(type))) {
      const std::string variable = symbol->get_name().getString();
      appendStatement(generateArrayAssignmentStatements(variable, value,
                                                        variable + "_source",
                                                        original, copies),
                      copies);
    } else {
      appendStatement(buildAssignStatement(value, original), copies);
    }
  }
  appendStatement(buildAssignStatement(buildVarRefExp(source), build_list()),
                  true_body);
}

void transOmpSingle(SgNode *node) {
  ROSE_ASSERT(node != NULL);
  SgOmpSingleStatement *target = isSgOmpSingleStatement(node);
  ROSE_ASSERT(target != NULL);
  SgScopeStatement *scope = target->get_scope();
  ROSE_ASSERT(scope != NULL);

  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);

  // target vs. if_stmt should not share a subtree of AST (the body)
  // We need to disconnect it from old statement (target)
  // Later replaceStement has the logic to move dangling directives. repeated
  // subtree will cause troubles.
  target->set_body(NULL);

  SgVariableDeclaration *global_tid = insertGlobalTid(target);
  SgIfStmt *if_stmt = buildIfStmt(
      buildThreadCall("__kmpc_single", buildBoolType(), global_tid, scope),
      body, NULL);

  replaceStatement(target, if_stmt, true);
  SgBasicBlock *true_body = ensureBasicBlockAsTrueBodyOfIf(if_stmt);
  transOmpVariables(target, true_body);

  insertStatementAfter(
      body, buildThreadCallStmt("__kmpc_end_single", global_tid, scope));

  // handle nowait
  if (!hasClause(target, V_SgOmpNowaitClause))
    insertStatementAfter(if_stmt, buildBarrierCall(global_tid, scope));
  transOmpCopyprivate(target, if_stmt, true_body, global_tid);
  retireConsumedOmpDirective(target);
}

// Whether a teams construct always has one team, whose threads have no limit
static bool hasOneTeam(SgOmpTeamsStatement *target) {
  SgExpression *teams = getClauseExpression(target, V_SgOmpNumTeamsClause);
  return teams != nullptr &&
         SageInterface::positiveIntegralConstant(teams) == 1 &&
         !hasClause(target, V_SgOmpIfClause) &&
         !hasClause(target, V_SgOmpThreadLimitClause);
}

// Run the only team, like the one of a target region on the host. The thread
// that reaches it already is such a team, except in an active parallel region:
// a barrier would wait for the threads of that one.
static void transOmpOneTeam(SgOmpTeamsStatement *target) {
  SgVariableDeclaration *global_tid = insertGlobalTid(target);
  SgStatement *body = target->get_body();
  target->set_body(nullptr);
  SgBasicBlock *region = buildBasicBlock(body);
  SgBasicBlock *block = buildBasicBlock();
  replaceStatement(target, block, true);
  SgVariableDeclaration *is_nested = buildVariableDeclaration(
      generateUniqueVariableName(block, "is_nested"), buildIntType(),
      buildAssignInitializer(
          buildFunctionCallExp(getKmpcRuntimeFunctionName("__kmpc_in_parallel"),
                               buildIntType(), buildExprListExp(buildIntVal(0)),
                               block),
          buildIntType()),
      block);
  appendStatement(is_nested, block);
  auto append_call = [&](const char *name) {
    appendStatement(buildIfStmt(buildVarRefExp(is_nested),
                                buildThreadCallStmt(name, global_tid, block),
                                nullptr),
                    block);
  };
  append_call("__kmpc_serialized_parallel");
  appendStatement(region, block);
  transOmpVariables(target, region);
  append_call("__kmpc_end_serialized_parallel");
  retireConsumedOmpDirective(target);
}

//! Build a non-reduction variable clause for a given OpenMP directive. It
//! directly returns the clause if the clause already exists
SgOmpVariablesClause *
buildOmpVariableClause(SgOmpClauseBodyStatement *clause_stmt,
                       const VariantT &vt) {
  SgOmpVariablesClause *result = NULL;
  ROSE_ASSERT(clause_stmt != NULL);
  ROSE_ASSERT(vt != V_SgOmpReductionClause);
  Rose_STL_Container<SgOmpClause *> clauses = getClause(clause_stmt, vt);

  if (clauses.size() == 0) {
    switch (vt) {
    case V_SgOmpCopyinClause:
      result = new SgOmpCopyinClause(buildExprListExp());
      break;
    case V_SgOmpCopyprivateClause:
      result = new SgOmpCopyprivateClause(buildExprListExp());
      break;
    case V_SgOmpFirstprivateClause:
      result = new SgOmpFirstprivateClause(buildExprListExp());
      break;
    case V_SgOmpLastprivateClause:
      result = new SgOmpLastprivateClause(
          buildExprListExp(),
          SgOmpClause::e_omp_lastprivate_modifier_unspecified);
      break;
    case V_SgOmpPrivateClause:
      result = new SgOmpPrivateClause(buildExprListExp());
      break;
    case V_SgOmpSharedClause:
      result = new SgOmpSharedClause(buildExprListExp());
      break;
    case V_SgOmpReductionClause:
    default:
      cerr << "Unacceptable clause type in "
              "OmpSupport::buildOmpVariableClause(): "
           << vt << endl;
      ROSE_ABORT();
    }
  } else {
    result = isSgOmpVariablesClause(clauses[0]);
  }
  ROSE_ASSERT(result != NULL);
  ROSE_ASSERT(result->get_variables() != NULL);
  if (clauses.empty()) {
    result->get_variables()->set_parent(result);
  } else if (result->get_variables()->get_parent() != result) {
    std::cerr << "REX_OMP_AST_INVARIANT[clause-variables]: existing "
              << result->class_name() << " does not own its variable list\n";
    ROSE_ABORT();
  }
  setOneSourcePositionForTransformation(result);

  addGeneratedOmpClause(clause_stmt, result);

  return result;
}

//! Remove one or more clauses of type vt
int removeClause(SgStatement *clause_stmt, const VariantT &vt) {
  ROSE_ASSERT(clause_stmt != NULL);
  ROSE_ASSERT(isSgOmpClauseBodyStatement(clause_stmt) ||
              isSgOmpClauseStatement(clause_stmt));
  const std::vector<SgOmpClause *> matching_clauses =
      getClause(clause_stmt, vt);
  for (SgOmpClause *clause : matching_clauses)
    removeOmpClause(clause_stmt, clause);
  return matching_clauses.size();
}

//! Add a variable into a non-reduction clause of an OpenMP statement, create
//! the clause transparently if it does not exist
void addClauseVariable(SgInitializedName *var,
                       SgOmpClauseBodyStatement *clause_stmt,
                       const VariantT &vt) {
  ROSE_ASSERT(var != NULL);
  ROSE_ASSERT(clause_stmt != NULL);
  ROSE_ASSERT(vt != V_SgOmpReductionClause);
  Rose_STL_Container<SgOmpClause *> clauses = getClause(clause_stmt, vt);
  SgOmpVariablesClause *target_clause = NULL;
  // create the clause if it does not exist
  if (clauses.size() == 0) {
    target_clause = buildOmpVariableClause(clause_stmt, vt);
  } else {
    target_clause = isSgOmpVariablesClause(clauses[0]);
  }
  ROSE_ASSERT(target_clause != NULL);

  // Insert only if the variable is not in the list
  if (!isInClauseVariableList(var, clause_stmt, vt)) {
    SgExprListExp *variables = target_clause->get_variables();
    ROSE_ASSERT(variables != NULL);
    SgVarRefExp *reference = buildVarRefExp(var);
    ROSE_ASSERT(reference != NULL);
    variables->get_expressions().push_back(reference);
    reference->set_parent(variables);
  }
}

// Whether a directive applies to the loops below it, which can also come from a
// directive inside it.
static bool hasAssociatedLoops(const SgNode *directive) {
  switch (directive->variantT()) {
  case V_SgOmpDistributeStatement:
  case V_SgOmpDistributeParallelForStatement:
  case V_SgOmpForStatement:
  case V_SgOmpLoopStatement:
  case V_SgOmpSimdStatement:
  case V_SgOmpTaskloopStatement:
  case V_SgOmpTargetParallelForStatement:
  case V_SgOmpTargetTeamsDistributeStatement:
  case V_SgOmpTargetTeamsDistributeParallelForStatement:
  case V_SgOmpTileStatement:
  case V_SgOmpUnrollStatement:
    return true;
  default:
    return false;
  }
}

// The expressions that replace the loop use the type of the index.
static void resolveIndexType(SgForStatement *loop) {
  for (SgStatement *statement : loop->get_init_stmt())
    if (auto *declaration = isSgVariableDeclaration(statement))
      for (SgInitializedName *index : declaration->get_variables())
        if (SgType *type = resolveDeducedType(index->get_type());
            type != index->get_type()) {
          index->set_type(type);
          declaration->set_isModified(true);
        }
}

// OpenMP describes more loops than a canonical loop of the AST: the index can
// be on either side of the test, and a loop that counts by one can end with
// `!=`.
void normalizeAssociatedLoops(SgSourceFile *file) {
  for (SgOmpBodyStatement *directive :
       SageInterface::querySubTree<SgOmpBodyStatement>(file,
                                                       V_SgOmpBodyStatement)) {
    if (!hasAssociatedLoops(directive))
      continue;
    SgStatement *body = directive->get_body();
    size_t depth = 1;
    if (auto *clause_directive = isSgOmpClauseBodyStatement(directive))
      depth = countAssociatedLoops(clause_directive);
    if (auto *tile = isSgOmpTileStatement(directive))
      depth = requireTileSizes(tile).size();
    // Only a loop that stays the same loop can keep its pragmas.
    auto *worksharing = isSgOmpForStatement(directive);
    const bool keeps_attributes =
        worksharing != nullptr &&
        (depth == 1 || !hasClause(worksharing, V_SgOmpCollapseClause));
    while (depth > 0 && body != nullptr) {
      if (auto *block = isSgBasicBlock(body)) {
        const SgStatementPtrList &statements = block->get_statements();
        body = statements.size() == 1 ? statements.front() : nullptr;
      } else if (auto *loop = isSgForStatement(body)) {
        resolveIndexType(loop);
        SageInterface::normalizeAssociatedForLoopTest(loop);
        body = loop->get_loop_body();
        --depth;
      } else if (auto *attributed = isSgAttributedStatement(body)) {
        body = attributed->get_statement();
        if (isSgForStatement(body) != nullptr && !keeps_attributes)
          deleteAST(takeLoopAttributes(isSgForStatement(body)));
      } else {
        break;
      }
    }
  }
}

// The analysis needs the loops that a directive gets from a directive inside
// it. A partially unrolled loop is a loop over blocks of iterations then, and
// the compiler can unroll the loop in the block. An unroll directive that no
// directive uses is lowered later.
void transformAssociatedLoops(SgSourceFile *file) {
  const std::vector<SgOmpBodyStatement *> directives =
      SageInterface::querySubTree<SgOmpBodyStatement>(file,
                                                      V_SgOmpBodyStatement);
  // The inner directives come first.
  for (auto it = directives.rbegin(); it != directives.rend(); ++it) {
    SgOmpBodyStatement *directive = *it;
    auto *tile = isSgOmpTileStatement(directive);
    auto *unroll = isSgOmpUnrollStatement(directive);
    if (tile == nullptr &&
        (unroll == nullptr || !hasAssociatedLoops(unroll->get_parent())))
      continue;
    if (unroll != nullptr && hasClause(unroll, V_SgOmpPartialClause) &&
        leavesLoop(unroll)) {
      replaceOmpDirectiveWithBody(unroll, "transformed-loop-owner");
      continue;
    }
    SgForStatement *loop = requireExactAssociatedForLoop(
        directive, directive->get_body(),
        AssociatedLoopPathContract::LoopTransformation, "transformed-loop");
    std::vector<size_t> sizes;
    if (tile != nullptr)
      sizes = requireTileSizes(tile);
    else if (hasClause(unroll, V_SgOmpPartialClause))
      sizes.push_back(requireUnrollFactor(unroll, loop));
    else
      failUnsupportedClause(
          unroll, "a loop of an unroll directive without a partial clause");
    // Nothing can be between a directive and its loops, or between the parts of
    // a combined directive.
    SgStatement *owner = directive;
    bool has_private_indices = false;
    while (auto *user = isSgOmpBodyStatement(owner->get_parent())) {
      if (!hasAssociatedLoops(user) && !user->get_source_form_is_combined())
        break;
      if (isSgOmpTileStatement(user) == nullptr &&
          isSgOmpUnrollStatement(user) == nullptr)
        has_private_indices = true;
      owner = user;
    }
    if (isSgBasicBlock(owner->get_parent()) == nullptr)
      replaceByBlock(owner);
    const auto plan = SageInterface::requireCheckedLoopTilingPlan(
        loop, sizes, "omp-tile", SageInterface::LoopInvariance::guaranteed);
    // Loops without iterations set their indices, too.
    if (!has_private_indices) {
      for (const auto &nested : plan.loops())
        if (auto *start =
                isSgExprStatement(nested.loop().get_init_stmt().front()))
          insertStatementBefore(owner, copyStatement(start));
    }
    SageInterface::tileLoopNest(plan, owner);
    replaceOmpDirectiveWithBody(directive, "transformed-loop-owner");
  }
}

// A lastprivate clause for the index of a loop asks for the value that the
// index has after the loop.  The loop gets an index of its own, and each
// iteration computes that value:
//   for (int index = 0; index < n; index++) {
//     ...
//     i = index;
//     i++;
//   }
static void separateLastprivateIndices(SgOmpClauseBodyStatement *directive) {
  const SgInitializedNamePtrList variables =
      collectClauseVariables(directive, V_SgOmpLastprivateClause);
  if (variables.empty())
    return;
  std::vector<SgForStatement *> loops{isSgForStatement(
      requireExactAssociatedLoop(directive, directive->get_body(),
                                 isSgOmpForStatement(directive) != nullptr
                                     ? AssociatedLoopPathContract::Worksharing
                                     : AssociatedLoopPathContract::Target,
                                 "lastprivate-associated-loop"))};
  ROSE_ASSERT(loops.front() != nullptr);
  if (hasClause(directive, V_SgOmpCollapseClause)) {
    const std::vector<size_t> tiles(requireExactCollapseFactor(directive), 1);
    const auto plan = SageInterface::requireCheckedLoopTilingPlan(
        loops.front(), tiles, "omp-lastprivate-index",
        SageInterface::LoopInvariance::guaranteed);
    loops.clear();
    for (const auto &nested : plan.loops())
      loops.push_back(&nested.loop());
  }
  for (SgForStatement *loop : loops) {
    SgInitializedName *variable = getLoopIndexVariable(loop);
    if (std::find(variables.begin(), variables.end(), variable) ==
        variables.end())
      continue;
    SgStatement *head = loop->get_init_stmt().front();
    ROSE_ASSERT(isSgExprStatement(head) != nullptr);
    auto *assignment = isSgAssignOp(isSgExprStatement(head)->get_expression());
    ROSE_ASSERT(assignment != nullptr);
    auto *symbol = isSgVariableSymbol(variable->get_symbol_from_symbol_table());
    SgType *type = Rose::AST::referencedType(variable->get_type());
    SgExpression *increment = copyExpression(loop->get_increment());
    SgVariableDeclaration *index = buildVariableDeclaration(
        "__" + variable->get_name().getString() + "_index_" +
            std::to_string(++gensym_counter),
        type,
        buildAssignInitializer(copyExpression(assignment->get_rhs_operand()),
                               type),
        loop);
    replaceStatement(head, index);
    replaceVariableReferences(loop, symbol, getFirstVarSym(index));
    appendToIterations(loops.back(), [&](SgBasicBlock *) {
      return buildBasicBlock(
          buildAssignStatement(buildVarRefExp(symbol), buildVarRefExp(index)),
          buildExprStatement(copyExpression(increment)));
    });
    SageInterface::discardAST(increment);
  }
}

// Patch up private variables for a single OpenMP For loop
void patchUpPrivateVariables(SgStatement *omp_loop) {
  ROSE_ASSERT(hasAssociatedLoops(omp_loop));
  // The indices are private in the region of the team around the loop, so that
  // outlining does not make them shared parameters. An orphaned loop is in
  // none.
  SgOmpClauseBodyStatement *directive = isSgOmpClauseBodyStatement(omp_loop);
  std::vector<SgOmpClauseBodyStatement *> owners;
  separateLastprivateIndices(directive);
  SgOmpClauseBodyStatement *region = nullptr;
  if (isSgOmpForStatement(omp_loop))
    region = getEnclosingNode<SgOmpParallelStatement>(omp_loop);
  else if (isSgOmpDistributeStatement(omp_loop) ||
           isSgOmpDistributeParallelForStatement(omp_loop))
    region = getEnclosingNode<SgOmpTeamsStatement>(omp_loop);
  if (region != nullptr)
    owners.push_back(region);
  // The threads of the team run this loop, too.
  if (region == nullptr || isSgOmpDistributeParallelForStatement(omp_loop))
    owners.push_back(directive);

  // The program needs the value that these clauses give to the index of an
  // inner loop.
  VariantVector results(V_SgOmpLastprivateClause);
  results.push_back(V_SgOmpReductionClause);
  results.push_back(V_SgOmpLinearClause);

  SgScopeStatement *directive_scope = directive->get_scope();
  ROSE_ASSERT(directive_scope != NULL);
  for (SgNode *loop :
       NodeQuery::querySubTree(directive->get_body(), V_SgForStatement)) {
    SgInitializedName *index = getLoopIndexVariable(loop);
    ROSE_ASSERT(index != NULL);
    ROSE_ASSERT(isSgVariableSymbol(index->get_symbol_from_symbol_table()));
    SgScopeStatement *scope = index->get_scope();
    if ((scope == directive_scope || isAncestor(scope, directive_scope)) &&
        !isInClauseVariableList(index, directive, results))
      for (SgOmpClauseBodyStatement *owner : owners)
        addClauseVariable(index, owner, V_SgOmpPrivateClause);
  }
}

/*
 * Winnie, Handle collapse clause before openmp and openmp accelerator
 * add new variables inserted by SageInterface::loopCollasping() into mapin
 * clause
 *
 * This function passes target for loop of collpase clause and the collapse
 * factor to the function SageInterface::loopCollapse. After return from
 * SageInterface::loopCollapse, this function will insert new
 * variables(generated by loopCollapse()) into map to or map tofrom clause, if
 * the collapse clause comes with target directive.
 *
 */
void transOmpCollapse(SgStatement *node) {

  SgOmpClauseBodyStatement *target = isSgOmpClauseBodyStatement(node);
  ROSE_ASSERT(target != NULL);
  SgStatement *body = target->get_body();
  ROSE_ASSERT(body != NULL);
  SgStatement *associated_loop = requireExactAssociatedLoop(
      target, body, AssociatedLoopPathContract::Worksharing,
      "collapse-associated-loop");
  const size_t collapse_factor = requireExactCollapseFactor(target);
  if (getScope(associated_loop) == nullptr ||
      getScope(associated_loop)->get_parent() == nullptr ||
      getScope(associated_loop)->get_parent()->get_parent() == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-owner]: associated loop has "
            "no exact enclosing mutation scope\n");
    ROSE_ABORT();
  }
  SgExprListExp *new_var_list = nullptr;
  if (SgForStatement *for_loop = isSgForStatement(associated_loop)) {
    (void)requireExactCollapsePreflight(target, for_loop);
    new_var_list =
        SageInterface::loopCollapsing(for_loop, collapse_factor, target);
  } else {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-associated-loop]: loop=%p "
            "kind=%s is not a supported canonical loop\n",
            static_cast<void *>(associated_loop),
            associated_loop->sage_class_name());
    ROSE_ABORT();
  }
  if (collapse_factor > 1 && new_var_list == nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[collapse-commit]: checked collapse "
            "did not produce its exact generated-variable list\n");
    ROSE_ABORT();
  }
  SgStatement *collapsed_loop = requireExactAssociatedLoop(
      target, target->get_body(), AssociatedLoopPathContract::Worksharing,
      "collapse-associated-loop-postcommit");
  if (SgForStatement *collapsed_for = isSgForStatement(collapsed_loop)) {
    (void)SageInterface::requireCheckedCanonicalLoopPlan(
        collapsed_for, "omp-collapse-postcommit",
        SageInterface::LoopInvariance::guaranteed);
  } else {
    ROSE_ABORT();
  }

  // remove the collapse clause
  removeClause(node, V_SgOmpCollapseClause);
  // we need to insert the loop index variable of the collapsed loop into the
  // private() clause
  patchUpPrivateVariables(node);

  /*
   *Winnie, we need to add the new variables into the map in list, if there is a
   *SgOmpTargetStatement
   */
  /*For OmpTarget, we need to create SgOmpMapClause if there is no such clause
   * in the original code. target_stmt, #pragma omp target or, #pragma omp
   * parallel, when is not OmpTarget inside this if condition, ompacc=false
   * means there is no map clause, we need to create one outside this if
   * condition, ompacc=false means, no need to add new variables in the map in
   * clause
   *   TODO: adding the variables into the map() clause is not sufficient.
   *         we have to move the corresponding variable declarations to be in
   * front of the directive containing map().
   */
  SgOmpClauseBodyStatement *target_stmt = nullptr;
  for (SgNode *ancestor = node; ancestor != nullptr;
       ancestor = ancestor->get_parent()) {
    switch (ancestor->variantT()) {
    case V_SgOmpTargetStatement:
    case V_SgOmpTargetParallelStatement:
    case V_SgOmpTargetParallelForStatement:
    case V_SgOmpTargetTeamsStatement:
    case V_SgOmpTargetTeamsDistributeStatement:
    case V_SgOmpTargetTeamsDistributeParallelForStatement:
      target_stmt = isSgOmpClauseBodyStatement(ancestor);
      break;
    default:
      continue;
    }
    break;
  }
  if (target_stmt != nullptr) {
    if (new_var_list == nullptr || new_var_list->get_expressions().empty()) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[collapse-target-capture]: target=%p "
              "generated=%p has no exact host-to-device capture payload\n",
              static_cast<void *>(target_stmt),
              static_cast<void *>(new_var_list));
      ROSE_ABORT();
    }

    // Collapse setup values are immutable host-computed inputs. Give them one
    // dedicated typed `map(to:)` surface instead of appending them to an
    // arbitrary source clause whose operator and source-spelling cache belong
    // to different items.
    SgExprListExp *generated_variables = buildExprListExp();
    SgOmpMapClause *map_to =
        new SgOmpMapClause(generated_variables, SgOmpClause::e_omp_map_to);
    generated_variables->set_parent(map_to);
    setOneSourcePositionForTransformation(map_to);
    addGeneratedOmpClause(target_stmt, map_to);
    if (map_to->get_parent() != target_stmt->get_clause_list() ||
        map_to->get_variables() != generated_variables ||
        generated_variables->get_parent() != map_to ||
        map_to->get_operation() != SgOmpClause::e_omp_map_to) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[collapse-target-capture]: target=%p "
              "rejected its exact generated map(to:) clause\n",
              static_cast<void *>(target_stmt));
      ROSE_ABORT();
    }

    for (SgExpression *generated : new_var_list->get_expressions()) {
      SgVarRefExp *generated_reference = isSgVarRefExp(generated);
      SgVariableSymbol *generated_symbol =
          generated_reference != nullptr ? generated_reference->get_symbol()
                                         : nullptr;
      if (generated_symbol == nullptr ||
          generated_symbol->get_declaration() == nullptr) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[collapse-target-capture]: "
                "generated expression=%p is not one exact typed variable "
                "reference\n",
                static_cast<void *>(generated));
        ROSE_ABORT();
      }
      SgExpression *locator = buildVarRefExp(generated_symbol);
      SgOmpMapItem *item = new SgOmpMapItem(locator);
      locator->set_parent(item);
      setOneSourcePositionForTransformation(item);
      generated_variables->append_expression(item);
      if (item->get_parent() != generated_variables ||
          item->get_expression() != locator || locator->get_parent() != item) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[collapse-target-capture]: "
                "generated variable '%s' was not published as one exact "
                "typed map item\n",
                generated_symbol->get_name().getString().c_str());
        ROSE_ABORT();
      }
    }
  }
  if (new_var_list != nullptr)
    SageInterface::discardAST(new_var_list);
}

bool hasAuxiliaryOwner(const SgNode *directive) {
  for (const SgNode *node = directive; node != nullptr;
       node = node->get_parent()) {
    if (!isSgAuxiliaryDeclarationList(node))
      continue;
    // The source writes the function of a lambda as a part of the lambda.
    const auto *closure = isSgClassDefinition(node->get_parent());
    if (closure == nullptr || closure->get_declaration()->get_class_type() !=
                                  SgClassDeclaration::e_lambda_closure)
      return true;
    while (!isSgLambdaExp(node))
      node = node->get_parent();
  }
  return false;
}

// What a clause asks for, if it changes what the program computes and lowering
// does not implement it.
static const char *unsupportedClause(SgOmpClause *clause) {
  if (isSgOmpDetachClause(clause))
    return "a detach clause";
  if (isSgOmpInReductionClause(clause))
    return "an in_reduction clause";
  if (auto *allocator = isSgOmpAllocatorClause(clause);
      allocator != nullptr &&
      allocator->get_modifier() ==
          SgOmpClause::e_omp_allocator_user_defined_modifier)
    return "an allocator of the program";
  if (auto *align = isSgOmpAlignClause(clause);
      align != nullptr &&
      !SageInterface::positiveIntegralConstant(align->get_expression()))
    return "an alignment without a known value";
  if (isSgOmpExtImplementationDefinedRequirementClause(clause))
    return "an implementation-defined requirement";
  if (auto *lastprivate = isSgOmpLastprivateClause(clause)) {
    if (lastprivate->get_modifier() ==
        SgOmpClause::e_omp_lastprivate_conditional)
      return "a conditional lastprivate clause";
  } else if (auto *reduction = isSgOmpReductionClause(clause)) {
    if (reduction->get_modifier() == SgOmpClause::e_omp_reduction_inscan)
      return "a reduction clause for scans";
    if (reduction->get_modifier() == SgOmpClause::e_omp_reduction_task)
      return "a reduction clause for tasks";
    for (SgExpression *item : reduction->get_variables()->get_expressions()) {
      std::vector<SgPntrArrRefExp *> subscripts;
      SgVarRefExp *variable = findArrayPart(item, subscripts);
      if (variable == nullptr)
        return "a reduction of a member";
      for (size_t i = 1; i < subscripts.size(); ++i) {
        SgExpression *array = subscripts[i]->get_lhs_operand();
        while (auto *cast = isSgCastExp(array))
          array = cast->get_operand();
        if (!isSgArrayType(stripTypeAliasesAndReferences(array->get_type())))
          return "a reduction through several pointers";
      }
    }
  } else if (auto *device = isSgOmpDeviceClause(clause)) {
    if (device->get_modifier() == SgOmpClause::e_omp_device_modifier_ancestor)
      return "a device clause for the ancestor device";
  } else if (auto *depend = isSgOmpDependClause(clause)) {
    if (!depend->get_iterator_definitions().empty())
      return "a depend clause with an iterator";
    if (depend->get_dependence_type() == SgOmpClause::e_omp_depend_depobj)
      return "a depend clause with a depend object";
  }
  return nullptr;
}

static bool hasVariableBounds(const SgInitializedName *variable) {
  for (auto *array =
           isSgArrayType(stripTypeAliasesAndReferences(variable->get_type()));
       array != nullptr;
       array =
           isSgArrayType(stripTypeAliasesAndReferences(array->get_base_type())))
    if (array->get_is_variable_length_array())
      return true;
  return false;
}

// The same for a clause of a target region
static const char *unsupportedKernelClause(SgOmpClause *clause) {
  if (isSgOmpLinearClause(clause) != nullptr)
    return "a linear clause in a target region";
  if (auto *condition = isSgOmpIfClause(clause);
      condition != nullptr &&
      condition->get_modifier() == SgOmpClause::e_omp_if_teams)
    return "an if clause for teams in a target region";
  if (auto *allocator = isSgOmpAllocatorClause(clause);
      allocator != nullptr &&
      (allocator->get_modifier() ==
           SgOmpClause::e_omp_allocator_pteam_mem_alloc ||
       allocator->get_modifier() ==
           SgOmpClause::e_omp_allocator_cgroup_mem_alloc))
    return "memory of a team in a target region";
  if (isSgOmpPrivateClause(clause) != nullptr ||
      isSgOmpFirstprivateClause(clause) != nullptr ||
      isSgOmpLastprivateClause(clause) != nullptr)
    for (SgExpression *item :
         isSgOmpVariablesClause(clause)->get_variables()->get_expressions())
      if (auto *reference = isSgVarRefExp(item))
        if (hasVariableBounds(reference->get_symbol()->get_declaration()))
          return "a private copy of an array with variable bounds in a target "
                 "region";
  auto *reduction = isSgOmpReductionClause(clause);
  if (reduction == nullptr)
    return nullptr;
  for (SgExpression *item : reduction->get_variables()->get_expressions()) {
    SgVarRefExp *reference = isSgVarRefExp(item);
    if (reference == nullptr ||
        blockReductionType(reference->get_type()) == nullptr)
      return "a reduction of this type in a target region";
  }
  return reduction->get_identifier() ==
                 SgOmpClause::e_omp_reduction_user_defined_identifier
             ? "a user-defined reduction in a target region"
             : nullptr;
}

// What lowering does not implement about a directive in a target region
static const char *unsupportedInKernel(SgOmpExecStatement *directive) {
  SgOmpExecStatement *region = getEnclosingNode<SgOmpExecStatement>(directive);
  SgOmpExecStatement *kernel = region;
  while (kernel != nullptr && (leafConstructs(kernel) & kTarget) == 0)
    kernel = getEnclosingNode<SgOmpExecStatement>(kernel);
  if (kernel == nullptr)
    return nullptr;

  const unsigned constructs = leafConstructs(kernel);
  const bool is_in_parallel_region = region == kernel &&
                                     (constructs & kParallel) != 0 &&
                                     (constructs & kFor) == 0;
  switch (directive->variantT()) {
  case V_SgOmpLoopStatement:
  case V_SgOmpSimdStatement:
    return hasClause(directive, V_SgOmpLinearClause)
               ? "a linear clause in a target region"
               : nullptr;
  case V_SgOmpTileStatement:
  case V_SgOmpUnrollStatement:
    return nullptr;
  case V_SgOmpAtomicStatement:
    return isSupportedKernelAtomic(isSgOmpAtomicStatement(directive))
               ? nullptr
               : "this atomic operation in a target region";
  case V_SgOmpBarrierStatement:
    if (is_in_parallel_region)
      return nullptr;
    break;
  case V_SgOmpForStatement:
    if (is_in_parallel_region) {
      for (VariantT kind : {V_SgOmpReductionClause, V_SgOmpLastprivateClause,
                            V_SgOmpLinearClause})
        if (hasClause(directive, kind))
          return "a result of a loop that is a part of a target region";
      return nullptr;
    }
    break;
  default:
    break;
  }
  return "an OpenMP construct in this place of a target region";
}

// The target region that a node is in
static SgStatement *findTargetRegion(SgNode *node) {
  if (getEnclosingNode<SgOmpClause>(node) != nullptr)
    return nullptr;
  SgStatement *directive = getEnclosingNode<SgOmpExecStatement>(node);
  while (directive != nullptr && (leafConstructs(directive) & kTarget) == 0)
    directive = getEnclosingNode<SgOmpExecStatement>(directive);
  return directive != nullptr && directive->isOutputInCodeGeneration()
             ? directive
             : nullptr;
}

// The function that an expression calls if the program defines it
static SgFunctionDeclaration *findProgramFunction(SgNode *expression) {
  SgFunctionDeclaration *function = nullptr;
  if (auto *reference = isSgFunctionRefExp(expression))
    function = reference->get_symbol()->get_declaration();
  else if (auto *member = isSgMemberFunctionRefExp(expression))
    function = member->get_symbol()->get_declaration();
  else if (auto *constructor = isSgConstructorInitializer(expression))
    function = constructor->get_declaration();
  if (auto *instantiation = isSgTemplateInstantiationFunctionDecl(function))
    function = instantiation->get_templateDeclaration();
  else if (auto *member = isSgTemplateInstantiationMemberFunctionDecl(function))
    function = member->get_templateDeclaration();
  auto *definition =
      function != nullptr
          ? isSgFunctionDeclaration(function->get_definingDeclaration())
          : nullptr;
  return definition != nullptr && !definition->isCompilerGenerated() &&
                 !insideSystemHeader(definition)
             ? definition
             : nullptr;
}

// Refuse the code in target regions that the device file cannot have. It has
// the definitions of kernels, but not of other functions. The libraries of the
// device have the functions of system headers.
static void requireDeviceCode(SgStatement *target) {
  auto refuse = [](SgNode *node, const std::string &code) {
    if (SgStatement *directive = findTargetRegion(node))
      failUnsupportedClause(directive, (code + " in a target region").c_str());
  };
  for (SgNode *node : NodeQuery::querySubTree(target, V_SgExpression)) {
    if (SgFunctionDeclaration *function = findProgramFunction(node))
      refuse(node,
             "a call of the function " + function->get_name().getString());
    else if (isSgThisExp(node) != nullptr)
      refuse(node, "a use of the object of a member function");
    else if (auto *use = isSgVarRefExp(node);
             use != nullptr && use->get_symbol()
                                       ->get_declaration()
                                       ->get_structured_binding_kind() !=
                                   SgInitializedName::e_not_structured_binding)
      refuse(node, "a structured binding");
  }
  for (SgNode *node : NodeQuery::querySubTree(target, V_SgInitializedName)) {
    if (hasVariableBounds(isSgInitializedName(node)))
      refuse(node, "an array with variable bounds that is declared");
    if (isSgInitializedName(node)->get_structured_binding_pattern() != nullptr)
      refuse(node, "a structured binding");
  }
  SgFunctionDeclaration *function = getEnclosingFunctionDeclaration(target);
  if (isSgTemplateFunctionDeclaration(function) != nullptr ||
      isSgTemplateMemberFunctionDeclaration(function) != nullptr)
    failUnsupportedClause(target, "a target region in a template");
}

// Checked before anything is lowered, while the directives still have their
// source positions.
static void requireLowerableClauses(const OpenMPNodes &openmp) {
  for (SgNode *node : openmp.directives)
    if ((leafConstructs(node) & kTarget) != 0 &&
        isSgStatement(node)->isOutputInCodeGeneration())
      requireDeviceCode(isSgStatement(node));
  for (SgOmpClause *clause : openmp.clauses) {
    SgStatement *directive = getEnclosingStatement(clause);
    const char *unsupported = unsupportedClause(clause);
    if (unsupported == nullptr && ((leafConstructs(directive) & kTarget) != 0 ||
                                   findTargetRegion(directive) != nullptr))
      unsupported = unsupportedKernelClause(clause);
    if (unsupported != nullptr && directive->isOutputInCodeGeneration())
      failUnsupportedClause(directive, unsupported);
  }
  for (SgNode *node : openmp.directives) {
    SgOmpExecStatement *directive = isSgOmpExecStatement(node);
    if (directive == nullptr || !directive->isOutputInCodeGeneration())
      continue;
    const char *unsupported = unsupportedInKernel(directive);
    if (unsupported == nullptr)
      unsupported = unsupportedCancellation(directive);
    if (unsupported != nullptr)
      failUnsupportedClause(directive, unsupported);
  }
}

// The directives that are in no other directive. The recorded OpenMP parent of
// a directive must be its nearest structural OpenMP ancestor in the function.
static Rose_STL_Container<SgNode *>
findOutermostDirectives(const std::vector<SgNode *> &directives) {
  const std::unordered_set<SgNode *> visible(directives.begin(),
                                             directives.end());
  Rose_STL_Container<SgNode *> outermost;
  for (SgNode *node : directives) {
    SgOmpExecStatement *directive = isSgOmpExecStatement(node);
    if (directive == nullptr) {
      outermost.push_back(node);
      continue;
    }
    SgNode *ancestor = directive->get_parent();
    while (ancestor != nullptr && isSgOmpExecStatement(ancestor) == nullptr)
      ancestor = ancestor->get_parent();
    SgStatement *recorded_parent = directive->get_omp_parent();
    // The region of the ancestor can contain the lambda of the directive.
    if (recorded_parent != ancestor &&
        (recorded_parent != nullptr ||
         getEnclosingFunctionDefinition(directive) ==
             getEnclosingFunctionDefinition(ancestor))) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[root-parentage]: node=%p "
              "kind=%s recorded-parent=%p structural-parent=%p\n",
              static_cast<void *>(directive), directive->sage_class_name(),
              static_cast<void *>(recorded_parent),
              static_cast<void *>(ancestor));
      ROSE_ABORT();
    }
    if (ancestor == nullptr) {
      outermost.push_back(directive);
    } else if (visible.count(ancestor) == 0) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[root-parentage]: visible "
              "node=%p kind=%s is owned by hidden OpenMP parent=%p "
              "kind=%s\n",
              static_cast<void *>(directive), directive->sage_class_name(),
              static_cast<void *>(ancestor), ancestor->sage_class_name());
      ROSE_ABORT();
    }
  }

  // Every visible OpenMP subtree must expose at least one exact root. Picking
  // an arbitrary node here used to hide a transformation that retained stale
  // OpenMP-parent edges and made lowering order depend on traversal order.
  if (outermost.empty() && !directives.empty()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[root-parentage]: %zu visible "
            "OpenMP nodes have no exact root; first=%p kind=%s\n",
            directives.size(), static_cast<void *>(directives.front()),
            directives.front()->sage_class_name());
    ROSE_ABORT();
  }
  return outermost;
}

// The outermost offloading directives. They come ahead of the directives around
// them, which turn the variables of their regions into pointers that a kernel
// could not use. The call of a kernel is host code that later steps can move.
static Rose_STL_Container<SgNode *>
findOffloadDirectives(const std::vector<SgNode *> &directives) {
  const std::set<VariantT> kinds(kOffloadDirectives);
  Rose_STL_Container<SgNode *> found;
  for (SgNode *node : directives) {
    const SgNode *ancestor = node->get_parent();
    while (ancestor != nullptr && kinds.count(ancestor->variantT()) == 0)
      ancestor = ancestor->get_parent();
    if (ancestor == nullptr && kinds.count(node->variantT()) != 0)
      found.push_back(node);
  }
  return found;
}

// Lowers simd and unroll directives that are applied to each other, the inner
// ones first.
static void lowerLoopTransformations(SgStatement *node) {
  std::vector<SgStatement *> transformations;
  SgStatement *frontier = node;
  while (isSgOmpSimdStatement(frontier) || isSgOmpUnrollStatement(frontier)) {
    transformations.push_back(frontier);
    SgStatement *body = isSgOmpBodyStatement(frontier)->get_body();
    if (body == nullptr) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[loop-transformation-chain]: "
              "node=%p kind=%s has no exact body\n",
              static_cast<void *>(frontier), frontier->sage_class_name());
      ROSE_ABORT();
    }
    while (SgBasicBlock *block = isSgBasicBlock(body)) {
      const SgStatementPtrList &statements = block->get_statements();
      if (statements.size() != 1 || statements[0] == nullptr ||
          statements[0]->get_parent() != block) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[loop-transformation-"
                "chain]: block=%p contains %zu statements instead "
                "of one exact associated loop path\n",
                static_cast<void *>(block), statements.size());
        ROSE_ABORT();
      }
      body = statements[0];
    }
    frontier = body;
  }
  for (auto it = transformations.rbegin(); it != transformations.rend(); ++it) {
    if (isSgOmpUnrollStatement(*it)) {
      transOmpUnroll(*it);
      continue;
    }
    if (isInOmpTargetOffloadingFunc(*it)) {
      transOmpSimdWithoutVectors(isSgOmpClauseBodyStatement(*it));
      continue;
    }
    transOmpSimdHints(isSgOmpClauseBodyStatement(*it));
    if (hasClause(*it, V_SgOmpCollapseClause))
      moveSimdToInnermostLoop(isSgOmpClauseBodyStatement(*it));
    if (SageInterface::isBodyStatement(*it))
      SageInterface::makeSingleStatementBodyToBlock(*it);
    transOmpSimd(*it);
  }
}

static void lowerDirective(SgStatement *node) {
  if (isSgOmpWhenClause(node->get_parent()) ||
      isSgOmpDefaultClause(node->get_parent())) {
    MLOG_ERROR_CXX("ompLowering")
        << "Unexpected variant node in lowering pipeline; expected prior "
        << "metadirective transformation";
    ROSE_ABORT();
  }

  switch (node->variantT()) {
  case V_SgOmpParallelStatement:
    return transOmpParallel(node);
  case V_SgOmpSectionsStatement:
    return transOmpSections(node);
  case V_SgOmpTaskStatement:
    return transOmpTask(node);
  case V_SgOmpTaskloopStatement:
    return transOmpTaskloop(node);
  case V_SgOmpForStatement: {
    SgExpression *depth = getClauseExpression(node, V_SgOmpOrderedClause);
    const bool has_dependences = depth != nullptr &&
                                 isSgNullExpression(depth) == nullptr &&
                                 lowerDoacross(isSgOmpForStatement(node));
    if (hasClause(node, V_SgOmpCollapseClause))
      transOmpCollapse(node);
    return isInOmpTargetOffloadingFunc(node)
               ? transOmpLoopInTargetRegion(node)
               : transOmpLoop(node, has_dependences);
  }
  case V_SgOmpBarrierStatement:
    return transOmpBarrier(node);
  case V_SgOmpFlushStatement:
    return transOmpFlush(node);
  case V_SgOmpAllocateStatement:
    return transOmpAllocate(node);
  case V_SgOmpTaskwaitStatement:
    return transOmpTaskwait(node);
  case V_SgOmpTaskyieldStatement:
    return replaceByThreadCall(node, "__kmpc_omp_taskyield", {buildIntVal(0)});
  case V_SgOmpErrorStatement:
    return transOmpError(isSgOmpErrorStatement(node));
  case V_SgOmpTaskgroupStatement:
    return transOmpTaskgroup(node);
  case V_SgOmpSingleStatement:
    return transOmpSingle(node);
  case V_SgOmpMasterStatement:
  case V_SgOmpMaskedStatement:
    return transOmpMaster(node);
  case V_SgOmpTeamsStatement:
    if (hasOneTeam(isSgOmpTeamsStatement(node)))
      return transOmpOneTeam(isSgOmpTeamsStatement(node));
    return transOmpParallel(node);
  case V_SgOmpDistributeStatement:
  case V_SgOmpDistributeParallelForStatement:
    if (hasClause(node, V_SgOmpCollapseClause))
      transOmpCollapse(node);
    return transOmpLoop(node);
  case V_SgOmpLoopStatement:
    return transOmpSimdWithoutVectors(isSgOmpClauseBodyStatement(node));
  case V_SgOmpScopeStatement:
    return transOmpScope(node);
  case V_SgOmpAtomicStatement:
    return transOmpAtomic(node);
  case V_SgOmpOrderedStatement:
    return transOmpOrdered(node);
  case V_SgOmpCriticalStatement:
    return transOmpCritical(node);
  case V_SgOmpTargetStatement:
  case V_SgOmpTargetTeamsStatement:
  case V_SgOmpTargetParallelStatement:
  case V_SgOmpTargetTeamsDistributeStatement:
  case V_SgOmpTargetParallelForStatement:
  case V_SgOmpTargetTeamsDistributeParallelForStatement:
    return transOmpTargetRegion(node);
  case V_SgOmpTargetDataStatement:
  case V_SgOmpTargetEnterDataStatement:
  case V_SgOmpTargetExitDataStatement:
  case V_SgOmpTargetUpdateStatement:
    return transOmpTargetDataTransfer(node);
  case V_SgOmpSimdStatement:
  case V_SgOmpUnrollStatement:
    return lowerLoopTransformations(node);
  default:
    MLOG_ERROR_CXX("ompLowering")
        << "Unexpected OpenMP construct in lowering pass: "
        << node->sage_class_name();
    ROSE_ABORT();
  }
}

//! Translate all OpenMP constructs of a file, the major interface of
//! omp_lowering. The outer regions come first, after those for the device.
void lower_omp(SgSourceFile *file) {
  ROSE_ASSERT(file != NULL);

  const OpenMPNodes openmp = collectOpenMPNodes(file);
  auto count = [&](const std::set<VariantT> &kinds) {
    return std::count_if(
        openmp.directives.begin(), openmp.directives.end(),
        [&](SgNode *node) { return kinds.count(node->variantT()) != 0; });
  };
  // The compiler chooses a variant by the constructs around the call, which
  // the lowering replaces.
  for (SgNode *node : openmp.directives)
    if (isSgOmpDeclareVariantStatement(node) != nullptr ||
        isSgOmpBeginDeclareVariantStatement(node) != nullptr)
      failUnsupportedClause(isSgStatement(node), "a declare variant directive");
  requireLowerableClauses(openmp);

  const bool has_target_offload = count(kOffloadDirectives) != 0;
  if (has_target_offload)
    for (SgOmpClause *clause : openmp.clauses)
      if (isSgOmpUnifiedSharedMemoryClause(clause) != nullptr ||
          isSgOmpSelfMapsClause(clause) != nullptr)
        failUnsupportedClause(getEnclosingStatement(clause),
                              "memory that the host shares with a device");
  const bool uses_runtime = std::any_of(
      openmp.directives.begin(), openmp.directives.end(), [](SgNode *node) {
        return isSgOmpExecStatement(node) != nullptr ||
               isSgOmpThreadprivateStatement(node) != nullptr;
      });

  lowerDeclarativeDirectives(openmp);
  nameArrayBounds(file);
  nameVariableTypes(file, has_target_offload);
  hoistLocalDeclarations(file);
  insertRTLHeaders(file, uses_runtime);
  if (!enable_accelerator && has_target_offload)
    insertAcceleratorInit(file);

  if (!target_outlined_source_function.empty()) {
    fprintf(stderr,
            "REX_OMP_INVARIANT[target-outlined-source-anchor]: a new lowering "
            "run retained %zu unconsumed source-function anchors\n",
            target_outlined_source_function.size());
    ROSE_ABORT();
  }
  if (target_outlined_function_list != nullptr) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[target-outline-session]: a new "
            "lowering run retained its predecessor's target function list\n");
    ROSE_ABORT();
  }
  target_outlined_function_list = new std::vector<SgFunctionDeclaration *>();

  Rose_STL_Container<SgNode *> outermost;
  do {
    std::vector<SgSourceFile *> files = {file};
    if (cpu_outlined_file != nullptr)
      files.push_back(cpu_outlined_file);
    // The directives that the output contains
    std::vector<SgNode *> directives;
    for (SgSourceFile *current : files) {
      const OpenMPNodes openmp = collectOpenMPNodes(current);
      createOmpStatementTree(openmp.directives);
      for (SgOmpClause *clause : openmp.clauses)
        SageInterface::removeAllOriginalExpressionTrees(clause);
      for (SgNode *node : openmp.directives)
        if (isSgLocatedNode(node)->isOutputInCodeGeneration() &&
            !hasAuxiliaryOwner(node))
          directives.push_back(node);
    }
    for (SgNode *node : directives)
      if (SgOmpExecStatement *directive = isSgOmpExecStatement(node))
        preserveSourceContext(directive);
    outermost = findOffloadDirectives(directives);
    if (outermost.empty())
      outermost = findOutermostDirectives(directives);
    sortOpenMpRootsForLowering(outermost, file, cpu_outlined_file);
    SageInterface::DeletionBatch consumed;
    for (SgNode *node : outermost)
      lowerDirective(isSgStatement(node));
  } while (!outermost.empty());

  // post processing
  post_processing(file);
  Outliner::clearCaptures();
  uncanceled_functions.clear();
  delete target_outlined_function_list;
  target_outlined_function_list = nullptr;
}

} // namespace OmpSupport

// global_tid is required as a parameter in many kmpc function calls
// we always use the function "__kmpc_global_thread_num" to get the global_tid.
// each OpenMP statement has such an id with unique name
// "__global_tid_<enclosing function name>_<original statement line number>_<tid
// index>"
static KmpcGlobalTidSourceContext
require_kmpc_global_tid_source_context(SgNode *target) {
  if (target == nullptr || target->get_parent() == nullptr) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-tid-source]: runtime "
                 "thread identity requires one attached source directive\n";
    ROSE_ABORT();
  }
  const Sg_File_Info *info = target->get_startOfConstruct();
  SgFunctionDefinition *enclosing_definition =
      getEnclosingFunctionDefinition(target);
  SgFunctionDeclaration *enclosing_function =
      enclosing_definition != nullptr ? enclosing_definition->get_declaration()
                                      : nullptr;
  const auto *directive = isSgOmpExecStatement(target);
  if (directive != nullptr)
    directive->validate_runtime_source_context();
  if (directive != nullptr &&
      directive->get_runtime_source_origin() !=
          SgOmpExecStatement::e_runtime_source_unavailable) {
    const KmpcGlobalTidSourceContext preserved{
        directive->get_runtime_source_function_name(),
        directive->get_runtime_source_physical_file_id(),
        directive->get_runtime_source_line()};
    if (enclosing_function == nullptr ||
        preserved.source_physical_file_id < 0 || preserved.source_line < 1 ||
        preserved.enclosing_function_name.empty()) {
      std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-source-context]: "
                   "directive has incomplete typed runtime source context\n";
      ROSE_ABORT();
    }
    if (!directive->get_runtime_source_is_copied()) {
      const bool exact_source_position =
          info != nullptr &&
          info->get_physical_file_id() == preserved.source_physical_file_id &&
          info->get_physical_line() == preserved.source_line;
      const bool direct_context_matches =
          directive->get_runtime_source_origin() ==
                  SgOmpExecStatement::e_runtime_source_directive
              ? exact_source_position
              : preserved.enclosing_function_name ==
                    enclosing_function->get_name().getString();
      if (!direct_context_matches) {
        std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-source-context]: "
                     "direct runtime source context disagrees with its exact "
                     "directive owner\n";
        ROSE_ABORT();
      }
    }
    return preserved;
  }
  if (info == nullptr || info->get_physical_file_id() < 0 ||
      info->get_physical_line() < 1) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-tid-source]: attached "
                 "directive has no exact source line\n";
    ROSE_ABORT();
  }
  if (enclosing_function == nullptr) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-tid-source]: attached "
                 "directive has no exact enclosing function declaration\n";
    ROSE_ABORT();
  }
  const std::string source_function_name =
      enclosing_function->get_name().getString();
  if (source_function_name.empty()) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-tid-source]: enclosing "
                 "function declaration has no semantic name\n";
    ROSE_ABORT();
  }
  KmpcGlobalTidSourceContext context{source_function_name,
                                     info->get_physical_file_id(),
                                     info->get_physical_line()};
  if (sanitize_identifier_component(context.enclosing_function_name).empty()) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-tid-source]: enclosing "
                 "function name cannot form a runtime identifier\n";
    ROSE_ABORT();
  }
  return context;
}

static SgVariableDeclaration *
get_kmpc_global_tid(const KmpcGlobalTidSourceContext &context,
                    SgScopeStatement *scope) {
  if (scope == nullptr || context.source_physical_file_id < 0 ||
      context.source_line < 1 || context.enclosing_function_name.empty()) {
    std::cerr << "REX_OMP_LOWERING_INVARIANT[kmpc-tid-context]: runtime "
                 "thread identity has incomplete captured source context\n";
    ROSE_ABORT();
  }
  const std::string enclosing_function_name =
      sanitize_identifier_component(context.enclosing_function_name);
  std::stringstream statement_line_number;
  statement_line_number << context.source_line;
  std::stringstream kmpc_global_tid_number;
  kmpc_global_tid_number << kmpc_global_tid_counter;
  kmpc_global_tid_counter += 1;
  const std::string tid_prefix = "__global_tid_";
  std::string kmpc_tid_name = tid_prefix + enclosing_function_name + "_" +
                              statement_line_number.str() + "_" +
                              kmpc_global_tid_number.str();
  SgType *tid_type = buildIntType();
  SgExpression *get_thread_global_tid = buildFunctionCallExp(
      getKmpcRuntimeFunctionName("__kmpc_global_thread_num"), tid_type,
      buildExprListExp(buildIntVal(0)), scope);
  return buildVariableDeclaration(
      SgName(kmpc_tid_name), tid_type,
      buildAssignInitializer(get_thread_global_tid, tid_type), scope);
}

// Removes functions with all of their declarations.
static void
removeFunctions(SgGlobal *scope,
                const std::vector<SgFunctionDeclaration *> &functions) {
  std::vector<SgNode *> removed;
  for (SgFunctionDeclaration *function : functions) {
    SgFunctionSymbol *symbol =
        scope->lookup_function_symbol(function->get_name());
    ROSE_ASSERT(symbol != nullptr);
    SgDeclarationStatement *family =
        symbol->get_declaration()->get_firstNondefiningDeclaration();
    for (SgNode *node :
         NodeQuery::querySubTree(scope, V_SgFunctionDeclaration)) {
      auto *declaration = isSgFunctionDeclaration(node);
      if (declaration->get_firstNondefiningDeclaration() != family)
        continue;
      if (!SageBuilder::detachAuxiliaryDeclaration(scope, declaration))
        SageInterface::removeStatement(declaration, false);
      ROSE_ASSERT(declaration->get_parent() == nullptr);
      Outliner::forgetCaptures(declaration);
      removed.push_back(declaration);
    }
    scope->remove_symbol(symbol);
    removed.push_back(symbol);
  }
  SageInterface::deleteAST(removed,
                           SageInterface::DeleteAstMode::kRequireIsolated);
}

static SgFunctionDeclaration *
move_outlined_function(SgFunctionDeclaration *outlined_func,
                       SgSourceFile *new_file) {
  if (outlined_func == nullptr || new_file == nullptr) {
    failOutlinedClauseRecord("requires exact source and destination roots",
                             outlined_func, new_file);
  }
  Outliner::resolveDeducedTypes(outlined_func);

  // prepare the required information of original file
  SgGlobal *original_scope = getGlobalScope(outlined_func);

  const auto source_anchor_entry =
      target_outlined_source_function.find(outlined_func);
  SgFunctionDeclaration *source_function =
      source_anchor_entry != target_outlined_source_function.end()
          ? source_anchor_entry->second
          : NULL;

  // prepare the required information of new file
  SgGlobal *new_scope = new_file->get_globalScope();
  if (original_scope == nullptr || new_scope == nullptr) {
    failOutlinedClauseRecord("requires exact source and destination scopes",
                             original_scope, new_scope);
  }
  if (source_function == NULL) {
    failOutlinedClauseRecord("has no recorded source-function anchor",
                             outlined_func, nullptr);
  }
  if (!SgNode::isLiveNode(source_function)) {
    failOutlinedClauseRecord("retained a deleted source-function anchor",
                             outlined_func, source_function);
  }
  if (getGlobalScope(source_function) != original_scope) {
    failOutlinedClauseRecord("source-function anchor changed translation units",
                             outlined_func, source_function);
  }

  SgStatement *source_insertion_anchor = source_function;
  std::unordered_set<SgNode *> source_anchor_chain;
  while (source_insertion_anchor != NULL &&
         source_insertion_anchor->get_parent() != original_scope) {
    if (!source_anchor_chain.insert(source_insertion_anchor).second) {
      failOutlinedClauseRecord("source-function anchor has a parent cycle",
                               outlined_func, source_function);
    }
    source_insertion_anchor =
        isSgStatement(source_insertion_anchor->get_parent());
  }
  if (source_insertion_anchor == NULL ||
      source_insertion_anchor->get_parent() != original_scope ||
      !original_scope->statementExistsInScope(source_insertion_anchor)) {
    failOutlinedClauseRecord("has no exact direct source-function anchor",
                             outlined_func, source_function);
  }

  // Copy and fully validate all identities needed by clause-variable records
  // while both source and destination roots are still detached from mutation.
  SgCopyHelp::copiedNodeMapType identityMap;
  SgFunctionDeclaration *new_outlined_function = isSgFunctionDeclaration(
      SageInterface::deepCopyNodeWithIdentityMap(outlined_func, identityMap));
  if (new_outlined_function == NULL) {
    failOutlinedClauseRecord("copied to a non-function root", outlined_func,
                             new_outlined_function);
  }
  SgFunctionDeclaration *obsolete_copied_canonical = isSgFunctionDeclaration(
      new_outlined_function->get_firstNondefiningDeclaration());
  if (obsolete_copied_canonical == NULL ||
      obsolete_copied_canonical == new_outlined_function ||
      obsolete_copied_canonical->get_firstNondefiningDeclaration() !=
          obsolete_copied_canonical ||
      obsolete_copied_canonical->get_definingDeclaration() !=
          new_outlined_function) {
    failOutlinedClauseRecord(
        "deep copy has no exact replaceable detached canonical prototype",
        new_outlined_function, obsolete_copied_canonical);
  }
  Outliner::copyCaptures(identityMap, true);

  // Array types own their bounds, so a translation is a new type. All uses of a
  // type share one translation: function types compare the types of parameters.
  std::map<std::pair<SgType *, SgScopeStatement *>, SgType *> translated_types;
  auto translateCrossOutputType =
      [new_file, &identityMap, &translated_types](
          SgType *source_type, SgScopeStatement *target_scope,
          const SgNode *source_owner, const SgNode *target_owner,
          const char *role) -> SgType * {
    SgSourceFile *target_file =
        target_scope != NULL
            ? SageInterface::getEnclosingSourceFile(target_scope)
            : NULL;
    if (source_type == NULL || target_scope == NULL || source_owner == NULL ||
        target_owner == NULL || role == NULL || target_file != new_file) {
      fprintf(
          stderr,
          "REX_OMP_LOWERING_INVARIANT[cross-output-type]: role=%s "
          "source-owner=%p/%s source-type=%p target-owner=%p/%s "
          "target-parent=%p/%s target-scope=%p/%s scope-parent=%p/%s "
          "target-file=%p expected-file=%p has no exact translation context\n",
          role != NULL ? role : "<null>",
          static_cast<const void *>(source_owner),
          source_owner != NULL ? source_owner->class_name().c_str() : "<null>",
          static_cast<void *>(source_type),
          static_cast<const void *>(target_owner),
          target_owner != NULL ? target_owner->class_name().c_str() : "<null>",
          static_cast<const void *>(
              target_owner != NULL ? target_owner->get_parent() : NULL),
          target_owner != NULL && target_owner->get_parent() != NULL
              ? target_owner->get_parent()->class_name().c_str()
              : "<null>",
          static_cast<void *>(target_scope),
          target_scope != NULL ? target_scope->class_name().c_str() : "<null>",
          static_cast<void *>(target_scope != NULL ? target_scope->get_parent()
                                                   : NULL),
          target_scope != NULL && target_scope->get_parent() != NULL
              ? target_scope->get_parent()->class_name().c_str()
              : "<null>",
          static_cast<void *>(target_file), static_cast<void *>(new_file));
      ROSE_ABORT();
    }
    SgType *&target_type =
        translated_types[std::make_pair(source_type, target_scope)];
    if (target_type == nullptr)
      target_type = SageInterface::getTargetFileTypeWithCopyMap(
          source_type, target_scope, identityMap);
    if (target_type == NULL) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-type]: role=%s "
              "source-owner=%p/%s source-type=%p/%s target-owner=%p/%s "
              "target-scope=%p produced no exact target-file type\n",
              role, static_cast<const void *>(source_owner),
              source_owner->class_name().c_str(),
              static_cast<void *>(source_type),
              source_type->class_name().c_str(),
              static_cast<const void *>(target_owner),
              target_owner->class_name().c_str(),
              static_cast<void *>(target_scope));
      ROSE_ABORT();
    }
    return target_type;
  };

  auto relocateParameterTypes =
      [new_scope, &translateCrossOutputType](
          SgFunctionParameterList *source_parameters,
          SgFunctionParameterList *destination_parameters, const char *role) {
        if (source_parameters == NULL || destination_parameters == NULL ||
            source_parameters->get_args().size() !=
                destination_parameters->get_args().size()) {
          fprintf(stderr,
                  "REX_OMP_LOWERING_INVARIANT[cross-output-signature]: "
                  "role=%s source=%p destination=%p has no exact parameter "
                  "pairing\n",
                  role, static_cast<void *>(source_parameters),
                  static_cast<void *>(destination_parameters));
          ROSE_ABORT();
        }
        for (size_t index = 0; index < source_parameters->get_args().size();
             ++index) {
          SgInitializedName *source = source_parameters->get_args()[index];
          SgInitializedName *destination =
              destination_parameters->get_args()[index];
          SgType *target_type =
              source != NULL && destination != NULL
                  ? translateCrossOutputType(source->get_type(), new_scope,
                                             source, destination, role)
                  : NULL;
          if (source == NULL || destination == NULL || target_type == NULL ||
              source->get_name() != destination->get_name() ||
              destination->get_parent() != destination_parameters) {
            fprintf(stderr,
                    "REX_OMP_LOWERING_INVARIANT[cross-output-signature]: "
                    "role=%s index=%zu source=%p destination=%p type=%p has "
                    "no exact target-file identity\n",
                    role, index, static_cast<void *>(source),
                    static_cast<void *>(destination),
                    static_cast<void *>(target_type));
            ROSE_ABORT();
          }
          destination->set_type(target_type);
        }
      };
  relocateParameterTypes(outlined_func->get_parameterList(),
                         new_outlined_function->get_parameterList(),
                         "definition");
  SgType *target_return_type = translateCrossOutputType(
      outlined_func->get_type()->get_return_type(), new_scope, outlined_func,
      new_outlined_function, "return-type");

  // The copied function was already published against the original generated
  // output surface.  Moving it to the outlined translation unit is one exact
  // physical-owner transfer: source-spelled descendants retain their source
  // identity, while every generated descendant must prove the old owner before
  // it is assigned the new one.
  SageInterface::publishGeneratedSubtreeOutputOwner(new_outlined_function,
                                                    outlined_func);
  SageInterface::relocateGeneratedSubtreePhysicalOutputOwner(
      new_outlined_function, outlined_func, new_scope);
  new_outlined_function->get_declarationModifier()
      .get_storageModifier()
      .setUnspecified();
  new_outlined_function->set_scope(new_scope);
  new_outlined_function->set_type(buildFunctionType(
      target_return_type, new_outlined_function->get_parameterList()));
  SgFunctionSymbol *target_symbol =
      new_scope->get_symbol_table()->find_function(
          outlined_func->get_name(), new_outlined_function->get_type(), NULL);
  SgFunctionDeclaration *new_first_nondefining = nullptr;
  if (target_symbol != nullptr) {
    // The file declares the function already. The definition uses the types of
    // that declaration, which has its own array types.
    new_first_nondefining = target_symbol->get_declaration();
    const SgInitializedNamePtrList &declared =
        new_first_nondefining->get_parameterList()->get_args();
    const SgInitializedNamePtrList &defined =
        new_outlined_function->get_parameterList()->get_args();
    ROSE_ASSERT(declared.size() == defined.size());
    for (size_t i = 0; i < defined.size(); ++i)
      defined[i]->set_type(declared[i]->get_type());
    new_outlined_function->set_type(new_first_nondefining->get_type());
  } else {
    SgFunctionParameterList *new_prototype_params =
        SageBuilder::buildSemanticFunctionParameterList(
            outlined_func->get_parameterList());
    relocateParameterTypes(outlined_func->get_parameterList(),
                           new_prototype_params, "canonical");
    new_first_nondefining = SageBuilder::buildNondefiningFunctionDeclaration(
        SageBuilder::function_declaration_ownership::semanticAuxiliary(),
        outlined_func->get_name(), target_return_type, new_prototype_params,
        new_scope);
  }
  ROSE_ASSERT(new_first_nondefining != nullptr);
  ROSE_ASSERT(new_first_nondefining->get_firstNondefiningDeclaration() ==
              new_first_nondefining);
  ROSE_ASSERT(new_first_nondefining->get_scope() == new_scope);
  new_first_nondefining->set_linkage(outlined_func->get_linkage());
  if (new_first_nondefining->get_type() != new_outlined_function->get_type()) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[cross-output-signature]: "
            "canonical=%p type=%p definition=%p type=%p did not publish one "
            "exact target-file function type\n",
            static_cast<void *>(new_first_nondefining),
            static_cast<void *>(new_first_nondefining->get_type()),
            static_cast<void *>(new_outlined_function),
            static_cast<void *>(new_outlined_function->get_type()));
    ROSE_ABORT();
  }
  SgFunctionDeclaration *previous_definition =
      isSgFunctionDeclaration(new_first_nondefining->get_definingDeclaration());
  const bool previous_definition_is_lexical =
      previous_definition != nullptr &&
      previous_definition->get_parent() == new_scope;
  if (previous_definition != nullptr) {
    ROSE_ASSERT(previous_definition != new_outlined_function);
    ROSE_ASSERT(previous_definition->get_firstNondefiningDeclaration() ==
                new_first_nondefining);
    ROSE_ASSERT(previous_definition->get_definingDeclaration() ==
                previous_definition);
    ROSE_ASSERT(previous_definition->get_definition() != nullptr);
    ROSE_ASSERT(previous_definition->get_scope() == new_scope);
    if (previous_definition_is_lexical) {
      ROSE_ASSERT(std::count(new_scope->get_declarations().begin(),
                             new_scope->get_declarations().end(),
                             previous_definition) == 1);
    } else {
      auto *auxiliary = new_scope->get_auxiliary_declarations();
      ROSE_ASSERT(auxiliary != nullptr &&
                  auxiliary->get_parent() == new_scope &&
                  previous_definition->get_parent() == auxiliary &&
                  std::count(auxiliary->get_declarations().begin(),
                             auxiliary->get_declarations().end(),
                             previous_definition) == 1);
    }
  }
  std::vector<SgFunctionDeclaration *> target_family;
  for (SgNode *node :
       NodeQuery::querySubTree(new_scope, V_SgFunctionDeclaration)) {
    auto *declaration = isSgFunctionDeclaration(node);
    if (declaration != previous_definition &&
        declaration->get_firstNondefiningDeclaration() ==
            new_first_nondefining) {
      ROSE_ASSERT(declaration->get_definingDeclaration() ==
                  previous_definition);
      target_family.push_back(declaration);
    }
  }
  ROSE_ASSERT(!target_family.empty());
  if (previous_definition != nullptr) {
    if (previous_definition_is_lexical) {
      SageInterface::removeStatement(previous_definition, false);
    } else {
      const bool detached = SageBuilder::detachAuxiliaryDeclaration(
          new_scope, previous_definition);
      ROSE_ASSERT(detached);
    }
    ROSE_ASSERT(previous_definition->get_parent() == nullptr);
  }
  new_outlined_function->set_firstNondefiningDeclaration(new_first_nondefining);
  for (SgFunctionDeclaration *declaration : target_family) {
    declaration->get_declarationModifier().get_storageModifier().setUnspecified();
    declaration->set_definingDeclaration(new_outlined_function);
  }
  appendStatement(new_outlined_function, new_scope);
  if (previous_definition != nullptr) {
    retireOutlinedFunctionSyntaxType(previous_definition);
    Outliner::forgetCaptures(previous_definition);
    SageInterface::discardAST(previous_definition);
  }

  // Deep-copying a defining declaration also copies the old canonical
  // prototype through the declaration-family edge.  The target transaction
  // replaces that prototype above; retaining its detached copy in identityMap
  // makes its parameter scope look like target-file AST even though it has no
  // physical output owner.  Retire exactly that obsolete family subtree before
  // any target-file rebinding consumes the identity map.
  std::vector<const SgNode *> obsolete_identity_sources;
  SgAuxiliaryDeclarationList *obsolete_auxiliary =
      isSgAuxiliaryDeclarationList(obsolete_copied_canonical->get_parent());
  SgScopeStatement *obsolete_semantic_scope =
      obsolete_copied_canonical->get_scope();
  std::vector<SgSymbol *> obsolete_symbols;
  if (obsolete_semantic_scope != NULL &&
      obsolete_semantic_scope->get_symbol_table() != NULL &&
      obsolete_semantic_scope->get_symbol_table()->get_table() != NULL) {
    for (const auto &entry :
         *obsolete_semantic_scope->get_symbol_table()->get_table()) {
      if (entry.second != NULL &&
          entry.second->get_symbol_basis() == obsolete_copied_canonical) {
        obsolete_symbols.push_back(entry.second);
      }
    }
  }
  if (obsolete_auxiliary == NULL || obsolete_auxiliary->get_parent() != NULL ||
      obsolete_semantic_scope == NULL || !obsolete_symbols.empty() ||
      std::count(obsolete_auxiliary->get_declarations().begin(),
                 obsolete_auxiliary->get_declarations().end(),
                 obsolete_copied_canonical) != 1 ||
      obsolete_auxiliary->get_declarations().size() != 1) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[cross-output-canonical]: obsolete "
            "canonical=%p auxiliary=%p parent=%p scope=%p symbols=%zu is not "
            "one exact detached copied semantic family\n",
            static_cast<void *>(obsolete_copied_canonical),
            static_cast<void *>(obsolete_auxiliary),
            static_cast<void *>(obsolete_auxiliary != NULL
                                    ? obsolete_auxiliary->get_parent()
                                    : NULL),
            static_cast<void *>(obsolete_semantic_scope),
            obsolete_symbols.size());
    ROSE_ABORT();
  }
  auto belongsToObsoleteCanonical = [obsolete_copied_canonical](
                                        const SgNode *candidate) {
    std::unordered_set<const SgNode *> visited;
    for (const SgNode *current = candidate; current != NULL;
         current = current->get_parent()) {
      if (!visited.insert(current).second) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-canonical]: "
                "copied node=%p/%s has a parent cycle\n",
                static_cast<const void *>(candidate),
                candidate != NULL ? candidate->class_name().c_str() : "<null>");
        ROSE_ABORT();
      }
      if (current == obsolete_copied_canonical) {
        return true;
      }
    }
    return false;
  };
  for (const auto &mapped_node : identityMap) {
    if (belongsToObsoleteCanonical(mapped_node.second) ||
        mapped_node.second == obsolete_auxiliary) {
      obsolete_identity_sources.push_back(mapped_node.first);
    }
  }
  if (obsolete_identity_sources.empty() ||
      std::find(obsolete_identity_sources.begin(),
                obsolete_identity_sources.end(),
                outlined_func->get_firstNondefiningDeclaration()) ==
          obsolete_identity_sources.end()) {
    fprintf(
        stderr,
        "REX_OMP_LOWERING_INVARIANT[cross-output-canonical]: source=%p "
        "copied canonical=%p has no exact identity-map subtree\n",
        static_cast<void *>(outlined_func->get_firstNondefiningDeclaration()),
        static_cast<void *>(obsolete_copied_canonical));
    ROSE_ABORT();
  }
  for (const SgNode *source : obsolete_identity_sources) {
    if (identityMap.erase(source) != 1) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-canonical]: "
              "obsolete source identity=%p was not removed exactly once\n",
              static_cast<const void *>(source));
      ROSE_ABORT();
    }
  }
  obsolete_auxiliary->get_declarations().clear();
  obsolete_copied_canonical->set_parent(NULL);
  if (!obsolete_auxiliary->get_declarations().empty() ||
      obsolete_copied_canonical->get_parent() != NULL) {
    fprintf(stderr,
            "REX_OMP_LOWERING_INVARIANT[cross-output-canonical]: obsolete "
            "canonical=%p did not detach from isolated auxiliary=%p\n",
            static_cast<void *>(obsolete_copied_canonical),
            static_cast<void *>(obsolete_auxiliary));
    ROSE_ABORT();
  }
  delete obsolete_auxiliary;
  obsolete_copied_canonical->set_definingDeclaration(NULL);
  SageInterface::discardAST(obsolete_copied_canonical);

  auto buildTargetFunctionType =
      [new_scope, &translateCrossOutputType](
          SgFunctionType *source_type) -> SgFunctionType * {
    SgFunctionParameterTypeList *source_arguments =
        source_type != NULL ? source_type->get_argument_list() : NULL;
    if (source_type == NULL || isSgMemberFunctionType(source_type) != NULL ||
        source_type->get_return_type() == NULL || source_arguments == NULL ||
        source_arguments->get_parent() != source_type) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-type]: "
              "source=%p/%s arguments=%p has no exact free-function "
              "signature\n",
              static_cast<void *>(source_type),
              source_type != NULL ? source_type->class_name().c_str()
                                  : "<null>",
              static_cast<void *>(source_arguments));
      ROSE_ABORT();
    }

    SgType *target_return_type = translateCrossOutputType(
        source_type->get_return_type(), new_scope, source_type, new_scope,
        "function-reference-return");
    const bool source_has_ellipses = source_type->get_has_ellipses();
    const bool source_has_ellipsis_argument =
        !source_arguments->get_arguments().empty() &&
        isSgTypeEllipse(source_arguments->get_arguments().back()) != NULL;
    if (source_has_ellipses != source_has_ellipsis_argument) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-type]: "
              "source=%p ellipses=%d final-ellipsis-argument=%d does not "
              "publish one exact variadic signature\n",
              static_cast<void *>(source_type), source_has_ellipses ? 1 : 0,
              source_has_ellipsis_argument ? 1 : 0);
      ROSE_ABORT();
    }
    SgFunctionParameterTypeList *target_arguments =
        new SgFunctionParameterTypeList;
    if (target_arguments == NULL || target_arguments->get_parent() != NULL) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-type]: "
              "source=%p arguments=%p has no exact detached "
              "construction transaction\n",
              static_cast<void *>(source_type),
              static_cast<void *>(target_arguments));
      ROSE_ABORT();
    }
    for (SgType *source_argument : source_arguments->get_arguments()) {
      target_arguments->append_argument(translateCrossOutputType(
          source_argument, new_scope, source_type, target_arguments,
          "function-reference-parameter"));
    }
    SgFunctionType *target_type =
        SageBuilder::buildFunctionType(target_return_type, target_arguments);
    SgFunctionParameterTypeList *published_arguments =
        target_type != NULL ? target_type->get_argument_list() : NULL;
    bool exact_arguments = published_arguments != NULL &&
                           published_arguments->get_parent() == target_type &&
                           published_arguments->get_arguments().size() ==
                               target_arguments->get_arguments().size();
    if (exact_arguments) {
      for (size_t index = 0; index < target_arguments->get_arguments().size();
           ++index) {
        if (published_arguments->get_arguments()[index] !=
            target_arguments->get_arguments()[index]) {
          exact_arguments = false;
          break;
        }
      }
    }
    if (target_type == NULL ||
        target_type->get_return_type() != target_return_type ||
        target_type->get_has_ellipses() != source_type->get_has_ellipses() ||
        !exact_arguments) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-type]: "
              "source=%p target=%p return=%p expected-return=%p "
              "exact-arguments=%d did not preserve one exact signature\n",
              static_cast<void *>(source_type),
              static_cast<void *>(target_type),
              static_cast<void *>(
                  target_type != NULL ? target_type->get_return_type() : NULL),
              static_cast<void *>(target_return_type), exact_arguments ? 1 : 0);
      ROSE_ABORT();
    }

    if (published_arguments != target_arguments) {
      if (target_arguments->get_parent() != NULL) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-type]: "
                "source=%p unconsumed arguments=%p acquired owner=%p\n",
                static_cast<void *>(source_type),
                static_cast<void *>(target_arguments),
                static_cast<void *>(target_arguments->get_parent()));
        ROSE_ABORT();
      }
      SageInterface::deleteAST(
          target_arguments,
          SageInterface::DeleteAstMode::kSkipExternalReferences);
    }
    return target_type;
  };

  std::map<SgFunctionDeclaration *, SgFunctionSymbol *>
      published_target_external_symbols;
  auto lookupTargetFunctionSymbol =
      [new_scope](const SgName &name, SgFunctionType *type,
                  SgScopeStatement *use_scope) -> SgFunctionSymbol * {
    if (type == NULL || use_scope == NULL) {
      return NULL;
    }
    std::unordered_set<SgScopeStatement *> visited;
    for (SgScopeStatement *scope = use_scope; scope != NULL;) {
      if (!visited.insert(scope).second) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT"
                "[cross-output-function-lookup]: name=%s scope=%p has a "
                "cyclic semantic parent chain\n",
                name.str(), static_cast<void *>(scope));
        ROSE_ABORT();
      }
      SgSymbolTable *table = scope->get_symbol_table();
      if (table == NULL || table->get_parent() != scope) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT"
                "[cross-output-function-lookup]: name=%s scope=%p has no "
                "exact local symbol table\n",
                name.str(), static_cast<void *>(scope));
        ROSE_ABORT();
      }
      if (SgFunctionSymbol *symbol = table->find_function(name, type, NULL)) {
        return symbol;
      }
      if (scope == new_scope) {
        return NULL;
      }
      if (isSgGlobal(scope) != NULL || scope->get_parent() == NULL) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT"
                "[cross-output-function-lookup]: name=%s use-scope=%p "
                "reached global=%p before destination-global=%p\n",
                name.str(), static_cast<void *>(use_scope),
                static_cast<void *>(scope), static_cast<void *>(new_scope));
        ROSE_ABORT();
      }
      scope = scope->get_scope();
    }
    return NULL;
  };
  auto requireTargetFunctionSymbol =
      [original_scope, new_scope, new_file, &translateCrossOutputType,
       &buildTargetFunctionType, &published_target_external_symbols,
       &lookupTargetFunctionSymbol](
          SgFunctionSymbol *source_symbol,
          SgScopeStatement *target_use_scope) -> SgFunctionSymbol * {
    SgFunctionDeclaration *source_declaration =
        source_symbol != NULL ? source_symbol->get_declaration() : NULL;
    SgFunctionDeclaration *source_canonical =
        source_declaration != NULL
            ? isSgFunctionDeclaration(
                  source_declaration->get_firstNondefiningDeclaration())
            : NULL;
    SgFunctionType *source_type =
        source_symbol != NULL ? isSgFunctionType(source_symbol->get_type())
                              : NULL;
    SgFunctionParameterList *source_parameters =
        source_canonical != NULL ? source_canonical->get_parameterList() : NULL;
    if (source_symbol == NULL || source_declaration == NULL ||
        source_canonical == NULL || source_type == NULL ||
        source_parameters == NULL ||
        source_parameters->get_parent() != source_canonical ||
        source_declaration->get_type() != source_type ||
        source_canonical->get_type() != source_type ||
        target_use_scope == NULL ||
        SageInterface::getEnclosingSourceFile(target_use_scope) != new_file) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
              "source-symbol=%p declaration=%p canonical=%p type=%p "
              "parameters=%p target-scope=%p has no exact source and target "
              "context\n",
              static_cast<void *>(source_symbol),
              static_cast<void *>(source_declaration),
              static_cast<void *>(source_canonical),
              static_cast<void *>(source_type),
              static_cast<void *>(source_parameters),
              static_cast<void *>(target_use_scope));
      ROSE_ABORT();
    }

    const auto prior = published_target_external_symbols.find(source_canonical);
    if (prior != published_target_external_symbols.end()) {
      SgFunctionSymbol *target_symbol = prior->second;
      SgFunctionDeclaration *target_declaration =
          target_symbol != NULL ? target_symbol->get_declaration() : NULL;
      SgFunctionType *target_type =
          target_symbol != NULL ? isSgFunctionType(target_symbol->get_type())
                                : NULL;
      if (target_symbol == NULL || target_symbol == source_symbol ||
          target_declaration == NULL || target_type == NULL ||
          target_symbol->get_name() != source_symbol->get_name() ||
          target_declaration->get_type() != target_type ||
          SageInterface::getEnclosingSourceFile(target_symbol) != new_file ||
          lookupTargetFunctionSymbol(source_symbol->get_name(), target_type,
                                     target_use_scope) != target_symbol) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
                "source=%p name=%s previously published target symbol=%p "
                "declaration=%p type=%p is not one exact visible target-file "
                "identity\n",
                static_cast<void *>(source_canonical),
                source_symbol->get_name().str(),
                static_cast<void *>(target_symbol),
                static_cast<void *>(target_declaration),
                static_cast<void *>(target_type));
        ROSE_ABORT();
      }
      return target_symbol;
    }

    SgFunctionType *target_type = buildTargetFunctionType(source_type);
    SgFunctionSymbol *target_symbol = lookupTargetFunctionSymbol(
        source_symbol->get_name(), target_type, target_use_scope);
    if (target_symbol != NULL) {
      return target_symbol;
    }

    SgScopeStatement *source_scope = source_canonical->get_scope();
    SgAuxiliaryDeclarationList *source_auxiliary =
        source_scope != NULL ? source_scope->get_auxiliary_declarations()
                             : NULL;
    const bool exact_source_lexical =
        source_scope != NULL &&
        source_canonical->get_parent() == source_scope &&
        source_scope->statementExistsInScope(source_canonical);
    const bool exact_source_auxiliary =
        source_scope != NULL && source_auxiliary != NULL &&
        source_auxiliary->get_parent() == source_scope &&
        source_canonical->get_parent() == source_auxiliary &&
        std::count(source_auxiliary->get_declarations().begin(),
                   source_auxiliary->get_declarations().end(),
                   source_canonical) == 1;
    if (source_canonical != source_declaration ||
        source_scope != original_scope ||
        SageInterface::getEnclosingSourceFile(source_scope) !=
            SageInterface::getEnclosingSourceFile(original_scope) ||
        exact_source_lexical == exact_source_auxiliary ||
        source_canonical->get_firstNondefiningDeclaration() !=
            source_canonical ||
        source_canonical->get_definition() != NULL ||
        source_canonical->get_declarationModifier()
            .get_storageModifier()
            .isStatic()) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
              "source=%p name=%s parent=%p scope=%p first=%p defining=%p "
              "has no target declaration and is not one exact externally "
              "linkable source canonical\n",
              static_cast<void *>(source_canonical),
              source_symbol->get_name().str(),
              static_cast<void *>(source_canonical->get_parent()),
              static_cast<void *>(source_canonical->get_scope()),
              static_cast<void *>(
                  source_canonical->get_firstNondefiningDeclaration()),
              static_cast<void *>(source_canonical->get_definingDeclaration()));
      ROSE_ABORT();
    }

    SgFunctionParameterList *target_parameters =
        SageBuilder::buildSemanticFunctionParameterList(source_parameters);
    if (target_parameters == NULL || target_parameters->get_args().size() !=
                                         source_parameters->get_args().size()) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
              "source=%p name=%s produced no exact target parameter list\n",
              static_cast<void *>(source_canonical),
              source_symbol->get_name().str());
      ROSE_ABORT();
    }
    for (size_t index = 0; index < target_parameters->get_args().size();
         ++index) {
      SgInitializedName *source_parameter =
          source_parameters->get_args()[index];
      SgInitializedName *target_parameter =
          target_parameters->get_args()[index];
      if (source_parameter == NULL || target_parameter == NULL ||
          source_parameter->get_type() == NULL ||
          target_parameter->get_parent() != target_parameters) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
                "source=%p name=%s parameter=%zu has no exact copied "
                "identity\n",
                static_cast<void *>(source_canonical),
                source_symbol->get_name().str(), index);
        ROSE_ABORT();
      }
      target_parameter->set_type(translateCrossOutputType(
          source_parameter->get_type(), new_scope, source_parameter,
          target_parameter, "function-reference-declaration-parameter"));
    }
    SgFunctionParameterTypeList *target_type_arguments =
        target_type->get_argument_list();
    bool exact_parameter_types =
        target_type_arguments != NULL &&
        target_type_arguments->get_parent() == target_type &&
        target_type_arguments->get_arguments().size() ==
            target_parameters->get_args().size();
    if (exact_parameter_types) {
      for (size_t index = 0; index < target_parameters->get_args().size();
           ++index) {
        if (target_parameters->get_args()[index]->get_type() !=
            target_type_arguments->get_arguments()[index]) {
          exact_parameter_types = false;
          break;
        }
      }
    }
    if (!exact_parameter_types) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
              "source=%p name=%s target-type=%p arguments=%p parameters=%p "
              "does not preserve one exact translated semantic signature\n",
              static_cast<void *>(source_canonical),
              source_symbol->get_name().str(), static_cast<void *>(target_type),
              static_cast<void *>(target_type_arguments),
              static_cast<void *>(target_parameters));
      ROSE_ABORT();
    }

    SgFunctionDeclaration *target_declaration =
        SageBuilder::buildNondefiningFunctionDeclaration(
            SageBuilder::function_declaration_ownership::semanticAuxiliary(),
            source_canonical->get_name(), target_type->get_return_type(),
            target_parameters, new_scope);
    SgAuxiliaryDeclarationList *target_auxiliary =
        new_scope->get_auxiliary_declarations();
    if (target_declaration == NULL || target_auxiliary == NULL ||
        target_auxiliary->get_parent() != new_scope ||
        target_declaration->get_parent() != target_auxiliary ||
        target_declaration->get_scope() != new_scope ||
        target_declaration->get_parameterList() != target_parameters ||
        target_declaration->get_type() != target_type ||
        target_declaration->get_firstNondefiningDeclaration() !=
            target_declaration ||
        target_declaration->get_definingDeclaration() != NULL ||
        std::count(target_auxiliary->get_declarations().begin(),
                   target_auxiliary->get_declarations().end(),
                   target_declaration) != 1) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
              "source=%p name=%s target=%p parent=%p scope=%p did not "
              "publish one exact semantic prototype\n",
              static_cast<void *>(source_canonical),
              source_symbol->get_name().str(),
              static_cast<void *>(target_declaration),
              static_cast<void *>(target_declaration != NULL
                                      ? target_declaration->get_parent()
                                      : NULL),
              static_cast<void *>(target_declaration != NULL
                                      ? target_declaration->get_scope()
                                      : NULL));
      ROSE_ABORT();
    }
    target_declaration->set_linkage(source_canonical->get_linkage());
    target_declaration->get_declarationModifier()
        .get_storageModifier()
        .setExtern();
    target_symbol = lookupTargetFunctionSymbol(source_symbol->get_name(),
                                               target_type, target_use_scope);
    if (target_symbol == NULL || target_symbol == source_symbol ||
        target_symbol->get_declaration() != target_declaration ||
        SageInterface::getEnclosingSourceFile(target_symbol) != new_file ||
        !published_target_external_symbols
             .emplace(source_canonical, target_symbol)
             .second) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-function-symbol]: "
              "source=%p name=%s target=%p symbol=%p did not expose one "
              "exact target-file identity\n",
              static_cast<void *>(source_canonical),
              source_symbol->get_name().str(),
              static_cast<void *>(target_declaration),
              static_cast<void *>(target_symbol));
      ROSE_ABORT();
    }
    return target_symbol;
  };

  // The dependent declarations were copied into the outlined file before the
  // kernel itself.  Rebind every stored type edge in the copied function from
  // its exact source node, after attachment makes local declaration scopes
  // visible.  Rebinding only parameters leaves local declarations and explicit
  // expression result types pointing into the source translation unit.
  SgTreeCopy type_copy;
  for (const auto &mapping : identityMap)
    // A type that the copy left as it is still belongs to the source file.
    if (mapping.first != mapping.second)
      type_copy.insertCopiedNodePair(mapping.first, mapping.second);
  const auto &source_parameters =
      outlined_func->get_parameterList()->get_args();
  const auto &target_parameters =
      new_outlined_function->get_parameterList()->get_args();
  ROSE_ASSERT(source_parameters.size() == target_parameters.size());
  for (size_t index = 0; index < source_parameters.size(); ++index)
    type_copy.assignCopiedNodePair(source_parameters[index]->get_type(),
                                   target_parameters[index]->get_type());
  type_copy.assignCopiedNodePair(outlined_func->get_type()->get_return_type(),
                                 target_return_type);
  // The types of the source file that types of the target file still name
  SgTreeCopy named_types;
  auto projectSourceType = [&](SgType *source_type,
                               SgScopeStatement *target_scope,
                               const SgNode *source_owner,
                               const SgNode *target_owner) {
    ASSERT_not_null(source_type);
    for (SgType *type : source_type->getInternalTypes()) {
      if (isSgClassType(type) != nullptr || isSgEnumType(type) != nullptr ||
          isSgTypedefType(type) != nullptr) {
        SgType *target =
            translateCrossOutputType(type, target_scope, source_owner,
                                     target_owner, "source-type-dependency");
        type_copy.assignCopiedNodePair(type, target);
        named_types.assignCopiedNodePair(type, target);
      }
    }
    SgType *target_type =
        SageInterface::materializeTypeWithCopyMap(source_type, type_copy);
    // A prototype that was copied with the function still names the types of
    // the source file.
    return SageInterface::materializeTypeWithCopyMap(target_type, named_types,
                                                     false);
  };
  for (const auto &mapped_node : identityMap) {
    const SgNode *source_node = mapped_node.first;
    SgNode *target_node = mapped_node.second;
    if (source_node == NULL || target_node == NULL ||
        source_node->variantT() != target_node->variantT()) {
      fprintf(
          stderr,
          "REX_OMP_LOWERING_INVARIANT[cross-output-type-map]: "
          "source=%p/%s target=%p/%s is not one exact copied identity\n",
          static_cast<const void *>(source_node),
          source_node != NULL ? source_node->class_name().c_str() : "<null>",
          static_cast<void *>(target_node),
          target_node != NULL ? target_node->class_name().c_str() : "<null>");
      ROSE_ABORT();
    }

    const bool source_is_function_reference =
        isSgFunctionRefExp(const_cast<SgNode *>(source_node)) != NULL ||
        isSgMemberFunctionRefExp(const_cast<SgNode *>(source_node)) != NULL;
    if (source_is_function_reference) {
      SgExpression *target_reference = isSgExpression(target_node);
      SgStatement *target_statement =
          target_reference != NULL
              ? SageInterface::getEnclosingStatement(target_reference)
              : NULL;
      SgScopeStatement *target_reference_scope =
          target_statement != NULL ? target_statement->get_scope() : NULL;
      if (target_reference == NULL || target_reference_scope == NULL ||
          SageInterface::getEnclosingSourceFile(target_reference_scope) !=
              new_file) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-"
                "reference]: source=%p/%s target=%p/%s scope=%p has no "
                "exact target-file use context\n",
                static_cast<const void *>(source_node),
                source_node->class_name().c_str(),
                static_cast<void *>(target_node),
                target_node->class_name().c_str(),
                static_cast<void *>(target_reference_scope));
        ROSE_ABORT();
      }
      SgSymbol *target_symbol = NULL;
      SgSymbol *source_symbol = NULL;
      if (SgFunctionRefExp *source_reference =
              isSgFunctionRefExp(const_cast<SgNode *>(source_node))) {
        SgFunctionRefExp *copied_reference =
            isSgFunctionRefExp(target_reference);
        source_symbol = source_reference->get_symbol();
        SgFunctionSymbol *target_function_symbol = requireTargetFunctionSymbol(
            source_reference->get_symbol(), target_reference_scope);
        if (copied_reference != NULL) {
          copied_reference->set_symbol(target_function_symbol);
        }
        target_symbol = target_function_symbol;
      } else {
        SgMemberFunctionRefExp *source_member_reference =
            isSgMemberFunctionRefExp(const_cast<SgNode *>(source_node));
        SgMemberFunctionRefExp *copied_reference =
            isSgMemberFunctionRefExp(target_reference);
        source_symbol = source_member_reference != NULL
                            ? source_member_reference->get_symbol()
                            : NULL;
        SageBuilder::fixupCopyOfNodeFromSeparateFileInNewTargetAst(
            target_reference_scope, true, target_reference,
            const_cast<SgNode *>(source_node));
        target_symbol =
            copied_reference != NULL ? copied_reference->get_symbol() : NULL;
      }
      if (source_symbol == NULL || target_symbol == NULL ||
          source_symbol == target_symbol ||
          SageInterface::getEnclosingSourceFile(target_symbol) != new_file ||
          target_reference->get_type() != target_symbol->get_type()) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-"
                "reference]: source=%p symbol=%p target=%p symbol=%p type=%p "
                "expected-type=%p did not bind one distinct target-file "
                "function identity\n",
                static_cast<const void *>(source_node),
                static_cast<void *>(source_symbol),
                static_cast<void *>(target_node),
                static_cast<void *>(target_symbol),
                static_cast<void *>(target_reference->get_type()),
                static_cast<void *>(
                    target_symbol != NULL ? target_symbol->get_type() : NULL));
        ROSE_ABORT();
      }
      // A function reference derives its exact result and signature type from
      // the target-file symbol just published above.  Treating that function
      // type as an independently stored expression type would duplicate the
      // declaration translation and detach named parameter identities from
      // their owning target declarations.
      continue;
    }

    const SgInitializedName *source_name =
        isSgInitializedName(const_cast<SgNode *>(source_node));
    if (source_name != NULL) {
      // The parameters that a type names are not a part of the target type.
      if (auto *scope = isSgFunctionParameterScope(source_name->get_scope());
          scope != nullptr &&
          isSgFunctionParameterTypeList(scope->get_parent()) != nullptr)
        continue;
      SgInitializedName *target_name = isSgInitializedName(target_node);
      auto *source_parameters =
          isSgFunctionParameterList(source_name->get_parent());
      auto *source_function =
          source_parameters != nullptr
              ? isSgFunctionDeclaration(source_parameters->get_parent())
              : nullptr;
      if (source_function != nullptr &&
          source_parameters == source_function->get_parameterList_syntax() &&
          source_parameters != source_function->get_parameterList()) {
        auto *target_function =
            isSgFunctionDeclaration(target_name->get_declptr());
        ROSE_ASSERT(target_function != nullptr &&
                    target_name->get_parent() ==
                        target_function->get_parameterList_syntax() &&
                    target_name->get_parent() !=
                        target_function->get_parameterList());
        target_name->set_type(projectSourceType(source_name->get_type(),
                                                target_function->get_scope(),
                                                source_name, target_name));
        continue;
      }
      SgScopeStatement *target_type_scope =
          target_name != NULL ? target_name->get_scope() : NULL;
      if (target_type_scope == NULL && target_name != NULL) {
        SgStatement *enclosing_statement =
            SageInterface::getEnclosingStatement(target_name);
        target_type_scope = enclosing_statement != NULL
                                ? enclosing_statement->get_scope()
                                : NULL;
      }
      if (target_name == NULL || target_type_scope == NULL) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-type-map]: "
                "initialized-name source=%p target=%p scope=%p has no exact "
                "copied declaration context\n",
                static_cast<const void *>(source_name),
                static_cast<void *>(target_name),
                static_cast<void *>(target_type_scope));
        ROSE_ABORT();
      }
      SgType *target_type = translateCrossOutputType(
          source_name->get_type(), target_type_scope, source_name, target_name,
          "initialized-name");
      target_name->set_type(target_type);
      type_copy.assignCopiedNodePair(source_name->get_type(), target_type);
      if (target_name->get_type() != target_type) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-type-map]: "
                "initialized-name=%p name=%s rejected target type=%p\n",
                static_cast<void *>(target_name), target_name->get_name().str(),
                static_cast<void *>(target_type));
        ROSE_ABORT();
      }

      SgType *source_syntax_type = source_name->get_cxx_source_type();
      if (source_syntax_type != NULL) {
        target_name->set_cxx_source_type(projectSourceType(
            source_syntax_type, target_type_scope, source_name, target_name));
        auto *variable = isSgVariableDeclaration(target_name->get_parent());
        ROSE_ASSERT(SageInterface::cxxSourceTypeMatchesObjectType(
            target_name->get_cxx_source_type(), target_type,
            variable != nullptr && variable->get_is_constexpr()));
      }
    }

    const SgExpression *source_expression =
        isSgExpression(const_cast<SgNode *>(source_node));
    if (source_expression == NULL ||
        !const_cast<SgExpression *>(source_expression)->hasExplicitType()) {
      continue;
    }
    SgExpression *target_expression = isSgExpression(target_node);
    SgStatement *target_statement =
        target_expression != NULL
            ? SageInterface::getEnclosingStatement(target_expression)
            : NULL;
    SgScopeStatement *target_expression_scope =
        target_statement != NULL ? target_statement->get_scope() : NULL;
    const SgThisExp *source_this =
        isSgThisExp(const_cast<SgExpression *>(source_expression));
    SgThisExp *target_this = isSgThisExp(target_expression);
    SgType *source_expression_type = source_this != NULL
                                         ? source_this->get_expression_type()
                                         : source_expression->get_type();
    if (target_expression == NULL || target_expression_scope == NULL ||
        (source_this != NULL) != (target_this != NULL)) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-type-map]: "
              "explicit expression source=%p/%s target=%p/%s scope=%p has "
              "no exact copied expression context\n",
              static_cast<const void *>(source_expression),
              source_expression->class_name().c_str(),
              static_cast<void *>(target_expression),
              target_expression != NULL
                  ? target_expression->class_name().c_str()
                  : "<null>",
              static_cast<void *>(target_expression_scope));
      ROSE_ABORT();
    }
    SgType *target_expression_type = NULL;
    SgCastExp *source_cast =
        isSgCastExp(const_cast<SgExpression *>(source_expression));
    SgCastExp *target_cast = isSgCastExp(target_expression);
    if (source_cast != NULL && target_cast != NULL &&
        source_cast->get_semantic_conversion_kind() ==
            SgCastExp::e_semantic_conversion_FunctionToPointerDecay &&
        isSgFunctionRefExp(source_cast->get_operand()) != nullptr) {
      SgFunctionRefExp *source_function_reference =
          isSgFunctionRefExp(source_cast->get_operand());
      SgFunctionRefExp *target_function_reference =
          isSgFunctionRefExp(target_cast->get_operand());
      SgPointerType *source_pointer = isSgPointerType(source_expression_type);
      if (target_function_reference == NULL || source_pointer == NULL ||
          source_pointer->get_base_type() !=
              source_function_reference->get_type() ||
          source_cast->get_cast_type() != target_cast->get_cast_type() ||
          source_cast->get_semantic_conversion_kind() !=
              target_cast->get_semantic_conversion_kind() ||
          source_cast->get_value_category() !=
              target_cast->get_value_category()) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-decay]: "
                "source=%p target=%p source-reference=%p target-reference=%p "
                "source-type=%p does not describe one exact copied "
                "function-to-pointer conversion\n",
                static_cast<void *>(source_cast),
                static_cast<void *>(target_cast),
                static_cast<void *>(source_function_reference),
                static_cast<void *>(target_function_reference),
                static_cast<void *>(source_expression_type));
        ROSE_ABORT();
      }
      SgFunctionSymbol *target_function_symbol = requireTargetFunctionSymbol(
          source_function_reference->get_symbol(), target_expression_scope);
      target_function_reference->set_symbol(target_function_symbol);
      if (target_function_reference->get_symbol() != target_function_symbol ||
          target_function_reference->get_type() !=
              target_function_symbol->get_type()) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-decay]: "
                "target-reference=%p symbol=%p type=%p expected-type=%p "
                "did not bind the exact target-file function identity\n",
                static_cast<void *>(target_function_reference),
                static_cast<void *>(target_function_reference->get_symbol()),
                static_cast<void *>(target_function_reference->get_type()),
                static_cast<void *>(target_function_symbol->get_type()));
        ROSE_ABORT();
      }
      target_expression_type =
          SageBuilder::buildPointerType(target_function_reference->get_type());
      SgPointerType *target_pointer = isSgPointerType(target_expression_type);
      if (target_pointer == NULL || target_pointer->get_base_type() !=
                                        target_function_reference->get_type()) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cross-output-function-decay]: "
                "target-reference=%p produced non-exact pointer type=%p\n",
                static_cast<void *>(target_function_reference),
                static_cast<void *>(target_expression_type));
        ROSE_ABORT();
      }
    } else {
      target_expression_type =
          isSgSizeOfOp(const_cast<SgExpression *>(source_expression)) != NULL ||
                  isSgAlignOfOp(
                      const_cast<SgExpression *>(source_expression)) != NULL
              ? SageInterface::requireTargetSizeType(target_expression_scope)
              : translateCrossOutputType(source_expression_type,
                                         target_expression_scope,
                                         source_expression, target_expression,
                                         "explicit-expression");
    }
    if (target_this != NULL) {
      target_this->set_expression_type(target_expression_type);
    } else {
      target_expression->set_explicitly_stored_type(target_expression_type);
    }
    SgType *published_expression_type = target_this != NULL
                                            ? target_this->get_expression_type()
                                            : target_expression->get_type();
    if (published_expression_type != target_expression_type) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cross-output-type-map]: "
              "expression=%p/%s rejected target type=%p published=%p\n",
              static_cast<void *>(target_expression),
              target_expression->class_name().c_str(),
              static_cast<void *>(target_expression_type),
              static_cast<void *>(published_expression_type));
      ROSE_ABORT();
    }
  }
  SageInterface::rebindVariableReferencesAfterMove(new_outlined_function);

  // The host finds a kernel by its name and needs no declaration of it, whose
  // parameters could have types that are declared further down.
  if (outlined_func->get_functionModifier().isCudaKernel()) {
    if (target_outlined_source_function.erase(outlined_func) != 1)
      failOutlinedClauseRecord(
          "lost its exact source-function anchor at commit", outlined_func,
          source_function);
    retireOutlinedFunctionSyntaxType(outlined_func);
    removeFunctions(original_scope, {outlined_func});
    return new_outlined_function;
  }

  // Preserve one real lexical extern prototype in the source translation
  // unit. Generated functions can already have a source-owned canonical
  // declaration plus auxiliary family members; other producers start with an
  // auxiliary canonical. Retire only the non-output family members, and create
  // a lexical canonical exactly when none exists.
  SgFunctionDeclaration *source_canonical =
      isSgFunctionDeclaration(outlined_func->get_firstNondefiningDeclaration());
  SgAuxiliaryDeclarationList *source_auxiliary_owner =
      original_scope->get_auxiliary_declarations();
  const bool canonical_is_source_owned =
      source_canonical != NULL &&
      source_canonical->get_parent() == original_scope &&
      original_scope->statementExistsInScope(source_canonical);
  const bool canonical_is_auxiliary_owned =
      source_canonical != NULL && source_auxiliary_owner != NULL &&
      source_auxiliary_owner->get_parent() == original_scope &&
      source_canonical->get_parent() == source_auxiliary_owner &&
      std::count(source_auxiliary_owner->get_declarations().begin(),
                 source_auxiliary_owner->get_declarations().end(),
                 source_canonical) == 1;
  SgFunctionSymbol *source_symbol =
      source_canonical != NULL
          ? isSgFunctionSymbol(
                original_scope->find_symbol_from_declaration(source_canonical))
          : NULL;
  std::vector<SgFunctionDeclaration *> obsolete_source_family;
  if (source_auxiliary_owner != NULL) {
    for (SgDeclarationStatement *declaration :
         source_auxiliary_owner->get_declarations()) {
      SgFunctionDeclaration *family_member =
          isSgFunctionDeclaration(declaration);
      if (family_member != NULL &&
          (family_member == source_canonical ||
           family_member->get_firstNondefiningDeclaration() ==
               source_canonical)) {
        obsolete_source_family.push_back(family_member);
      }
    }
  }
  if (source_canonical == nullptr ||
      canonical_is_source_owned == canonical_is_auxiliary_owned ||
      source_canonical->get_scope() != original_scope ||
      source_canonical->get_firstNondefiningDeclaration() != source_canonical ||
      source_canonical->get_definingDeclaration() != outlined_func ||
      source_symbol == NULL ||
      source_symbol->get_symbol_basis() != source_canonical) {
    fprintf(
        stderr,
        "REX_OMP_LOWERING_INVARIANT[source-extern-family]: canonical=%p "
        "parent=%p expected-scope=%p source-owned=%d "
        "auxiliary-owned=%d first=%p defining=%p expected-defining=%p "
        "symbol=%p symbol-basis=%p auxiliary-members=%zu\n",
        static_cast<void *>(source_canonical),
        static_cast<void *>(
            source_canonical != NULL ? source_canonical->get_parent() : NULL),
        static_cast<void *>(original_scope), canonical_is_source_owned ? 1 : 0,
        canonical_is_auxiliary_owned ? 1 : 0,
        static_cast<void *>(
            source_canonical != NULL
                ? source_canonical->get_firstNondefiningDeclaration()
                : NULL),
        static_cast<void *>(source_canonical != NULL
                                ? source_canonical->get_definingDeclaration()
                                : NULL),
        static_cast<void *>(outlined_func), static_cast<void *>(source_symbol),
        static_cast<void *>(
            source_symbol != NULL ? source_symbol->get_symbol_basis() : NULL),
        obsolete_source_family.size());
    failOutlinedClauseRecord("has no exact original-file declaration",
                             outlined_func, source_canonical);
  }
  for (SgFunctionDeclaration *family_member : obsolete_source_family) {
    if (family_member->get_parent() != source_auxiliary_owner ||
        family_member->get_scope() != original_scope ||
        family_member->get_definingDeclaration() != outlined_func ||
        (family_member != source_canonical &&
         family_member->get_firstNondefiningDeclaration() !=
             source_canonical)) {
      failOutlinedClauseRecord("has a malformed source auxiliary family",
                               family_member, source_canonical);
    }
  }

  SgFunctionDeclaration *extern_header = source_canonical;
  if (canonical_is_auxiliary_owned) {
    // The prototype is written in the host file, so it carries the outlined
    // function's written parameter types along with its semantic ones.
    extern_header = SageBuilder::buildNondefiningFunctionDeclaration(
        SageBuilder::function_declaration_ownership::
            sourceLexicalCanonicalReplacementBefore(
                original_scope, source_insertion_anchor, source_canonical),
        outlined_func, original_scope);
  }
  if (extern_header == NULL ||
      (canonical_is_auxiliary_owned && extern_header == source_canonical) ||
      extern_header->get_parent() != original_scope ||
      extern_header->get_scope() != original_scope ||
      extern_header->get_firstNondefiningDeclaration() != extern_header ||
      extern_header->get_definingDeclaration() != outlined_func ||
      outlined_func->get_firstNondefiningDeclaration() != extern_header ||
      source_symbol->get_symbol_basis() != extern_header) {
    failOutlinedClauseRecord("failed to publish one exact source extern family",
                             extern_header, source_canonical);
  }
  extern_header->set_linkage(outlined_func->get_linkage());
  extern_header->get_declarationModifier().get_storageModifier().setExtern();

  for (SgFunctionDeclaration *family_member : obsolete_source_family) {
    if (!SageBuilder::detachAuxiliaryDeclaration(original_scope,
                                                 family_member) ||
        family_member->get_parent() != NULL) {
      failOutlinedClauseRecord("failed to detach obsolete source canonical",
                               family_member, extern_header);
    }
    family_member->set_firstNondefiningDeclaration(family_member);
    family_member->set_definingDeclaration(NULL);
  }
  for (SgFunctionDeclaration *family_member : obsolete_source_family) {
    Outliner::forgetCaptures(family_member);
    SageInterface::discardAST(family_member);
  }

  // remove the outlined function in the original file and perform post
  // processing later once the outlined-file transformations are complete
  removeStatement(outlined_func);
  extern_header->set_definingDeclaration(NULL);
  SgSourceFile *original_file = isSgSourceFile(original_scope->get_parent());
  if (original_file == NULL) {
    failOutlinedClauseRecord("source scope has no exact source-file owner",
                             original_scope, outlined_func);
  }
  retireOutlinedFunctionSyntaxType(outlined_func);
  SageInterface::discardAST(outlined_func);
  if (extern_header->get_firstNondefiningDeclaration() != extern_header ||
      extern_header->get_definingDeclaration() != NULL ||
      extern_header->get_parent() != original_scope ||
      extern_header->get_scope() != original_scope ||
      source_symbol->get_symbol_basis() != extern_header) {
    failOutlinedClauseRecord("source extern family changed after exact move",
                             extern_header, new_outlined_function);
  }
  if (target_outlined_source_function.erase(outlined_func) != 1) {
    failOutlinedClauseRecord("lost its exact source-function anchor at commit",
                             outlined_func, source_function);
  }
  return new_outlined_function;
}

static SgSourceFile *
generate_outlined_function_file(SgFunctionDeclaration *outlined_func,
                                std::string file_extension) {

  // prepare the required information of original file
  std::string original_name = outlined_func->get_name().getString();
  SgBasicBlock *function_block = outlined_func->get_definition()->get_body();
  SgSourceFile *new_file = NULL;
  SgFile *cur_file = getEnclosingNode<SgFile>(outlined_func);
  std::string original_file_name = StringUtility::stripFileSuffixFromFileName(
      StringUtility::stripPathFromFileName(
          cur_file->get_file_info()->get_filenameString()));
  if (file_extension == "") {
    file_extension = StringUtility::fileNameSuffix(
        cur_file->get_file_info()->get_filenameString());
  };

  // create a new file with all the function declaration and preprocessing
  // information of the original file
  ROSE_ASSERT(target_outlined_function_list != nullptr);
  new_file = Outliner::getLibSourceFile(function_block,
                                        *target_outlined_function_list);
  ROSE_ASSERT(new_file != NULL);
  if (file_extension != "cu")
    // The file starts as a copy of the source.  The functions that wait for
    // their move to the file for the device have no place in it.
    removeFunctions(new_file->get_globalScope(),
                    *target_outlined_function_list);
  // reset the name of new outlined function file
  std::string new_file_name =
      "rex_lib_" + original_file_name + "." + file_extension;
  SageBuilder::rebindCopiedSourceFilePhysicalIdentity(new_file, new_file_name);
  new_file->set_unparse_output_filename(new_file_name);
  // Outlined files are synthesized/renamed after parsing, so token-stream
  // mappings from the original source are not valid for them.
  new_file->set_unparse_tokens(false);

  // insert REX runtime header to the new file
  SgGlobal *new_scope = new_file->get_globalScope();
  bool inserted_header = false;
  if (file_extension == "cu") {
    SageInterface::insertHeader(new_file, "rex_nvidia.h",
                                /*isSystemHeader=*/false,
                                /*asLastHeader=*/true);
    inserted_header = true;
  } else {
    SageInterface::insertHeader(new_file, "rex_kmp.h",
                                /*isSystemHeader=*/false,
                                /*asLastHeader=*/true);
    inserted_header = true;
  }
  if (inserted_header) {
    new_file->set_processedToIncludeCppDirectivesAndComments(true);
  }

  if (file_extension == "cu") {
    rewriteCudaSiblingIncludesInOutlinedFile(
        new_file,
        std::filesystem::path(cur_file->get_file_info()->get_filenameString()));
  }

  OmpSupport::declareFunctionsExternally(new_file);
  OmpSupport::declareVariablesExternally(new_file);
  OmpSupport::declareInstancesExternally(new_file);
  if (file_extension == "cu") {
    // CUDA builtin dimensions are generated semantic declarations, so the
    // parsed output-file seed cannot contain them.  Publish the complete typed
    // runtime identity set actually produced in the source translation unit,
    // then assign every destination declaration the exact translated source
    // type before moved expressions are rebound.
    SgGlobal *source_scope = getGlobalScope(outlined_func);
    if (source_scope == NULL) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[cuda-runtime-output-owner]: "
              "outlined function=%p has no exact source global scope\n",
              static_cast<void *>(outlined_func));
      ROSE_ABORT();
    }
    (void)getCudaBuiltinDimensionType(new_scope);
    const CudaBuiltinDimensionVariable runtime_dimensions[] = {
        CudaBuiltinDimensionVariable::block_dim,
        CudaBuiltinDimensionVariable::block_index,
        CudaBuiltinDimensionVariable::grid_dim,
        CudaBuiltinDimensionVariable::thread_index};
    for (CudaBuiltinDimensionVariable dimension : runtime_dimensions) {
      const SgName name(getCudaBuiltinDimensionVariableName(dimension));
      SgVariableSymbol *source_symbol =
          source_scope->lookup_variable_symbol(name);
      if (source_symbol == NULL) {
        continue;
      }
      SgInitializedName *source_name = source_symbol->get_declaration();
      SgVariableSymbol *target_symbol =
          getCudaBuiltinDimensionVariableSymbol(dimension, new_scope);
      SgInitializedName *target_name = target_symbol->get_declaration();
      SgType *target_type = source_name != NULL
                                ? SageBuilder::getTargetFileType(
                                      source_name->get_type(), new_scope)
                                : NULL;
      if (source_name == NULL || source_name->get_scope() != source_scope ||
          target_name == NULL || target_name->get_scope() != new_scope ||
          target_type == NULL) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cuda-runtime-output-owner]: "
                "runtime dimension=%s source=%p target=%p type=%p has no "
                "exact cross-output identity\n",
                name.str(), static_cast<void *>(source_name),
                static_cast<void *>(target_name),
                static_cast<void *>(target_type));
        ROSE_ABORT();
      }
      target_name->set_type(target_type);
      if (target_name->get_type() != target_type) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[cuda-runtime-output-owner]: "
                "runtime dimension=%s rejected exact target type=%p\n",
                name.str(), static_cast<void *>(target_type));
        ROSE_ABORT();
      }
    }
  }

  return new_file;
}

static void post_processing(SgSourceFile *file) {
  // Each deletion searches the whole AST for references.
  SageInterface::DeletionBatch discarded;
  SgSourceFile *new_file = NULL;

  // handle the outlined functions for NVIDIA GPU
  if (target_outlined_function_list->size() > 0) {
    // create a new file
    new_file = generate_outlined_function_file(
        target_outlined_function_list->at(0), "cu");
    SgGlobal *new_scope = new_file->get_globalScope();
    SgFile *cur_file =
        getEnclosingNode<SgFile>(target_outlined_function_list->at(0));
    std::string file_extension = StringUtility::fileNameSuffix(
        cur_file->get_file_info()->get_filenameString());

    bool needs_c_linkage_block =
        CommandlineProcessing::isCFileNameSuffix(file_extension) ||
        CommandlineProcessing::isCppFileNameSuffix(file_extension);
    if (needs_c_linkage_block) {
      SgClinkageStartStatement *c_linkage_start =
          new SgClinkageStartStatement();
      c_linkage_start->set_languageSpecifier("C");
      c_linkage_start->set_definingDeclaration(c_linkage_start);
      c_linkage_start->set_firstNondefiningDeclaration(c_linkage_start);
      setOneSourcePositionForTransformation(c_linkage_start);
      appendStatement(c_linkage_start, new_scope);
    }

    // A generated target function can call another generated target function
    // (for example, a target region containing a parallel loop).  Publish
    // callees first so every cross-output reference resolves to an exact
    // target-file declaration.  Reverse insertion order was only an incidental
    // approximation of this dependency and fails when nested lowering records
    // the callee before the caller.
    const size_t outlined_count = target_outlined_function_list->size();
    std::unordered_map<SgFunctionDeclaration *, size_t> outlined_family_owner;
    std::vector<std::set<size_t>> outlined_dependencies(outlined_count);
    for (size_t index = 0; index < outlined_count; ++index) {
      SgFunctionDeclaration *function =
          target_outlined_function_list->at(index);
      SgFunctionDeclaration *canonical =
          function != NULL ? isSgFunctionDeclaration(
                                 function->get_firstNondefiningDeclaration())
                           : NULL;
      if (function == NULL || function->get_definition() == NULL ||
          canonical == NULL ||
          canonical->get_definingDeclaration() != function) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[target-function-order]: "
                "index=%zu function=%p canonical=%p has no exact generated "
                "declaration family\n",
                index, static_cast<void *>(function),
                static_cast<void *>(canonical));
        ROSE_ABORT();
      }
      for (SgFunctionDeclaration *member : {function, canonical}) {
        const auto inserted = outlined_family_owner.emplace(member, index);
        if (!inserted.second && inserted.first->second != index) {
          fprintf(stderr,
                  "REX_OMP_LOWERING_INVARIANT[target-function-order]: "
                  "declaration=%p belongs to generated functions %zu and "
                  "%zu\n",
                  static_cast<void *>(member), inserted.first->second, index);
          ROSE_ABORT();
        }
      }
    }
    for (size_t caller_index = 0; caller_index < outlined_count;
         ++caller_index) {
      SgFunctionDeclaration *caller =
          target_outlined_function_list->at(caller_index);
      Rose_STL_Container<SgNode *> references =
          NodeQuery::querySubTree(caller, V_SgFunctionRefExp);
      for (SgNode *node : references) {
        SgFunctionRefExp *reference = isSgFunctionRefExp(node);
        SgFunctionSymbol *symbol =
            reference != NULL ? reference->get_symbol() : NULL;
        SgFunctionDeclaration *declaration =
            symbol != NULL ? symbol->get_declaration() : NULL;
        SgFunctionDeclaration *canonical =
            declaration != NULL
                ? isSgFunctionDeclaration(
                      declaration->get_firstNondefiningDeclaration())
                : NULL;
        SgFunctionDeclaration *defining =
            declaration != NULL ? isSgFunctionDeclaration(
                                      declaration->get_definingDeclaration())
                                : NULL;
        std::optional<size_t> callee_index;
        for (SgFunctionDeclaration *member :
             {declaration, canonical, defining}) {
          const auto found = outlined_family_owner.find(member);
          if (found == outlined_family_owner.end()) {
            continue;
          }
          if (callee_index && *callee_index != found->second) {
            fprintf(stderr,
                    "REX_OMP_LOWERING_INVARIANT[target-function-order]: "
                    "reference=%p resolves to competing generated functions "
                    "%zu and %zu\n",
                    static_cast<void *>(reference), *callee_index,
                    found->second);
            ROSE_ABORT();
          }
          callee_index = found->second;
        }
        if (callee_index && *callee_index != caller_index)
          outlined_dependencies[caller_index].insert(*callee_index);
      }
    }

    std::vector<unsigned char> visit_state(outlined_count, 0);
    std::vector<SgFunctionDeclaration *> ordered_outlined_functions;
    ordered_outlined_functions.reserve(outlined_count);
    std::function<void(size_t)> visit_function = [&](size_t index) {
      if (visit_state[index] == 2)
        return;
      if (visit_state[index] == 1) {
        fprintf(stderr,
                "REX_OMP_LOWERING_INVARIANT[target-function-order]: "
                "generated target call graph contains a cycle through "
                "function=%p name=%s\n",
                static_cast<void *>(target_outlined_function_list->at(index)),
                target_outlined_function_list->at(index)
                    ->get_name()
                    .getString()
                    .c_str());
        ROSE_ABORT();
      }
      visit_state[index] = 1;
      for (size_t dependency : outlined_dependencies[index])
        visit_function(dependency);
      visit_state[index] = 2;
      ordered_outlined_functions.push_back(
          target_outlined_function_list->at(index));
    };
    for (size_t index = 0; index < outlined_count; ++index)
      visit_function(index);
    if (ordered_outlined_functions.size() != outlined_count) {
      fprintf(stderr,
              "REX_OMP_LOWERING_INVARIANT[target-function-order]: ordered "
              "%zu of %zu generated functions\n",
              ordered_outlined_functions.size(), outlined_count);
      ROSE_ABORT();
    }

    // Move the outlined functions in their proved dependency order.
    for (SgFunctionDeclaration *outlined_function :
         ordered_outlined_functions) {
      // set up an omp target parameter for each generated CUDA kernel
      // the naming pattern is "<kernel name>_exec_mode"
      SgType *kernel_exec_mode_type = buildCharType();
      SgVariableDeclaration *kernel_exec_mode_decl = buildVariableDeclaration(
          outlined_function->get_name().getString() + "_exec_mode",
          kernel_exec_mode_type,
          buildAssignInitializer(buildIntVal(0), kernel_exec_mode_type),
          new_scope);
      SgStorageModifier &kernel_exec_mode_modifier =
          kernel_exec_mode_decl->get_declarationModifier()
              .get_storageModifier();
      kernel_exec_mode_modifier.setCudaGlobal();
      appendStatement(kernel_exec_mode_decl, new_scope);

      move_outlined_function(outlined_function, new_file);
    }

    if (needs_c_linkage_block) {
      SgClinkageEndStatement *c_linkage_end = new SgClinkageEndStatement();
      c_linkage_end->set_languageSpecifier("C");
      c_linkage_end->set_definingDeclaration(c_linkage_end);
      c_linkage_end->set_firstNondefiningDeclaration(c_linkage_end);
      setOneSourcePositionForTransformation(c_linkage_end);
      appendStatement(c_linkage_end, new_scope);
    }
  };

  if (cpu_outlined_file != nullptr)
    OmpSupport::shareStatics(file, cpu_outlined_file);

  if (new_file != NULL) {
    removeOpenMPPragmaDeclarations(new_file);
    AstPostProcessing(new_file);
  };
  removeOpenMPPragmaDeclarations(file);
  AstPostProcessing(file);
};
