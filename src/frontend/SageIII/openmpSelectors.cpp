#include "sage3basic.h"

#include "openmpSelectors.h"

#include "openMPConstantInteger.h"
#include "openmpDirectives.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "sageBuilder.h"

#include <iostream>
#include <string>

namespace {

using Kind = SgOmpClause::omp_context_trait_selector_kind_enum;

template <typename Node> Node *positioned(Node *node) {
  SageInterface::setOneSourcePositionForTransformation(node);
  return node;
}

Kind selectorKind(RoupOmpSelectorNameListKind kind) {
  switch (kind) {
  case ROUP_OMP_SELECTOR_NAME_LIST_KIND_KIND:
    return SgOmpClause::e_omp_context_trait_kind;
  case ROUP_OMP_SELECTOR_NAME_LIST_KIND_ISA:
    return SgOmpClause::e_omp_context_trait_isa;
  case ROUP_OMP_SELECTOR_NAME_LIST_KIND_ARCH:
    return SgOmpClause::e_omp_context_trait_arch;
  case ROUP_OMP_SELECTOR_NAME_LIST_KIND_VENDOR:
    return SgOmpClause::e_omp_context_trait_vendor;
  case ROUP_OMP_SELECTOR_NAME_LIST_KIND_EXTENSION:
    return SgOmpClause::e_omp_context_trait_extension;
  }
  ROSE_ABORT();
}

SgOmpClause::omp_when_context_kind_enum
deviceKind(RoupOmpSelectorDeviceKind kind) {
  switch (kind) {
  case ROUP_OMP_SELECTOR_DEVICE_KIND_HOST:
    return SgOmpClause::e_omp_when_context_kind_host;
  case ROUP_OMP_SELECTOR_DEVICE_KIND_NO_HOST:
    return SgOmpClause::e_omp_when_context_kind_nohost;
  case ROUP_OMP_SELECTOR_DEVICE_KIND_ANY:
    return SgOmpClause::e_omp_when_context_kind_any;
  case ROUP_OMP_SELECTOR_DEVICE_KIND_CPU:
    return SgOmpClause::e_omp_when_context_kind_cpu;
  case ROUP_OMP_SELECTOR_DEVICE_KIND_GPU:
    return SgOmpClause::e_omp_when_context_kind_gpu;
  case ROUP_OMP_SELECTOR_DEVICE_KIND_FPGA:
    return SgOmpClause::e_omp_when_context_kind_fpga;
  }
  ROSE_ABORT();
}

SgOmpClause::omp_when_context_vendor_enum
contextVendor(RoupOmpSelectorVendor vendor) {
  switch (vendor) {
  case ROUP_OMP_SELECTOR_VENDOR_AMD:
    return SgOmpClause::e_omp_when_context_vendor_amd;
  case ROUP_OMP_SELECTOR_VENDOR_ARM:
    return SgOmpClause::e_omp_when_context_vendor_arm;
  case ROUP_OMP_SELECTOR_VENDOR_BSC:
    return SgOmpClause::e_omp_when_context_vendor_bsc;
  case ROUP_OMP_SELECTOR_VENDOR_CRAY:
    return SgOmpClause::e_omp_when_context_vendor_cray;
  case ROUP_OMP_SELECTOR_VENDOR_FUJITSU:
    return SgOmpClause::e_omp_when_context_vendor_fujitsu;
  case ROUP_OMP_SELECTOR_VENDOR_GNU:
    return SgOmpClause::e_omp_when_context_vendor_gnu;
  case ROUP_OMP_SELECTOR_VENDOR_IBM:
    return SgOmpClause::e_omp_when_context_vendor_ibm;
  case ROUP_OMP_SELECTOR_VENDOR_INTEL:
    return SgOmpClause::e_omp_when_context_vendor_intel;
  case ROUP_OMP_SELECTOR_VENDOR_LLVM:
    return SgOmpClause::e_omp_when_context_vendor_llvm;
  case ROUP_OMP_SELECTOR_VENDOR_NVIDIA:
    return SgOmpClause::e_omp_when_context_vendor_nvidia;
  case ROUP_OMP_SELECTOR_VENDOR_PGI:
    return SgOmpClause::e_omp_when_context_vendor_pgi;
  case ROUP_OMP_SELECTOR_VENDOR_TI:
    return SgOmpClause::e_omp_when_context_vendor_ti;
  }
  ROSE_ABORT();
}

class Selectors {
public:
  explicit Selectors(const OpenMPClauses &clauses) : clauses_(clauses) {}

  SgOmpContextSelectorSet *buildSet(const RoupOmpSelectorEntry &tree) const;

private:
  SgOmpContextSelector *build(Kind kind, const RoupExpr *score = nullptr) const;
  SgOmpContextSelector *build(const RoupOmpSelectorNameListTrait &tree,
                              const RoupExpr *score) const;
  SgOmpContextSelector *build(const RoupOmpSelectorExtensionTrait &tree,
                              const RoupExpr *score) const;
  SgOmpContextSelector *build(const RoupOmpSelectorDeviceTrait &tree) const;
  SgOmpContextSelector *
  build(const RoupOmpSelectorImplementationTrait &tree) const;

  SgOmpContextSelectorProperty *addProperty(SgOmpContextSelector *selector) const;
  void addExpression(SgOmpContextSelector *selector,
                     SgExpression *expression) const;
  void addValue(SgOmpContextSelector *selector,
                const RoupOmpSelectorTraitValue &tree) const;
  void addRequirement(SgOmpContextSelector *selector,
                      const RoupRequireModifier &tree,
                      const RoupExpr *required) const;

  const OpenMPClauses &clauses_;
};

SgOmpContextSelector *Selectors::build(Kind kind, const RoupExpr *score) const {
  auto *selector = positioned(new SgOmpContextSelector(kind));
  if (score == nullptr)
    return selector;
  SgExpression *value = clauses_.expressions().build(*score);
  const auto fail = [&](const char *reason) {
    std::cerr << "REX_OMP_SEMANTIC[variant-score]: score '"
              << clauses_.expressions().spelling(score->span) << "' is not "
              << reason << '\n';
    ROSE_ABORT();
  };
  SgType *type = Rose::AST::unspelledType(value->get_type());
  if (!SageInterface::isStrictIntegerType(type) && !isSgEnumType(type))
    fail("an integer expression");
  if (!Rose::OpenMP::isNonnegativeConstantInteger(value))
    fail("a non-negative constant integer expression");
  selector->set_score(value);
  value->set_parent(selector);
  return selector;
}

SgOmpContextSelectorProperty *
Selectors::addProperty(SgOmpContextSelector *selector) const {
  auto *property = positioned(new SgOmpContextSelectorProperty());
  selector->get_properties().push_back(property);
  property->set_parent(selector);
  return property;
}

void Selectors::addExpression(SgOmpContextSelector *selector,
                              SgExpression *expression) const {
  SgOmpContextSelectorProperty *property = addProperty(selector);
  property->set_expression(expression);
  expression->set_parent(property);
}

void Selectors::addValue(SgOmpContextSelector *selector,
                         const RoupOmpSelectorTraitValue &tree) const {
  switch (tree.tag) {
  case ROUP_OMP_SELECTOR_TRAIT_VALUE_IDENTIFIER:
    addExpression(selector, buildOpenMPName(stringOf(tree.identifier)));
    return;
  case ROUP_OMP_SELECTOR_TRAIT_VALUE_STRING_LITERAL:
    addExpression(selector, buildOpenMPSource(spellingOf(tree.string_literal)));
    return;
  case ROUP_OMP_SELECTOR_TRAIT_VALUE_DEVICE_KIND:
    addProperty(selector)->set_context_kind(deviceKind(tree.device_kind.kind));
    return;
  case ROUP_OMP_SELECTOR_TRAIT_VALUE_VENDOR:
    addProperty(selector)->set_context_vendor(
        contextVendor(tree.vendor.vendor));
    return;
  }
  ROSE_ABORT();
}

void Selectors::addRequirement(SgOmpContextSelector *selector,
                               const RoupRequireModifier &tree,
                               const RoupExpr *required) const {
  SgOmpContextSelectorProperty *property = addProperty(selector);
  switch (tree.tag) {
  case ROUP_REQUIRE_MODIFIER_REVERSE_OFFLOAD:
    property->set_requires_kind(
        SgOmpClause::e_omp_requires_property_reverse_offload);
    break;
  case ROUP_REQUIRE_MODIFIER_UNIFIED_ADDRESS:
    property->set_requires_kind(
        SgOmpClause::e_omp_requires_property_unified_address);
    break;
  case ROUP_REQUIRE_MODIFIER_UNIFIED_SHARED_MEMORY:
    property->set_requires_kind(
        SgOmpClause::e_omp_requires_property_unified_shared_memory);
    break;
  case ROUP_REQUIRE_MODIFIER_DYNAMIC_ALLOCATORS:
    property->set_requires_kind(
        SgOmpClause::e_omp_requires_property_dynamic_allocators);
    break;
  case ROUP_REQUIRE_MODIFIER_SELF_MAPS:
    property->set_requires_kind(SgOmpClause::e_omp_requires_property_self_maps);
    break;
  case ROUP_REQUIRE_MODIFIER_DEVICE_SAFESYNC:
    property->set_requires_kind(
        SgOmpClause::e_omp_requires_property_device_safesync);
    break;
  case ROUP_REQUIRE_MODIFIER_ATOMIC_DEFAULT_MEM_ORDER:
    property->set_requires_kind(
        SgOmpClause::e_omp_requires_property_atomic_default_mem_order);
    property->set_requires_atomic_default_mem_order(
        defaultMemoryOrder(tree.atomic_default_mem_order));
    break;
  case ROUP_REQUIRE_MODIFIER_IMPLEMENTATION_DEFINED:
    property->set_requires_kind(
        SgOmpClause::e_omp_requires_property_implementation_defined);
    property->set_requires_extension(
        SgName(stringOf(tree.implementation_defined)));
    break;
  }
  if (required == nullptr)
    return;
  SgExpression *expression = clauses_.expressions().build(*required);
  property->set_requires_expression(expression);
  expression->set_parent(property);
}

SgOmpContextSelector *
Selectors::build(const RoupOmpSelectorNameListTrait &tree,
                 const RoupExpr *score) const {
  SgOmpContextSelector *selector = build(selectorKind(tree.kind), score);
  for (size_t index = 0; index < tree.properties.count; ++index)
    addValue(selector, tree.properties.items[index]);
  return selector;
}

SgOmpContextSelector *
Selectors::build(const RoupOmpSelectorExtensionTrait &tree,
                 const RoupExpr *score) const {
  SgOmpContextSelector *selector =
      build(SgOmpClause::e_omp_context_trait_implementation_user, score);
  selector->set_implementation_defined_name(stringOf(tree.name));
  for (size_t index = 0; index < tree.properties.count; ++index) {
    const RoupOmpSelectorExtensionProperty &property =
        tree.properties.items[index];
    switch (property.tag) {
    case ROUP_OMP_SELECTOR_EXTENSION_PROPERTY_NAME:
      addValue(selector, property.name);
      break;
    case ROUP_OMP_SELECTOR_EXTENSION_PROPERTY_CALL:
      // Only its implementation knows what it means.
      addExpression(selector, buildOpenMPSource(clauses_.expressions().spelling(
                                  property.call.span)));
      break;
    case ROUP_OMP_SELECTOR_EXTENSION_PROPERTY_CONSTANT_INTEGER:
      addExpression(selector,
                    clauses_.expressions().build(property.constant_integer));
      break;
    }
  }
  return selector;
}

SgOmpContextSelector *
Selectors::build(const RoupOmpSelectorDeviceTrait &tree) const {
  switch (tree.tag) {
  case ROUP_OMP_SELECTOR_DEVICE_TRAIT_NAME_LIST:
    return build(tree.name_list, nullptr);
  case ROUP_OMP_SELECTOR_DEVICE_TRAIT_DEVICE_NUM: {
    auto *selector = build(SgOmpClause::e_omp_context_trait_device_num);
    addExpression(selector, clauses_.expressions().build(tree.device_num));
    return selector;
  }
  case ROUP_OMP_SELECTOR_DEVICE_TRAIT_UID: {
    auto *selector = build(SgOmpClause::e_omp_context_trait_uid);
    addValue(selector, tree.uid);
    return selector;
  }
  case ROUP_OMP_SELECTOR_DEVICE_TRAIT_EXTENSION:
    return build(tree.extension, nullptr);
  }
  ROSE_ABORT();
}

SgOmpContextSelector *
Selectors::build(const RoupOmpSelectorImplementationTrait &tree) const {
  const RoupOmpSelectorImplementationTraitKind &kind = tree.kind;
  switch (kind.tag) {
  case ROUP_OMP_SELECTOR_IMPLEMENTATION_TRAIT_KIND_NAME_LIST:
    return build(kind.name_list, tree.score);
  case ROUP_OMP_SELECTOR_IMPLEMENTATION_TRAIT_KIND_ATOMIC_DEFAULT_MEM_ORDER: {
    auto *selector = build(
        SgOmpClause::e_omp_context_trait_atomic_default_mem_order, tree.score);
    addProperty(selector)->set_atomic_default_mem_order(
        defaultMemoryOrder(kind.atomic_default_mem_order));
    return selector;
  }
  case ROUP_OMP_SELECTOR_IMPLEMENTATION_TRAIT_KIND_REQUIREMENT:
    // The selector is the requirement itself, without "requires".
    unsupportedInOpenMP("a requirement as an implementation trait");
  case ROUP_OMP_SELECTOR_IMPLEMENTATION_TRAIT_KIND_REQUIRES: {
    auto *selector =
        build(SgOmpClause::e_omp_context_trait_requires, tree.score);
    for (size_t index = 0; index < kind.requires_.count; ++index)
      addRequirement(selector, kind.requires_.items[index].requirement,
                     kind.requires_.items[index].required);
    return selector;
  }
  case ROUP_OMP_SELECTOR_IMPLEMENTATION_TRAIT_KIND_EXTENSION:
    return build(kind.extension, tree.score);
  }
  ROSE_ABORT();
}

SgOmpContextSelectorSet *
Selectors::buildSet(const RoupOmpSelectorEntry &tree) const {
  SgOmpContextSelectorSet *set = nullptr;
  const auto start = [&set](SgOmpClause::omp_context_selector_set_kind_enum
                                kind) {
    set = positioned(new SgOmpContextSelectorSet(kind));
  };
  const auto add = [&set](SgOmpContextSelector *selector) {
    set->get_selectors().push_back(selector);
    selector->set_parent(set);
  };
  switch (tree.tag) {
  case ROUP_OMP_SELECTOR_ENTRY_DEVICE:
    start(SgOmpClause::e_omp_context_selector_set_device);
    for (size_t index = 0; index < tree.device.count; ++index)
      add(build(tree.device.items[index]));
    return set;
  case ROUP_OMP_SELECTOR_ENTRY_TARGET_DEVICE:
    start(SgOmpClause::e_omp_context_selector_set_target_device);
    for (size_t index = 0; index < tree.target_device.count; ++index)
      add(build(tree.target_device.items[index]));
    return set;
  case ROUP_OMP_SELECTOR_ENTRY_IMPLEMENTATION:
    start(SgOmpClause::e_omp_context_selector_set_implementation);
    for (size_t index = 0; index < tree.implementation.count; ++index)
      add(build(tree.implementation.items[index]));
    return set;
  case ROUP_OMP_SELECTOR_ENTRY_USER: {
    start(SgOmpClause::e_omp_context_selector_set_user);
    if (tree.user.condition == nullptr)
      unsupportedInOpenMP("a user selector without a condition");
    auto *selector =
        build(SgOmpClause::e_omp_context_trait_condition, tree.user.score);
    addExpression(selector, clauses_.expressions().build(*tree.user.condition));
    add(selector);
    return set;
  }
  case ROUP_OMP_SELECTOR_ENTRY_CONSTRUCT:
    start(SgOmpClause::e_omp_context_selector_set_construct);
    for (size_t index = 0; index < tree.construct.count; ++index) {
      auto *selector = build(SgOmpClause::e_omp_context_trait_construct);
      SgStatement *construct =
          buildOpenMPVariant(tree.construct.items[index], clauses_);
      selector->set_construct_directive(construct);
      construct->set_parent(selector);
      add(selector);
    }
    return set;
  }
  ROSE_ABORT();
}

} // namespace

SgOmpContextSelectorSetPtrList
buildOpenMPSelectorSets(const RoupOmpSelector &tree,
                        const OpenMPClauses &clauses) {
  const Selectors selectors(clauses);
  SgOmpContextSelectorSetPtrList result;
  for (size_t index = 0; index < tree.entries.count; ++index)
    result.push_back(selectors.buildSet(tree.entries.items[index]));
  return result;
}
