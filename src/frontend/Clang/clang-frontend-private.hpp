
#ifndef _CLANG_FRONTEND_PRIVATE_HPP_
#define _CLANG_FRONTEND_PRIVATE_HPP_

#include "clang-decl-attachment-session.hpp"
#include "clang-expanded-token-order.hpp"
#include "clang-frontend.hpp"
#include "clang-source-qualification.hpp"

#include "Cxx_Grammar.h"
#include "astPostProcessing.h"
#include "sageBuilder.h"
#include "sageInterface.h"
#include "tokenStreamMapping.h"

#include <clang/AST/ASTContext.h>
#include <clang/AST/ASTTypeTraits.h>
#include <clang/AST/DeclCXX.h>
#include <clang/AST/DeclTemplate.h>
#include <clang/AST/ParentMapContext.h>
#include <clang/AST/PrettyPrinter.h>
#include <clang/AST/Type.h>
#include <clang/Basic/CharInfo.h>
#include <clang/Sema/Sema.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace clang {
class CompilerInstance;
class Parser;
} // namespace clang

class SagePreprocessorRecord;

void copyClangFunctionArgumentTypes(const SgFunctionType *source,
                                    SgFunctionParameterTypeList *destination,
                                    const char *context);

bool clangDeclHasBuiltinAttr(const clang::Decl *decl);
// The next type in a written type: what a pointer points to, for example, or
// the operand of typeof
clang::TypeLoc nextWrittenTypeLoc(clang::TypeLoc type_loc);
// The qualifier that a type is written with, also inside a declarator.
clang::NestedNameSpecifierLoc typeLocQualifierLoc(clang::TypeLoc type_loc);
bool clangFunctionDeclIsBuiltinSupportForFrontend(
    const clang::FunctionDecl *decl, const clang::CompilerInstance *ci,
    const SagePreprocessorRecord *preprocessor_record);
void requireClangFunctionDeclSourceProvenanceForFrontend(
    const clang::FunctionDecl *decl, const clang::CompilerInstance *ci,
    const SagePreprocessorRecord *preprocessor_record);
bool clangFrontendDeclarationHasExactCompletedSourceSurfaceOwnership(
    SgDeclarationStatement *declaration);
const clang::Module *clangFrontendImportedNamespaceModule(
    const clang::NamespaceDecl *namespace_decl);

struct ClangOrderedDeclarationProvenance {
  enum class Kind { e_source_lexical, e_canonical_generated_namespace_shell };

  Kind kind;
  const Sg_File_Info *source_start;
  const Sg_File_Info *source_end;
  unsigned int source_order;
};

inline ClangOrderedDeclarationProvenance
requireClangOrderedDeclarationProvenanceForFrontend(
    const SgDeclarationStatement *declaration, const char *context) {
  if (declaration == nullptr) {
    fprintf(stderr,
            "REX_FRONTEND_INVARIANT[ordered-declaration-attachment]: "
            "context=%s requires one nonnull declaration\n",
            context != nullptr ? context : "<unknown>");
    ROSE_ABORT();
  }

  auto has_exact_real_source_start = [](const Sg_File_Info *file_info) {
    return file_info != nullptr && file_info->get_line() > 0 &&
           !file_info->isCompilerGenerated() &&
           !file_info->isFrontendSpecific() &&
           !file_info->isSourcePositionUnavailableInFrontend() &&
           !file_info->isTransformation() && file_info->get_file_id() >= 0;
  };
  auto is_exact_canonical_namespace_shell =
      [&](const SgDeclarationStatement *candidate) {
        SgNamespaceDeclarationStatement *namespace_declaration =
            isSgNamespaceDeclarationStatement(
                const_cast<SgDeclarationStatement *>(candidate));
        if (namespace_declaration == nullptr ||
            namespace_declaration->get_translation_unit_source_order()
                .has_value()) {
          return false;
        }
        SgNamespaceDefinitionStatement *definition =
            namespace_declaration->get_definition();
        if (definition == nullptr ||
            definition->get_parent() != namespace_declaration ||
            definition->get_namespaceDeclaration() != namespace_declaration ||
            !namespace_declaration->has_source_fragments()) {
          return false;
        }
        const SgNamespaceSourceFragment *opening =
            namespace_declaration->get_opening_source_fragment();
        const SgNamespaceSourceFragment *closing =
            namespace_declaration->get_closing_source_fragment();
        return opening != nullptr && closing != nullptr &&
               opening->get_source_form() ==
                   SgNamespaceSourceFragment::
                       e_namespace_source_fragment_canonical_generated &&
               closing->get_source_form() ==
                   SgNamespaceSourceFragment::
                       e_namespace_source_fragment_canonical_generated &&
               !has_exact_real_source_start(opening->get_startOfConstruct()) &&
               !has_exact_real_source_start(closing->get_startOfConstruct());
      };

  const Sg_File_Info *source_start = declaration->get_startOfConstruct();
  const Sg_File_Info *source_end = declaration->get_endOfConstruct();
  const bool has_real_start = has_exact_real_source_start(source_start);
  const bool has_real_end = has_exact_real_source_start(source_end);
  const std::optional<unsigned int> source_order =
      declaration->get_translation_unit_source_order();
  const SgNamespaceDeclarationStatement *source_namespace =
      isSgNamespaceDeclarationStatement(
          const_cast<SgDeclarationStatement *>(declaration));
  const SgNamespaceSourceFragment *first_namespace_fragment =
      source_namespace != nullptr && source_namespace->has_source_fragments()
          ? source_namespace->get_first_opening_source_fragment()
          : nullptr;
  const unsigned int source_occurrence =
      first_namespace_fragment != nullptr
          ? first_namespace_fragment->get_startOfConstruct()
                ->get_source_sequence_number()
          : (source_start != nullptr
                 ? source_start->get_source_sequence_number()
                 : 0);
  if (has_real_start && has_real_end &&
      source_start->get_file_id() == source_end->get_file_id() &&
      (source_start->get_line() < source_end->get_line() ||
       (source_start->get_line() == source_end->get_line() &&
        source_start->get_col() <= source_end->get_col())) &&
      source_order.has_value() && source_occurrence == *source_order) {
    return {ClangOrderedDeclarationProvenance::Kind::e_source_lexical,
            source_start, source_end, *source_order};
  }
  if (!has_real_start && !source_order.has_value() &&
      is_exact_canonical_namespace_shell(declaration)) {
    return {ClangOrderedDeclarationProvenance::Kind::
                e_canonical_generated_namespace_shell,
            nullptr, nullptr, 0};
  }

  std::string declaration_name;
  if (const SgVariableDeclaration *variable = isSgVariableDeclaration(
          const_cast<SgDeclarationStatement *>(declaration))) {
    const SgInitializedNamePtrList &variables = variable->get_variables();
    if (!variables.empty() && variables.front() != nullptr) {
      declaration_name = variables.front()->get_name().str();
    }
  } else if (const SgFunctionDeclaration *function = isSgFunctionDeclaration(
                 const_cast<SgDeclarationStatement *>(declaration))) {
    declaration_name = function->get_name().str();
  } else if (const SgTypedefDeclaration *typedef_declaration =
                 isSgTypedefDeclaration(
                     const_cast<SgDeclarationStatement *>(declaration))) {
    declaration_name = typedef_declaration->get_name().str();
  }
  fprintf(
      stderr,
      "REX_FRONTEND_INVARIANT[ordered-declaration-attachment]: "
      "context=%s declaration=%p type=%s name=%s requires exactly one source "
      "lexical start/order occurrence or one canonical-generated namespace "
      "shell (real-start=%d real-end=%d source-order=%u "
      "source-occurrence=%u)\n",
      context != nullptr ? context : "<unknown>",
      static_cast<const void *>(declaration), declaration->class_name().c_str(),
      declaration_name.c_str(), has_real_start, has_real_end,
      source_order.value_or(0), source_occurrence);
  ROSE_ABORT();
}

void mark_compiler_generated_frontend_specific(SgNode *node);

// An explicit instantiation is translated to a directive that has the
// instantiated declaration.
inline SgNode *explicitlyInstantiatedDeclaration(SgNode *translated) {
  auto *directive = isSgTemplateInstantiationDirectiveStatement(translated);
  return directive != nullptr ? directive->get_declaration() : translated;
}
using ClangTemplateParameterMap =
    std::map<std::pair<unsigned, unsigned>, clang::NamedDecl *>;

class ClangTemplateParameterContextStack {
public:
  using container_type = std::vector<ClangTemplateParameterMap>;
  using reverse_iterator = container_type::reverse_iterator;
  using const_reverse_iterator = container_type::const_reverse_iterator;

  bool empty() const { return contexts_.empty(); }
  std::size_t size() const { return contexts_.size(); }

  ClangTemplateParameterMap &back() { return contexts_.back(); }
  const ClangTemplateParameterMap &back() const { return contexts_.back(); }

  // The parameter in the innermost context that has one with these coordinates
  const clang::NamedDecl *find(unsigned depth, unsigned index) const {
    for (const auto &context : llvm::reverse(contexts_)) {
      const auto found = context.find({depth, index});
      if (found != context.end())
        return found->second;
    }
    return nullptr;
  }

  reverse_iterator rbegin() { return contexts_.rbegin(); }
  reverse_iterator rend() { return contexts_.rend(); }
  const_reverse_iterator rbegin() const { return contexts_.rbegin(); }
  const_reverse_iterator rend() const { return contexts_.rend(); }

  void push_back(ClangTemplateParameterMap context) {
    for (const auto &[coordinate, declaration] : context) {
      ASSERT_not_null(declaration);
    }
    if (next_context_id_ == std::numeric_limits<std::uint64_t>::max()) {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[template-name-context]: exhausted "
              "exact translation context identities\n");
      ROSE_ABORT();
    }
    contexts_.push_back(std::move(context));
    context_ids_.push_back(++next_context_id_);
  }

  void pop_back() {
    if (contexts_.empty() || contexts_.size() != context_ids_.size()) {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[template-name-context]: cannot pop an "
              "empty or unbalanced exact translation context\n");
      ROSE_ABORT();
    }
    contexts_.pop_back();
    context_ids_.pop_back();
  }

  std::uint64_t contextId() const {
    if (contexts_.size() != context_ids_.size()) {
      fprintf(stderr, "REX_FRONTEND_INVARIANT[template-name-context]: exact "
                      "translation context identities are unbalanced\n");
      ROSE_ABORT();
    }
    return context_ids_.empty() ? 0 : context_ids_.back();
  }

private:
  container_type contexts_;
  std::vector<std::uint64_t> context_ids_;
  std::uint64_t next_context_id_ = 0;
};

class ClangDeclTranslationMap {
public:
  using map_type = std::unordered_map<clang::Decl *, SgNode *>;
  // Cache consumers may inspect entries, but every mutation must pass through
  // the indexed operations below so entries_ and reverse_ remain one exact
  // bidirectional relation.
  using iterator = map_type::const_iterator;
  using const_iterator = map_type::const_iterator;

  class Slot {
  public:
    Slot(ClangDeclTranslationMap &owner, clang::Decl *key)
        : owner_(owner), key_(key) {}

    Slot &operator=(SgNode *value) {
      owner_.set(key_, value);
      return *this;
    }

    operator SgNode *() const {
      auto found = owner_.entries_.find(key_);
      return found != owner_.entries_.end() ? found->second : nullptr;
    }

  private:
    ClangDeclTranslationMap &owner_;
    clang::Decl *key_;
  };

  iterator begin() { return entries_.cbegin(); }
  iterator end() { return entries_.cend(); }
  const_iterator begin() const { return entries_.begin(); }
  const_iterator end() const { return entries_.end(); }

  iterator find(clang::Decl *key) { return entries_.find(key); }
  const_iterator find(clang::Decl *key) const { return entries_.find(key); }
  std::size_t count(clang::Decl *key) const { return entries_.count(key); }
  std::size_t size() const { return entries_.size(); }
  bool empty() const { return entries_.empty(); }

  Slot operator[](clang::Decl *key) { return Slot(*this, key); }

  std::pair<iterator, bool> emplace(clang::Decl *key, SgNode *value) {
    auto inserted = entries_.emplace(key, value);
    if (inserted.second) {
      addReverse(key, value);
    }
    return {inserted.first, inserted.second};
  }

  std::pair<iterator, bool>
  insert(const std::pair<clang::Decl *, SgNode *> &entry) {
    return emplace(entry.first, entry.second);
  }

  iterator erase(iterator position) {
    if (position == entries_.end()) {
      fprintf(stderr, "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
                      "cannot erase the end iterator\n");
      ROSE_ABORT();
    }
    removeReverse(position->first, position->second);
    return entries_.erase(position);
  }

  std::size_t erase(clang::Decl *key) {
    auto found = entries_.find(key);
    if (found == entries_.end()) {
      return 0;
    }
    erase(found);
    return 1;
  }

  void set(clang::Decl *key, SgNode *value) {
    auto found = entries_.find(key);
    if (found == entries_.end()) {
      entries_.emplace(key, value);
      addReverse(key, value);
      return;
    }
    if (found->second == value) {
      return;
    }
    removeReverse(key, found->second);
    found->second = value;
    addReverse(key, value);
  }

  void replaceAllAliases(SgNode *old_value, SgNode *new_value,
                         const char *context) {
    if (old_value == nullptr || new_value == nullptr ||
        old_value == new_value || context == nullptr || *context == '\0') {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
              "context=%s cannot replace aliases old=%p new=%p\n",
              context != nullptr ? context : "<null>",
              static_cast<void *>(old_value), static_cast<void *>(new_value));
      ROSE_ABORT();
    }
    auto aliases = reverse_.find(old_value);
    if (aliases == reverse_.end() || aliases->second.empty()) {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
              "context=%s old value=%p has no exact aliases\n",
              context, static_cast<void *>(old_value));
      ROSE_ABORT();
    }
    std::vector<clang::Decl *> keys(aliases->second.begin(),
                                    aliases->second.end());
    reverse_.erase(aliases);
    auto &replacement_aliases = reverse_[new_value];
    for (clang::Decl *key : keys) {
      auto entry = entries_.find(key);
      if (entry == entries_.end() || entry->second != old_value ||
          !replacement_aliases.insert(key).second) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
                "context=%s alias key=%p does not map exactly from %p to %p\n",
                context, static_cast<void *>(key),
                static_cast<void *>(old_value), static_cast<void *>(new_value));
        ROSE_ABORT();
      }
      entry->second = new_value;
    }
  }

  void eraseAllAliases(SgNode *value, const char *context) {
    if (value == nullptr || context == nullptr || *context == '\0') {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
              "context=%s cannot erase aliases for value=%p\n",
              context != nullptr ? context : "<null>",
              static_cast<void *>(value));
      ROSE_ABORT();
    }
    auto aliases = reverse_.find(value);
    if (aliases == reverse_.end() || aliases->second.empty()) {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
              "context=%s value=%p has no exact aliases\n",
              context, static_cast<void *>(value));
      ROSE_ABORT();
    }
    std::vector<clang::Decl *> keys(aliases->second.begin(),
                                    aliases->second.end());
    reverse_.erase(aliases);
    for (clang::Decl *key : keys) {
      auto entry = entries_.find(key);
      if (entry == entries_.end() || entry->second != value) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
                "context=%s alias key=%p does not map to erased value=%p\n",
                context, static_cast<void *>(key), static_cast<void *>(value));
        ROSE_ABORT();
      }
      entries_.erase(entry);
    }
  }

  void validate(const char *context) const {
    if (context == nullptr || *context == '\0') {
      fprintf(stderr, "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
                      "validation requires an exact context\n");
      ROSE_ABORT();
    }
    std::size_t reverse_alias_count = 0;
    for (const auto &entry : reverse_) {
      if (entry.first == nullptr || entry.second.empty()) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
                "context=%s has an empty/null reverse alias family\n",
                context);
        ROSE_ABORT();
      }
      reverse_alias_count += entry.second.size();
      for (clang::Decl *key : entry.second) {
        auto forward = entries_.find(key);
        if (forward == entries_.end() || forward->second != entry.first) {
          fprintf(stderr,
                  "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
                  "context=%s reverse key=%p value=%p has no exact forward "
                  "edge\n",
                  context, static_cast<void *>(key),
                  static_cast<void *>(entry.first));
          ROSE_ABORT();
        }
      }
    }
    std::size_t nonnull_forward_count = 0;
    for (const auto &entry : entries_) {
      if (entry.second == nullptr) {
        continue;
      }
      ++nonnull_forward_count;
      auto aliases = reverse_.find(entry.second);
      if (aliases == reverse_.end() ||
          aliases->second.count(entry.first) != 1) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
                "context=%s forward key=%p value=%p has no exact reverse "
                "edge\n",
                context, static_cast<void *>(entry.first),
                static_cast<void *>(entry.second));
        ROSE_ABORT();
      }
    }
    if (nonnull_forward_count != reverse_alias_count) {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[declaration-translation-index]: "
              "context=%s forward/reverse cardinality=%zu/%zu differs\n",
              context, nonnull_forward_count, reverse_alias_count);
      ROSE_ABORT();
    }
  }

private:
  void addReverse(clang::Decl *key, SgNode *value) {
    if (value != nullptr && !reverse_[value].insert(key).second) {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[declaration-translation-index]: key=%p "
              "was inserted twice for value=%p\n",
              static_cast<void *>(key), static_cast<void *>(value));
      ROSE_ABORT();
    }
  }

  void removeReverse(clang::Decl *key, SgNode *value) {
    if (value == nullptr) {
      return;
    }
    auto aliases = reverse_.find(value);
    if (aliases == reverse_.end() || aliases->second.erase(key) != 1) {
      fprintf(stderr,
              "REX_FRONTEND_INVARIANT[declaration-translation-index]: key=%p "
              "value=%p has no exact reverse edge to remove\n",
              static_cast<void *>(key), static_cast<void *>(value));
      ROSE_ABORT();
    }
    if (aliases->second.empty()) {
      reverse_.erase(aliases);
    }
  }

  map_type entries_;
  std::unordered_map<SgNode *, std::unordered_set<clang::Decl *>> reverse_;
};

std::string buildClangTemplateInstantiationNameForFrontend(
    const std::string &baseName,
    llvm::ArrayRef<clang::TemplateArgument> templateArguments,
    const clang::LangOptions &languageOptions);

struct ClangTemplateInstantiationCacheKey {
  const clang::TemplateDecl *primary_template = nullptr;
  const clang::DeclContext *semantic_owner = nullptr;
  const SgType *aliased_type = nullptr;
  std::vector<clang::TemplateArgument> arguments;
  std::size_t profile_hash = 0;

  bool empty() const { return primary_template == nullptr; }

  bool operator==(const ClangTemplateInstantiationCacheKey &other) const {
    if (primary_template != other.primary_template ||
        semantic_owner != other.semantic_owner ||
        aliased_type != other.aliased_type ||
        arguments.size() != other.arguments.size()) {
      return false;
    }
    for (std::size_t i = 0; i < arguments.size(); ++i) {
      if (!arguments[i].structurallyEquals(other.arguments[i])) {
        return false;
      }
    }
    return true;
  }
};

struct ClangTemplateInstantiationCacheKeyHash {
  std::size_t
  operator()(const ClangTemplateInstantiationCacheKey &key) const noexcept {
    return key.profile_hash;
  }
};

inline void
publishClangTranslationUnitSourceOrder(SgDeclarationStatement *declaration,
                                       unsigned int order) {
  if (declaration == nullptr || order == 0) {
    fprintf(stderr,
            "REX_FRONTEND_INVARIANT[expanded-token-order]: declaration=%p "
            "cannot publish exact order=%u\n",
            static_cast<void *>(declaration), order);
    ROSE_ABORT();
  }
  declaration->initialize_translation_unit_source_order(order);
}

inline std::optional<unsigned int>
getClangTranslationUnitSourceOrder(const SgDeclarationStatement *declaration,
                                   const char *context) {
  if (declaration == nullptr || context == nullptr) {
    fprintf(stderr,
            "REX_FRONTEND_INVARIANT[expanded-token-order]: context=%s "
            "requires a declaration\n",
            context != nullptr ? context : "<null>");
    ROSE_ABORT();
  }
  return declaration->get_translation_unit_source_order();
}

inline bool
constructorInitializerAssociatedClassUnknown(SgType *expression_type) {
  if (expression_type == nullptr) {
    return true;
  }

  SgType *base_type = expression_type->stripType(
      SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_TYPEDEF_TYPE |
      SgType::STRIP_REFERENCE_TYPE | SgType::STRIP_RVALUE_REFERENCE_TYPE);
  if (SgClassType *class_type = isSgClassType(base_type)) {
    return class_type->get_declaration() == nullptr;
  }
  if (SgNonrealType *nonreal_type = isSgNonrealType(base_type)) {
    SgNonrealDecl *nonreal_decl =
        isSgNonrealDecl(nonreal_type->get_declaration());
    return nonreal_decl == nullptr ||
           isSgClassDeclaration(nonreal_decl->get_templateDeclaration()) ==
               nullptr;
  }

  return true;
}

// The number of templates around the template that a parameter belongs to.
// Clang counts the templates around a friend declaration of a class template,
// but the template that it names is declared in a scope of its own.
template <typename Parameter>
int templateParameterDepth(const Parameter *parameter) {
  const int depth = static_cast<int>(parameter->getDepth());
  const auto *record =
      llvm::dyn_cast<clang::CXXRecordDecl>(parameter->getDeclContext());
  const clang::ClassTemplateDecl *declaration =
      record != nullptr ? record->getDescribedClassTemplate() : nullptr;
  if (declaration == nullptr ||
      declaration->getFriendObjectKind() == clang::Decl::FOK_None)
    return depth;
  const auto *scope = llvm::cast<clang::Decl>(declaration->getDeclContext());
  return depth -
         static_cast<int>(declaration->getTemplateParameters()->getDepth()) +
         static_cast<int>(scope->getTemplateDepth());
}

inline std::string
clangTemplateParameterSpelling(const clang::NamedDecl *parameter) {
  ASSERT_not_null(parameter);
  if (const auto *type_parameter =
          llvm::dyn_cast<clang::TemplateTypeParmDecl>(parameter);
      type_parameter != nullptr && type_parameter->isImplicit()) {
    // Clang invents implicit type parameters for auto function parameters.
    // They have typed identity and no source-written template identifier.
    return {};
  }
  return parameter->getNameAsString();
}

// Clang's getTemplateInstantiationPattern() returns the exact pattern
// redeclaration a specialization was instantiated from, which need not be the
// definition.  Consumers of definition-owned pattern state (bodies, parameter
// declarations, members, inline-ness) fetch the definition explicitly, as
// Clang's own callers do; an undefined pattern remains its exact redeclaration.
template <typename Decl>
inline Decl *templateInstantiationPatternDefinition(Decl *pattern) {
  if (pattern == nullptr) {
    return nullptr;
  }
  if (Decl *definition = pattern->getDefinition()) {
    return definition;
  }
  return pattern;
}

inline bool
isInstantiatedConversionOperatorDecl(const clang::CXXConversionDecl *decl) {
  return decl != nullptr &&
         (decl->getTemplateSpecializationArgs() != nullptr ||
          decl->getTemplateInstantiationPattern() != nullptr ||
          decl->getInstantiatedFromMemberFunction() != nullptr);
}

inline const SgTemplateParameterPtrList *
templateParametersForSageDeclarationShared(const SgDeclarationStatement *decl) {
  if (decl == nullptr) {
    return nullptr;
  }
  if (const SgTemplateClassDeclaration *tmpl_class =
          isSgTemplateClassDeclaration(decl)) {
    return &tmpl_class->get_templateParameters();
  }
  if (const SgTemplateFunctionDeclaration *tmpl_func =
          isSgTemplateFunctionDeclaration(decl)) {
    return &tmpl_func->get_templateParameters();
  }
  if (const SgTemplateMemberFunctionDeclaration *tmpl_member =
          isSgTemplateMemberFunctionDeclaration(decl)) {
    return &tmpl_member->get_templateParameters();
  }
  if (const SgTemplateVariableDeclaration *tmpl_var =
          isSgTemplateVariableDeclaration(decl)) {
    return &tmpl_var->get_templateParameters();
  }
  if (const auto *alias = isSgTemplateTypedefDeclaration(decl)) {
    return &alias->get_templateParameters();
  }
  if (const SgTemplateDeclaration *tmpl_decl = isSgTemplateDeclaration(decl)) {
    return &tmpl_decl->get_templateParameters();
  }
  if (const SgNonrealDecl *nonreal_decl = isSgNonrealDecl(decl)) {
    return &nonreal_decl->get_tpl_params();
  }
  return nullptr;
}

inline SgDeclarationStatement *
typedefDeclarationReferenceShared(SgTypedefDeclaration *typedef_decl) {
  if (typedef_decl == nullptr) {
    return nullptr;
  }

  SgType *resolved = typedef_decl->get_base_type();
  while (resolved != nullptr) {
    if (SgModifierType *modifier = isSgModifierType(resolved)) {
      resolved = modifier->get_base_type();
      continue;
    }
    if (SgTypedefType *typedef_type = isSgTypedefType(resolved)) {
      resolved = typedef_type->get_base_type();
      continue;
    }
    break;
  }

  if (SgClassType *class_type = isSgClassType(resolved)) {
    if (SgClassDeclaration *class_decl =
            isSgClassDeclaration(class_type->get_declaration())) {
      if (SgClassDeclaration *first_nondef = isSgClassDeclaration(
              class_decl->get_firstNondefiningDeclaration())) {
        return first_nondef;
      }
      return class_decl;
    }
    return nullptr;
  }

  if (SgEnumType *enum_type = isSgEnumType(resolved)) {
    if (SgEnumDeclaration *enum_decl =
            isSgEnumDeclaration(enum_type->get_declaration())) {
      if (SgEnumDeclaration *first_nondef = isSgEnumDeclaration(
              enum_decl->get_firstNondefiningDeclaration())) {
        return first_nondef;
      }
      return enum_decl;
    }
  }

  return nullptr;
}

inline void
validateTypedefDeclarationReferenceShared(SgTypedefDeclaration *typedef_decl) {
  if (typedef_decl == nullptr) {
    std::cerr << "REX_CFE_TYPE_INVARIANT[typedef-reference]: null typedef "
                 "declaration\n";
    ROSE_ABORT();
  }
  if (typedef_decl->get_declaration() != nullptr) {
    return;
  }

  if (SgDeclarationStatement *decl_ref =
          typedefDeclarationReferenceShared(typedef_decl)) {
    std::cerr << "REX_CFE_TYPE_INVARIANT[typedef-reference]: typedef '"
              << typedef_decl->get_name().str()
              << "' lost its named base declaration reference (expected "
              << decl_ref->class_name() << ")\n";
    ROSE_ABORT();
  }
}

struct ConstraintSatisfactionResult {
  bool evaluated = false;
  bool satisfied = true;
  bool contains_errors = false;
  bool substitution_failure = false;
  std::string summary;
};

struct SFINAEFailureResult {
  bool evaluated = false;
  bool substitution_failure = false;
  std::string summary;
};

#include <clang/AST/AST.h>

#include <clang/AST/ASTConsumer.h>

#include <clang/AST/ASTContext.h>

#include <clang/AST/Decl.h>

#include <clang/AST/DeclCXX.h>

#include <clang/AST/DeclFriend.h>

#include <clang/AST/DeclGroup.h>

#include <clang/AST/DeclObjC.h>

#include <clang/AST/DeclTemplate.h>

#include <clang/AST/DeclVisitor.h>

#include <clang/AST/DeclarationName.h>

#include <clang/AST/Expr.h>

#include <clang/AST/ExprCXX.h>

#include <clang/AST/ExprConcepts.h>

#include <clang/AST/ExprObjC.h>

#include <clang/AST/NestedNameSpecifier.h>

#include <clang/AST/ParentMap.h>

#include <clang/AST/RecursiveASTVisitor.h>

#include <clang/AST/Stmt.h>

#include <clang/AST/StmtCXX.h>

#include <clang/AST/StmtObjC.h>

#include <clang/AST/StmtVisitor.h>

#include <clang/AST/TemplateBase.h>

#include <clang/AST/TemplateName.h>

#include <clang/AST/Type.h>

#include <clang/AST/TypeLoc.h>

#include <clang/AST/TypeLocVisitor.h>

#include <clang/Basic/Builtins.h>

#include <clang/Basic/Diagnostic.h>

#include <clang/Basic/FileManager.h>

#include <clang/Basic/IdentifierTable.h>

#include <clang/Basic/LangOptions.h>

#include <clang/Basic/LangStandard.h>

#include <clang/Basic/SourceLocation.h>

#include <clang/Basic/SourceManager.h>

#include <clang/Basic/TargetInfo.h>

#include <clang/Basic/TargetOptions.h>

#include <clang/Basic/DiagnosticOptions.h>

#include <clang/Frontend/CompilerInstance.h>

#include <clang/Frontend/CompilerInvocation.h>

#include <clang/Frontend/FrontendOptions.h>

#include <clang/Lex/PreprocessorOptions.h>

#include <clang/Frontend/TextDiagnosticBuffer.h>

#include <clang/Frontend/TextDiagnosticPrinter.h>

#include <clang/FrontendTool/Utils.h>

#include <clang/Lex/HeaderSearch.h>

#include <clang/Lex/Lexer.h>

#include <clang/Lex/MacroInfo.h>

#include <clang/Lex/PPCallbacks.h>

#include <clang/Lex/Pragma.h>

#include <clang/Lex/Preprocessor.h>

#include <clang/Parse/ParseAST.h>

#include <clang/Sema/Sema.h>

#include <llvm/ADT/IntrusiveRefCntPtr.h>

#include <llvm/ADT/StringRef.h>

#include <llvm/Config/llvm-config.h>

#include <llvm/Support/raw_os_ostream.h>

#include <llvm/Support/raw_ostream.h>

#include <llvm/Support/MemoryBuffer.h>

#include <llvm/TargetParser/Host.h>

#include <llvm/TargetParser/Triple.h>

// Whether loc lies in Clang's predefines buffer, which holds the <built-in>
// and <command line> definitions.  This tests the buffer's identity, not its
// presumed name: a #line or linemarker in a real source file can rename the
// presumed file to "<built-in>", and the file stays a real source file.
inline bool isInPredefinesBuffer(const clang::Preprocessor &preprocessor,
                                 clang::SourceLocation loc) {
  const clang::SourceManager &sm = preprocessor.getSourceManager();
  return loc.isValid() &&
         sm.getFileID(sm.getFileLoc(loc)) == preprocessor.getPredefinesFileID();
}

// Where a directive ends: its last token or comment, and its line. A block
// comment or a raw string can contain line breaks.
struct DirectiveEnd {
  unsigned text = 0;
  unsigned line = 0;
};
DirectiveEnd findDirectiveEnd(llvm::StringRef contents, unsigned offset,
                              const clang::LangOptions &language);

// Capture directives as REX-owned pragma text before ordinary C/C++ parsing.
// REX owns directive parsing and AST construction.
class RoseOpenMPPragmaCallback : public clang::PPCallbacks {
public:
private:
  struct CapturedPragmaInfo {
    // Where the pragma takes effect. It is in a macro expansion if a macro
    // contains a _Pragma operator.
    clang::SourceLocation location;
    // The number of the expanded token that follows the pragma.
    unsigned next_token = 0;
    // The text of the source file that has the pragma, or that is expanded to
    // it.
    clang::SourceRange physical_range;
    clang::FileID physical_file_id;
    unsigned physical_line = 0;
    std::string text;
    std::string source_text;
    std::string logical_filename;
    unsigned logical_line = 0;
    unsigned logical_column = 0;
    unsigned logical_end_line = 0;
    unsigned logical_end_column = 0;
    bool is_in_system_header = false;
    bool is_structured_openmp = false;
    bool is_structured_openacc = false;
    bool is_rose_semantic = false;
    SgPragmaDeclaration::cxx_macro_expansion_list macro_expansions;
    // Whether a macro contains the pragma and other tokens
    bool is_macro_fragment = false;
  };

public:
  // The position of a pragma among all pragmas of the translation unit. One
  // line can contain several _Pragma operators.
  using PragmaIndex = std::size_t;

private:
  std::vector<CapturedPragmaInfo> pragmas;
  std::unordered_map<clang::SourceLocation::UIntTy, PragmaIndex>
      pragma_operators;
  clang::SourceManager &p_source_manager;
  clang::Preprocessor &p_preprocessor;
  const bool p_structured_openmp_enabled;
  const bool p_structured_openacc_enabled;
  std::function<unsigned()> p_expanded_token_count;
  static constexpr std::size_t kMaxExpandedPragmaSize =
      static_cast<std::size_t>(1) << 20;

  static bool isOmpPragmaText(const std::string &text) {
    size_t pos = 0;
    if (pos >= text.size() || text[pos] != '#')
      return false;
    pos = skipWhitespace(text, pos + 1);
    if (pos + 6 > text.size() || text.compare(pos, 6, "pragma") != 0)
      return false;
    pos = skipWhitespace(text, pos + 6);
    if (pos + 3 > text.size() || text.compare(pos, 3, "omp") != 0)
      return false;
    pos += 3;
    return pos == text.size() || isWhitespace(text[pos]);
  }

  static bool isAccPragmaText(const std::string &text) {
    size_t pos = 0;
    if (pos >= text.size() || text[pos] != '#')
      return false;
    pos = skipWhitespace(text, pos + 1);
    if (pos + 6 > text.size() || text.compare(pos, 6, "pragma") != 0)
      return false;
    pos = skipWhitespace(text, pos + 6);
    if (pos + 3 > text.size() || text.compare(pos, 3, "acc") != 0)
      return false;
    pos += 3;
    return pos == text.size() || isWhitespace(text[pos]);
  }

  static bool isRoseSemanticPragmaText(const std::string &text) {
    size_t pos = 0;
    if (pos >= text.size() || text[pos] != '#')
      return false;
    pos = skipWhitespace(text, pos + 1);
    if (pos + 6 > text.size() || text.compare(pos, 6, "pragma") != 0)
      return false;
    pos = skipWhitespace(text, pos + 6);

    constexpr const char *rose_outline = "rose_outline";
    const auto matches_exact_family = [&](const char *family,
                                          std::size_t length) {
      return pos + length <= text.size() &&
             text.compare(pos, length, family) == 0 &&
             (pos + length == text.size() || isWhitespace(text[pos + length]));
    };
    return matches_exact_family(rose_outline, 12);
  }

  std::string stripCommentsForPragmaParser(const std::string &text) const {
    std::string result;
    result.reserve(text.size());
    clang::Lexer lexer(clang::SourceLocation(), p_preprocessor.getLangOpts(),
                       text.data(), text.data(), text.data() + text.size());
    lexer.SetCommentRetentionState(true);
    std::size_t copied_end = 0;
    while (true) {
      clang::Token token;
      lexer.LexFromRawLexer(token);
      if (token.is(clang::tok::eof))
        break;
      const std::size_t token_end = lexer.getCurrentBufferOffset();
      ROSE_ASSERT(token.getLength() <= token_end);
      const std::size_t token_begin = token_end - token.getLength();
      if (token.is(clang::tok::unknown) &&
          text.compare(token_begin, 2, "/*") == 0) {
        std::cerr << "REX_CFE_PRAGMA_INVARIANT[comment]: unterminated "
                     "block comment in pragma\n";
        ROSE_ABORT();
      }
      if (!token.is(clang::tok::comment))
        continue;
      result.append(text, copied_end, token_begin - copied_end);
      if (!result.empty() &&
          !std::isspace(static_cast<unsigned char>(result.back())))
        result.push_back(' ');
      copied_end = skipWhitespace(text, token_end);
    }
    result.append(text, copied_end, std::string::npos);

    while (!result.empty() &&
           std::isspace(static_cast<unsigned char>(result.back()))) {
      result.pop_back();
    }
    return result;
  }

  const clang::IdentifierInfo *
  getIdentifierInfoForToken(const clang::Token &token) const {
    if (token.is(clang::tok::identifier) &&
        token.getIdentifierInfo() != nullptr) {
      return token.getIdentifierInfo();
    }

    if (!token.is(clang::tok::raw_identifier)) {
      return nullptr;
    }

    clang::Token mutable_token = token;
    clang::IdentifierInfo *identifier_info =
        p_preprocessor.LookUpIdentifierInfo(mutable_token);
    if (identifier_info == nullptr) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[macro-identifier]: Clang could "
                   "not resolve a raw pragma identifier\n";
      ROSE_ABORT();
    }
    return identifier_info;
  }

  void lexPragmaTokens(const std::string &text,
                       std::vector<clang::Token> *tokens) const {
    ROSE_ASSERT(tokens != nullptr);
    tokens->clear();

    std::unique_ptr<llvm::MemoryBuffer> text_buffer =
        llvm::MemoryBuffer::getMemBufferCopy(text, "<rex pragma>");
    const clang::FileID file_id =
        p_source_manager.createFileID(std::move(text_buffer));
    const llvm::MemoryBufferRef buffer_ref =
        p_source_manager.getBufferOrFake(file_id);

    clang::Lexer lexer(file_id, buffer_ref, p_source_manager,
                       p_preprocessor.getLangOpts());
    while (true) {
      clang::Token token;
      lexer.LexFromRawLexer(token);
      if (token.is(clang::tok::eof)) {
        break;
      }

      if (token.is(clang::tok::raw_identifier)) {
        p_preprocessor.LookUpIdentifierInfo(token);
      }

      tokens->push_back(token);
      if (tokens->size() > kMaxExpandedPragmaSize) {
        std::cerr << "REX_CFE_PRAGMA_INVARIANT[macro-token-limit]: pragma "
                     "macro expansion exceeds the token limit\n";
        ROSE_ABORT();
      }
    }
  }

  std::string spellingOf(const std::vector<clang::Token> &tokens) const {
    std::string text;
    for (const clang::Token &token : tokens) {
      bool invalid = false;
      const std::string spelling = p_preprocessor.getSpelling(token, &invalid);
      if (invalid) {
        std::cerr << "REX_CFE_PRAGMA_INVARIANT[macro-spelling]: Clang could "
                     "not spell an expanded pragma token\n";
        ROSE_ABORT();
      }
      if (!text.empty())
        text.push_back(' ');
      text += spelling;
    }
    return text;
  }

  // What the preprocessor makes of the tokens of a pragma
  std::vector<clang::Token> preprocess(std::vector<clang::Token> tokens) {
    clang::Token end;
    end.startToken();
    end.setKind(clang::tok::eod);
    end.setLocation(tokens.back().getEndLoc());
    tokens.push_back(end);
    const clang::Lexer &active = activePragmaLexer();
    p_preprocessor.EnterTokenStream(tokens, /*DisableMacroExpansion=*/false,
                                    /*IsReinject=*/false);
    std::vector<clang::Token> result;
    for (clang::Token token;;) {
      p_preprocessor.Lex(token);
      if (token.is(clang::tok::eod))
        break;
      result.push_back(token);
      if (result.size() > kMaxExpandedPragmaSize) {
        std::cerr << "REX_CFE_PRAGMA_INVARIANT[macro-token-limit]: expanded "
                     "pragma exceeds the token limit\n";
        ROSE_ABORT();
      }
    }
    while (p_preprocessor.getCurrentLexer() != &active)
      p_preprocessor.RemoveTopOfLexerStack();
    return result;
  }

  // The lines of the tokens of a directive in a file
  std::vector<unsigned> linesOfTokens(clang::SourceRange directive) const {
    const llvm::StringRef file = p_source_manager.getBufferData(
        p_source_manager.getFileID(directive.getBegin()));
    clang::Lexer lexer(p_source_manager.getLocForStartOfFile(
                           p_source_manager.getFileID(directive.getBegin())),
                       p_preprocessor.getLangOpts(), file.begin(),
                       file.begin() +
                           p_source_manager.getFileOffset(directive.getBegin()),
                       file.end());
    std::vector<unsigned> lines;
    for (clang::Token token;;) {
      lexer.LexFromRawLexer(token);
      if (token.is(clang::tok::eof) || directive.getEnd() < token.getLocation())
        return lines;
      lines.push_back(
          p_source_manager.getPresumedLoc(token.getLocation()).getLine());
    }
  }

  // The text of a directive without macros. In the source text, only those are
  // replaced whose value depends on their position, as __LINE__. The tokens of
  // a _Pragma operator are all in one line, others can have lines of their own.
  std::string
  expandMacros(std::string &source, const std::string &file_name,
               const std::vector<unsigned> &lines,
               SgPragmaDeclaration::cxx_macro_expansion_list &expansions) {
    std::vector<clang::Token> tokens;
    lexPragmaTokens(source, &tokens);
    // "#pragma omp" stays as it is.
    const std::size_t name_count = std::min<std::size_t>(tokens.size(), 3);
    if (std::none_of(tokens.begin() + name_count, tokens.end(),
                     [this](const clang::Token &token) {
                       const auto *name = token.getIdentifierInfo();
                       return name != nullptr && name->hasMacroDefinition();
                     }))
      return source;
    // The preprocessor gets __LINE__ and __FILE__ from the positions. The line
    // of a note is that of the text behind it.
    ROSE_ASSERT(lines.size() == 1 || lines.size() == tokens.size());
    for (std::size_t index = 0; index < lines.size(); ++index)
      if (index == 0 || lines[index] != lines[index - 1])
        p_source_manager.AddLineNote(
            tokens[index].getLocation(), lines[index] + 1,
            p_source_manager.getLineTableFilenameID(file_name),
            /*IsFileEntry=*/false, /*IsFileExit=*/false, clang::SrcMgr::C_User);
    const std::vector<clang::Token> written =
        preprocess({tokens.begin() + name_count, tokens.end()});

    const auto offsetOf = [this](const clang::Token &token) {
      return p_source_manager.getFileOffset(token.getLocation());
    };
    const auto indexOf = [&](clang::SourceLocation location) -> std::size_t {
      const auto token =
          std::lower_bound(tokens.begin(), tokens.end(),
                           p_source_manager.getFileOffset(location),
                           [&](const clang::Token &candidate, unsigned offset) {
                             return offsetOf(candidate) < offset;
                           });
      ROSE_ASSERT(token != tokens.end() && token->getLocation() == location);
      return token - tokens.begin();
    };
    std::string text;
    std::string source_text;
    std::size_t copied_end = 0;
    // The tokens from `first` to `last` are uses of macros.
    const auto replace = [&](std::size_t first, std::size_t last,
                             const std::vector<clang::Token> &expansion) {
      const std::size_t macro = offsetOf(tokens[first]);
      text.append(source, copied_end, macro - copied_end);
      source_text.append(source, copied_end, macro - copied_end);
      copied_end = offsetOf(tokens[last]) + tokens[last].getLength();
      // The tokens around the macro stay on their own.
      text.push_back(' ');
      const std::size_t begin = text.size();
      const std::size_t source_begin = source_text.size();
      text += spellingOf(expansion);
      // The preprocessor writes tokens that no file has to its scratch space.
      if (std::any_of(expansion.begin(), expansion.end(),
                      [this](const clang::Token &token) {
                        return p_source_manager.isWrittenInScratchSpace(
                            p_source_manager.getSpellingLoc(
                                token.getLocation()));
                      }))
        source_text.append(text, begin, std::string::npos);
      else
        source_text.append(source, macro, copied_end - macro);
      expansions.push_back(
          {source_begin, source_text.size(), begin, text.size()});
      text.push_back(' ');
      if (text.size() > kMaxExpandedPragmaSize) {
        std::cerr << "REX_CFE_PRAGMA_INVARIANT[macro-size-limit]: expanded "
                     "pragma exceeds the byte limit\n";
        ROSE_ABORT();
      }
    };
    std::size_t next = name_count;
    for (auto token = written.begin(); token != written.end();) {
      const auto isFrom = [&](std::size_t macro) {
        return token != written.end() && token->getLocation().isMacroID() &&
               indexOf(p_source_manager.getExpansionRange(token->getLocation())
                           .getBegin()) == macro;
      };
      const std::size_t first =
          indexOf(p_source_manager.getExpansionLoc(token->getLocation()));
      ROSE_ASSERT(first >= next);
      // Macros can stand for nothing.
      if (first > next)
        replace(next, first - 1, {});
      std::size_t last = first;
      if (!isFrom(first)) {
        ++token;
      } else {
        std::vector<clang::Token> expansion;
        for (; isFrom(first); ++token) {
          last = std::max(
              last,
              indexOf(p_source_manager.getExpansionRange(token->getLocation())
                          .getEnd()));
          expansion.push_back(*token);
        }
        replace(first, last, expansion);
      }
      next = last + 1;
    }
    if (next < tokens.size())
      replace(next, tokens.size() - 1, {});
    text.append(source, copied_end, std::string::npos);
    source = source_text.append(source, copied_end, std::string::npos);
    return text;
  }

  struct LogicalDirectiveSource {
    std::string text;
    std::size_t end_offset = 0;
  };

  // The directive without its line continuations
  LogicalDirectiveSource
  captureLogicalDirectiveSource(llvm::StringRef contents,
                                std::size_t offset) const {
    LogicalDirectiveSource result;
    result.end_offset =
        findDirectiveEnd(contents, offset, p_preprocessor.getLangOpts()).text;
    std::size_t current = offset;
    while (current < result.end_offset) {
      const char character = contents[current++];
      const unsigned escaped_newline_size =
          character == '\\'
              ? clang::Lexer::getEscapedNewLineSize(contents.data() + current)
              : 0;
      if (escaped_newline_size == 0)
        result.text.push_back(character);
      current += escaped_newline_size;
    }
    return result;
  }

  // The buffer of the pragma that is being processed: a source file or the
  // operand of a _Pragma operator
  const clang::Lexer &activePragmaLexer() const {
    auto *active =
        static_cast<clang::Lexer *>(p_preprocessor.getCurrentLexer());
    ROSE_ASSERT(active != nullptr);
    return *active;
  }

public:
  static bool isWhitespace(char c) {
    return clang::isHorizontalWhitespace(static_cast<unsigned char>(c));
  }

  static size_t skipWhitespace(const std::string &str, size_t pos) {
    while (pos < str.size() && isWhitespace(str[pos])) {
      ++pos;
    }
    return pos;
  }
  RoseOpenMPPragmaCallback(clang::SourceManager &SM, clang::Preprocessor &PP,
                           bool structured_openmp_enabled,
                           bool structured_openacc_enabled)
      : p_source_manager(SM), p_preprocessor(PP),
        p_structured_openmp_enabled(structured_openmp_enabled),
        p_structured_openacc_enabled(structured_openacc_enabled) {}

  void setExpandedTokenCounter(std::function<unsigned()> counter) {
    p_expanded_token_count = std::move(counter);
  }

  void PragmaDirective(clang::SourceLocation Loc,
                       clang::PragmaIntroducerKind Introducer) override {
    struct PragmaDispatch {
      clang::Preprocessor &preprocessor;
      bool handled = false;
      ~PragmaDispatch() {
        preprocessor.setPragmasEnabled(!handled);
        if (handled)
          preprocessor.DiscardUntilEndOfDirective();
      }
    } dispatch{p_preprocessor};
    if (p_structured_openmp_enabled) {
      // Inspect the active buffer, including _Pragma's decoded string,
      // without consuming or caching tokens in Clang's directive stream.
      const clang::Lexer &active = activePragmaLexer();
      const llvm::StringRef buffer = active.getBuffer();
      clang::Lexer lookahead(
          p_source_manager.getSpellingLoc(active.getFileLoc()),
          p_preprocessor.getLangOpts(), buffer.begin(),
          active.getBufferLocation(), buffer.end());
      lookahead.setParsingPreprocessorDirective(true);
      clang::Token token;
      auto keyword = [&](llvm::StringRef spelling) {
        lookahead.LexFromRawLexer(token);
        const auto *identifier = getIdentifierInfoForToken(token);
        return identifier != nullptr && identifier->getName() == spelling;
      };
      dispatch.handled = keyword("omp");
    }
    if (Introducer == clang::PIK___pragma) {
      return;
    }
    const bool is_operator = Introducer == clang::PIK__Pragma;
    // Clang lexes the operand as an expansion of the operator. The text of an
    // operator from a macro is the macro invocation. If the macro has more than
    // the operator, no text belongs to the operator alone.
    const clang::LangOptions &language = p_preprocessor.getLangOpts();
    clang::SourceLocation first_token = Loc;
    clang::SourceLocation last_token =
        is_operator
            ? p_source_manager
                  .getImmediateExpansionRange(activePragmaLexer().getFileLoc())
                  .getEnd()
            : Loc;
    const bool is_macro_fragment =
        (first_token.isMacroID() &&
         !clang::Lexer::isAtStartOfMacroExpansion(first_token, p_source_manager,
                                                  language, &first_token)) ||
        (last_token.isMacroID() &&
         !clang::Lexer::isAtEndOfMacroExpansion(last_token, p_source_manager,
                                                language, &last_token));
    clang::SourceLocation file_loc =
        is_macro_fragment ? p_source_manager.getExpansionLoc(Loc) : first_token;
    if (!file_loc.isValid()) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[physical-source]: pragma has no "
                   "valid physical file location\n";
      ROSE_ABORT();
    }

    clang::FileID file_id = p_source_manager.getFileID(file_loc);
    unsigned line = p_source_manager.getSpellingLineNumber(file_loc);
    if (file_id.isInvalid() || line == 0) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[physical-source]: pragma has no "
                   "valid physical file identity and line\n";
      ROSE_ABORT();
    }

    clang::PresumedLoc presumed = p_source_manager.getPresumedLoc(file_loc);
    if (!presumed.isValid() || presumed.getLine() == 0 ||
        presumed.getColumn() == 0) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[source-start]: pragma has no "
                   "valid presumed source position\n";
      ROSE_ABORT();
    }
    const std::string logical_filename = presumed.getFilename();
    const unsigned logical_line = presumed.getLine();
    const unsigned logical_column = presumed.getColumn();
    if (logical_filename.empty()) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[source-start]: pragma has no "
                   "exact presumed filename\n";
      ROSE_ABORT();
    }

    auto buffer = p_source_manager.getBufferOrNone(file_id);
    if (!buffer) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[physical-source]: pragma has no "
                   "source buffer\n";
      ROSE_ABORT();
    }
    const std::size_t start_offset = p_source_manager.getFileOffset(file_loc);
    LogicalDirectiveSource source;
    if (is_operator) {
      const clang::Lexer &active = activePragmaLexer();
      source.text = "#pragma ";
      source.text +=
          active.getBuffer()
              .substr(active.getBufferLocation() - active.getBuffer().begin())
              .trim();
      source.end_offset =
          is_macro_fragment
              ? start_offset + 1
              : p_source_manager.getFileOffset(
                    clang::Lexer::getLocForEndOfToken(
                        last_token, 0, p_source_manager, language));
    } else {
      source = captureLogicalDirectiveSource(buffer->getBuffer(), start_offset);
      // The comments are recorded on their own.
      source.text = stripCommentsForPragmaParser(source.text);
    }
    std::string original_text = std::move(source.text);
    if (source.end_offset <= start_offset) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[source-end]: pragma has no "
                   "non-whitespace source surface\n";
      ROSE_ABORT();
    }
    const std::size_t end_offset = source.end_offset - start_offset - 1;
    if (end_offset > kMaxExpandedPragmaSize) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[source-end]: pragma source "
                   "surface exceeds the supported size\n";
      ROSE_ABORT();
    }
    const clang::SourceLocation end_loc =
        file_loc.getLocWithOffset(static_cast<int>(end_offset));
    const clang::PresumedLoc end_presumed =
        p_source_manager.getPresumedLoc(end_loc);
    if (!end_loc.isValid() || !end_presumed.isValid() ||
        end_presumed.getLine() == 0 || end_presumed.getColumn() == 0 ||
        std::string(end_presumed.getFilename()) != logical_filename) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[source-end]: pragma has an "
                   "invalid or cross-file presumed end position\n";
      ROSE_ABORT();
    }
    const unsigned logical_end_line = end_presumed.getLine();
    const unsigned logical_end_column = end_presumed.getColumn();
    if (logical_end_line < logical_line ||
        (logical_end_line == logical_line &&
         logical_end_column < logical_column)) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[source-order]: pragma end "
                   "precedes its start\n";
      ROSE_ABORT();
    }

    // A pragma without a directive has no effect.
    std::string pragma_text = stripCommentsForPragmaParser(original_text);
    const std::size_t keyword = skipWhitespace(pragma_text, 1);
    if (pragma_text.compare(keyword, 6, "pragma") != 0 ||
        skipWhitespace(pragma_text, keyword + 6) == keyword + 6)
      return;
    SgPragmaDeclaration::cxx_macro_expansion_list macro_expansions;
    if ((p_structured_openmp_enabled && isOmpPragmaText(pragma_text)) ||
        (p_structured_openacc_enabled && isAccPragmaText(pragma_text))) {
      original_text = pragma_text;
      pragma_text = expandMacros(
          original_text, logical_filename,
          is_operator ? std::vector<unsigned>{logical_line}
                      : linesOfTokens(clang::SourceRange(file_loc, end_loc)),
          macro_expansions);
    }
    // A textual OpenMP/OpenACC pragma is an ordinary unknown pragma unless
    // REX's structured directive mode is enabled.
    const bool structured_openmp =
        p_structured_openmp_enabled && isOmpPragmaText(pragma_text);
    const bool structured_openacc =
        p_structured_openacc_enabled && isAccPragmaText(pragma_text);
    const bool rose_semantic = isRoseSemanticPragmaText(pragma_text);
    if (structured_openmp && structured_openacc) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[directive-family]: pragma has "
                   "both OpenMP and OpenACC family identities\n";
      ROSE_ABORT();
    }
    const PragmaIndex pragma = pragmas.size();

    if (is_operator) {
      pragma_operators.emplace(Loc.getRawEncoding(), pragma);
    }
    ROSE_ASSERT(p_expanded_token_count);
    pragmas.push_back({Loc, p_expanded_token_count() + 1,
                       clang::SourceRange(file_loc, end_loc), file_id, line,
                       pragma_text, original_text, logical_filename,
                       logical_line, logical_column, logical_end_line,
                       logical_end_column,
                       p_source_manager.isInSystemHeader(file_loc),
                       structured_openmp, structured_openacc, rose_semantic,
                       macro_expansions, is_macro_fragment});
  }

  void EndOfMainFile() override { p_preprocessor.setPragmasEnabled(true); }

  // All identifiers in the text of OpenMP and OpenACC directives
  std::set<std::string> identifiersOfDirectives() const {
    std::set<std::string> result;
    for (const CapturedPragmaInfo &pragma : pragmas) {
      if (!pragma.is_structured_openmp && !pragma.is_structured_openacc) {
        continue;
      }
      std::vector<clang::Token> tokens;
      lexPragmaTokens(pragma.text, &tokens);
      for (const clang::Token &token : tokens) {
        if (const clang::IdentifierInfo *identifier =
                getIdentifierInfoForToken(token)) {
          result.insert(identifier->getName().str());
        }
      }
    }
    return result;
  }

  // The _Pragma operator whose operand contains `location`. Clang lexes an
  // operand as an expansion of the operator.
  std::optional<PragmaIndex>
  findPragmaOperator(clang::SourceLocation location) const {
    while (!pragma_operators.empty() && location.isMacroID()) {
      location =
          p_source_manager.getImmediateExpansionRange(location).getBegin();
      const auto found = pragma_operators.find(location.getRawEncoding());
      if (found != pragma_operators.end())
        return found->second;
    }
    return std::nullopt;
  }

  // The pragma whose text contains `location`
  std::optional<PragmaIndex> findPragma(clang::SourceLocation location) const {
    if (const auto found = findPragmaOperator(location))
      return found;
    location = p_source_manager.getFileLoc(location);
    const clang::FileID file_id = p_source_manager.getFileID(location);
    const unsigned offset = p_source_manager.getFileOffset(location);
    for (PragmaIndex index = 0; index < pragmas.size(); ++index) {
      const CapturedPragmaInfo &pragma = pragmas[index];
      if (pragma.physical_file_id == file_id &&
          p_source_manager.getFileOffset(pragma.physical_range.getBegin()) <=
              offset &&
          offset <=
              p_source_manager.getFileOffset(pragma.physical_range.getEnd()))
        return index;
    }
    return std::nullopt;
  }

  bool hasRoseSemanticPragmaInRange(clang::SourceRange range) const {
    clang::SourceLocation begin = p_source_manager.getFileLoc(range.getBegin());
    clang::SourceLocation end = p_source_manager.getFileLoc(range.getEnd());
    if (!begin.isValid() || !end.isValid()) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[semantic-owner-range]: source "
                   "function has no exact physical range\n";
      ROSE_ABORT();
    }
    const clang::FileID file_id = p_source_manager.getFileID(begin);
    if (file_id.isInvalid() || file_id != p_source_manager.getFileID(end)) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[semantic-owner-range]: source "
                   "function spans multiple physical files\n";
      ROSE_ABORT();
    }
    const unsigned begin_line = p_source_manager.getSpellingLineNumber(begin);
    const unsigned end_line = p_source_manager.getSpellingLineNumber(end);
    if (begin_line == 0 || end_line < begin_line) {
      std::cerr << "REX_CFE_PRAGMA_INVARIANT[semantic-owner-range]: source "
                   "function has an invalid physical line interval\n";
      ROSE_ABORT();
    }

    return std::any_of(pragmas.begin(), pragmas.end(),
                       [&](const CapturedPragmaInfo &pragma) {
                         return pragma.is_rose_semantic &&
                                pragma.physical_file_id == file_id &&
                                pragma.physical_line >= begin_line &&
                                pragma.physical_line <= end_line;
                       });
  }

  // All pragmas in the order of the translation unit
  const std::vector<CapturedPragmaInfo> &getPragmas() const { return pragmas; }
};

class SagePreprocessorRecord;

struct PendingConditionDeclarationConstruction {
  const clang::DeclStmt *statement = nullptr;
  SgScopeStatement *scope = nullptr;
};

// The sizes that a subscript needs
struct SubscriptLayout {
  std::optional<long long> result_storage_size_bytes;
  std::optional<long long> stride_bits;
};

SubscriptLayout measureSubscriptLayout(const clang::ASTContext &context,
                                       clang::QualType result,
                                       clang::QualType base);

/*! \brief Translator from Clang AST to SAGE III (ROSE Compiler AST)
 */
class ClangToSageTranslator : public clang::ASTConsumer {
public:
  /*! \brief the 5 C-family languages supported by Clang
   */
  enum Language { C, CPLUSPLUS, OBJC, CUDA, OPENCL, unknown };

  //! Record whether a macro writes the end of a declaration, or a macro that
  //! writes more than the declaration all of it.
  void recordMacroSurface(SgLocatedNode &node, clang::SourceRange range) const;

  /*! \brief Update a Sage node source position using Clang information
   *  \param node Sage node to update
   *  \param source_range Clang's source position information
   */
  void applySourceRange(SgNode *node, clang::SourceRange source_range);
  //! Publish a physical Clang range as provenance for a declaration that is
  //! already owned by a typed semantic auxiliary container.  This records no
  //! lexical source-owner edge and retains the physical coordinates only as
  //! frontend semantic identity.
  void applySemanticAuxiliarySourceRange(SgNode *node,
                                         clang::SourceRange source_range);
  //! Resolve a Clang template parameter to the macro-aware canonical physical
  //! source token used by every Sage coordinate type for that parameter.
  SgTemplateType::canonical_source_identity
  requireCanonicalTemplateParameterSourceIdentity(clang::NamedDecl *parameter,
                                                  const char *context) const;
  void
  publishCanonicalTemplateParameterSourceIdentity(SgTemplateType *type,
                                                  clang::NamedDecl *parameter,
                                                  const char *context) const;
  /*! \brief Test whether the current producer owns a semantic expression.
   *
   * Semantic template-value expressions can be built either by an explicit
   * semantic QualType transaction or while constructing the signature of an
   * auxiliary semantic function. This query validates the latter transaction
   * before reporting its role.
   */
  bool hasExactSemanticExpressionConstructionRole(const char *context) const;
  SgExpression *buildDeclarationConditionValue(clang::Expr *condition,
                                               SgScopeStatement *owner);
  //! An exact semantic expression is evidenced either by a physical Clang
  //! range or by the active Clang expression traversal itself.  The latter is
  //! required for implicit semantic expressions whose Clang SourceRange is
  //! intentionally invalid.
  bool hasExactSemanticExpressionConstructionEvidence(
      clang::SourceRange construction_evidence) const;
  /*! \brief Publish one exact semantic expression from Clang evidence.
   *
   * The expression is registered as synthesized with this translator, marked
   * as frontend semantic infrastructure, and validated by SageBuilder. A
   * caller without an active semantic construction transaction is malformed.
   */
  void publishSemanticExpressionSourceProvenance(
      SgExpression *expression, clang::SourceRange construction_evidence,
      const char *context);
  /*! \brief Publish one canonical semantic expression at its typed producer.
   *
   * Canonical template values and the typed conversion nodes wrapped around
   * them have no independent Clang source range.  Their exact template
   * argument producer must register the generated role immediately instead of
   * leaving file information for a later cache or unparser path to interpret.
   */
  void
  publishCanonicalSemanticExpressionSourceProvenance(SgExpression *expression,
                                                     const char *context);
  //! Publish a canonical semantic expression whose typed role is an implicit
  //! conversion, including the matching provenance role on every position.
  void
  publishCanonicalSemanticImplicitConversionProvenance(SgCastExp *conversion,
                                                       const char *context);
  //! Preserve LLVM's exact implicit/explicit conversion classification on
  //! every typed Sage cast producer.
  SgCastExp::semantic_conversion_kind_enum
  translateClangCastKind(clang::CastKind kind) const;
  //! Preserve the value category selected by Clang for a typed conversion.
  SgCastExp::value_category_enum
  translateClangValueCategory(clang::ExprValueKind kind) const;
  /*! \brief Publish exact synthesized provenance for a Sage node.
   *  \param node Sage node to classify before generic source handling
   *
   * Synthesized provenance is always output-capable. Structural AST ownership,
   * never a file-info suppression bit, decides whether a semantic support node
   * reaches a lexical emitter.
   */
  void setSynthesizedFileInfo(SgNode *node);
  /*! \brief Apply a source range to a ROSE node, extending the range to
   * include a trailing semicolon when present. This is used when Clang
   * provides an expression in statement position and ROSE must build a
   * wrapper SgExprStatement.
   */
  void applySourceRangeWithTrailingSemicolon(SgNode *rose_node,
                                             const clang::Stmt *clang_stmt);
  // The range of a statement together with the semicolon behind it.
  clang::SourceRange
  statementRangeWithSemicolon(const clang::Stmt *statement) const;
  // Extract spelling source text for a clang source range.
  std::string getSourceText(clang::SourceRange range) const;

  // Record the final, macro-expanded token stream used by the parser.  Exact
  // namespace brace ownership cannot be recovered from NamespaceDecl alone
  // because Clang exposes only its first token and closing brace.
  void recordExpandedToken(const clang::Token &token);

  // Remembers the attributes that `#pragma clang attribute` applies now.  A
  // later pragma can remove them.
  void recordPragmaAttributes();

  // Lets Clang accept that a C program defines a function several times. With
  // OpenMP, the others can be variants of the function: the construction of
  // the directives decides that. Until then, the name always means the first
  // definition. These two are called around the parsing of a declaration.
  void allowRepeatedDefinition(clang::Parser &parser);
  void finishRepeatedDefinition(clang::Parser &parser);

  // Record the qualifier each friend function declaration in a parsed
  // top-level declaration group writes.  At the end of the translation unit,
  // Clang instantiates a member's definition into its most recent
  // redeclaration, which can be a friend, and replaces that declaration's
  // qualifier with the pattern's: `friend void A<int>::g();` then spells
  // `A<T>::`, though it still means `A<int>::`.
  void recordFriendFunctionQualifiers(clang::DeclGroupRef declarations);
  // The number of a definition if it isn't the function's first one
  std::optional<unsigned>
  repeatedDefinitionNumber(const clang::FunctionDecl *function) const;
  // The function that the name of `function` means
  clang::FunctionDecl *firstDefinition(clang::FunctionDecl *function) const;

  struct HiddenFunction {
    clang::FunctionDecl *function;
    // Stands for the function while Clang parses the declaration
    clang::FunctionDecl *prototype;
  };
  std::vector<HiddenFunction> p_hidden_functions;
  // By the prototype, which is the canonical declaration of a repeated
  // definition
  std::map<const clang::FunctionDecl *, clang::FunctionDecl *>
      p_first_definitions;
  std::map<const clang::FunctionDecl *, unsigned> p_repeated_definitions;
  // By the canonical declaration of the first definition
  std::map<const clang::FunctionDecl *, unsigned> p_definition_counts;

  enum class ExpandedTokenBoundary { unique, first, last };

  // Resolve one Clang source location to its exact ordinal in the parser's
  // final expanded token stream. Macro invocation locations can deliberately
  // select the first or last token of their typed expansion span.
  unsigned int requireExpandedTokenSourceOrder(
      clang::SourceLocation location, const char *context,
      ExpandedTokenBoundary boundary = ExpandedTokenBoundary::unique) const;
  clang::SourceLocation
  requireEllipsisLocation(const clang::FunctionDecl *function) const;
  clang::SourceRange
  requireParsedDeclarationSemicolon(clang::SourceRange range,
                                    const char *context) const;
  bool sourceSpellsTopLevelConstQualifier(const clang::VarDecl *decl,
                                          const clang::TypeLoc &type_loc) const;
  SgInitializedName *requireVariableTemplatePredecessor(clang::Decl *previous,
                                                        SgScopeStatement *scope,
                                                        const SgName &name);

protected:
  void deleteTransientAST(const std::unordered_set<SgNode *> &roots);
  void retireUnusedFunctionParameterList(SgFunctionDeclaration *declaration,
                                         SgFunctionParameterList *candidate);
  struct RecordMemberAccessIndex {
    std::unordered_set<clang::Decl *> direct_members;
    std::unordered_map<clang::Decl *, clang::AccessSpecifier> effective_access;
  };
  std::unordered_map<clang::RecordDecl *, RecordMemberAccessIndex>
      p_record_member_access_indices;
  // The qualifier each friend function declaration wrote, recorded before
  // the end of the translation unit can replace it.
  std::unordered_map<const clang::FunctionDecl *, clang::NestedNameSpecifierLoc>
      p_written_friend_function_qualifiers;
  void publishExactEffectiveDeclarationAccess(clang::Decl *clang_decl,
                                              SgDeclarationStatement *sage_decl,
                                              const char *producer);
  // The declaration whose written type introduces each tag, by the lexical
  // context of both.
  std::unordered_map<
      const clang::DeclContext *,
      std::unordered_map<const clang::TagDecl *, clang::NamedDecl *>>
      p_decl_context_tag_owners;
  // The declarators of these contexts that share the specifiers of the one
  // before, as b in `int a, b;`.
  std::unordered_map<const clang::DeclContext *,
                     std::unordered_set<const clang::Decl *>>
      p_later_declarators;
  // The next declaration of the same statement.  The body of an instantiated
  // function doesn't list the functions that it declares.
  std::unordered_map<const clang::Decl *, clang::Decl *>
      p_next_declaration_in_statement;
  // The tags among them that are introduced in a parameter of the written type.
  std::unordered_set<const clang::TagDecl *> p_parameter_type_tags;
  std::unordered_map<clang::RecordDecl *,
                     std::unordered_set<const clang::TagDecl *>>
      p_record_field_tag_owners;
  struct FieldInitializerConstruction {
    const clang::FieldDecl *declaration;
    SgInitializedName *initialized_name;
  };
  std::vector<FieldInitializerConstruction> p_field_initializer_constructions;
  clang::NamedDecl *declarationIntroducingTag(const clang::TagDecl *tag_decl);
  clang::NamedDecl *
  declarationOwningTagDefinition(const clang::TagDecl *tag_decl);
  bool isStandaloneTagForwardDecl(const clang::TagDecl *tag_decl);
  bool
  nondefiningTagDeclHasStandaloneSourceSurface(const clang::TagDecl *tag_decl);
  bool tagDefinitionWrittenInTypedDeclContextOwner(clang::TagDecl *tag_decl);
  bool isTagEmbeddedInField(clang::TagDecl *tag_decl,
                            clang::RecordDecl *parent_decl);
  bool typedefNameIsSuppressed(clang::TypedefNameDecl *typedef_name);
  bool variablePreservesEagerNonMainLeafSurface(clang::VarDecl *var_decl);
  bool variableOwnsLexicalSourceSurface(clang::VarDecl *var_decl);
  static bool writtenTypeDefinesTag(const clang::TypeSourceInfo *written);
  clang::NamedDecl *declarationOfTagType(const clang::TagDecl *tag_decl);
  bool isSemanticDeclaratorTag(clang::TagDecl *tag_decl);
  bool tagIsFirstDeclaredInExpression(const clang::TagDecl *tag_decl);
  bool tagHasPrototypeScope(const clang::TagDecl *tag_decl);
  SgScopeStatement *prototypeScopeForTag(const clang::TagDecl *tag_decl,
                                         SgScopeStatement *enclosing_scope);

  // Scope-child membership is performance-sensitive for large header scopes.
  // Keep the index owned by this translation invocation so AST/list addresses
  // cannot leak into a later project parsed by the same process.
  mutable DeclAttachmentSession p_decl_attachment_session;
  ClangDeclTranslationMap p_decl_translation_map;
  std::unordered_map<const clang::Decl *, uint64_t> p_anonymous_declaration_ids;
  enum class DeclarationGroupRole { source_lexical, semantic_body };
  struct SourceDeclarationGroupConstruction {
    clang::DeclContext *lexical_context = nullptr;
    SgScopeStatement *lexical_scope = nullptr;
    SgDeclarationGroupStatement *group = nullptr;
    DeclarationGroupRole role = DeclarationGroupRole::source_lexical;
    std::vector<clang::Decl *> clang_members;
  };
  std::vector<SourceDeclarationGroupConstruction>
      p_source_declaration_group_constructions;
  struct PendingWrittenTypedefValidation {
    PendingWrittenTypedefValidation(clang::TypeLoc written_type_loc,
                                    SgType *sage_type,
                                    SgNode *output_surface_anchor,
                                    std::string surface_kind,
                                    std::string surface_name)
        : written_type_loc(written_type_loc), sage_type(sage_type),
          output_surface_anchor(output_surface_anchor),
          surface_kind(std::move(surface_kind)),
          surface_name(std::move(surface_name)) {}

    clang::TypeLoc written_type_loc;
    SgType *sage_type = nullptr;
    SgNode *output_surface_anchor = nullptr;
    std::string surface_kind;
    std::string surface_name;
  };
  std::vector<PendingWrittenTypedefValidation>
      p_pending_written_typedef_validations;
  std::unordered_map<const clang::NamedDecl *, clang::Decl *>
      p_template_parameter_owner_index;
  bool p_template_parameter_owner_index_built = false;
  std::map<clang::NamespaceDecl *, SgNamespaceDeclarationStatement *>
      p_namespace_canonical_decl_map;
  // ensureNamespaceDeclaration can publish an exact namespace fragment before
  // the source-order walk reaches it.  Track whether that fragment's Clang
  // DeclContext has actually been traversed so a published shell never causes
  // its lexical declarations to be skipped.
  std::set<clang::NamespaceDecl *> p_namespace_decl_contexts_traversed;
  struct ExpandedTokenRecord {
    clang::Token token;
    clang::tok::TokenKind kind;
    clang::SourceLocation location;
    std::string identifier_spelling;
  };
  // The attributes that `#pragma clang attribute` applies to declarations.
  std::unordered_set<unsigned> p_pragma_attribute_locations;
  // Such an attribute is written by the pragma, not by the declaration.
  bool isPragmaAttribute(const clang::Attr *attribute) const;
  struct ExplicitInstantiationSource;
  // Whether the attribute is a part of this very declaration in the source, or
  // of a directive that instantiates it.
  bool isWrittenAttribute(
      const clang::Decl *decl, const clang::Attr *attribute,
      const ExplicitInstantiationSource *directive = nullptr) const;
  // Gives `node` the attributes that the source writes on `decl`, or on the
  // directive that instantiates it.
  void
  translateAttributes(clang::Decl *decl, SgNode *node,
                      const ExplicitInstantiationSource *directive = nullptr);
  void addAttributeSpecifiers(
      const clang::Decl *decl, SgNode *node,
      const ExplicitInstantiationSource *directive = nullptr);
  SgAttributeSpecifier::place_enum
  placeOfAttribute(const clang::Decl *decl, const clang::Attr *attribute,
                   const ExplicitInstantiationSource *directive) const;
  std::string nameApartFromMacros(const std::string &name) const;
  // Returns false if an argument has a form that isn't supported yet.
  bool translateAttributeArguments(const clang::Attr *attribute,
                                   SgName &keyword, SgExprListExp *&arguments);
  std::vector<ExpandedTokenRecord> p_expanded_tokens;
  std::unordered_map<unsigned, ClangExpandedTokenOrder>
      p_expanded_token_order_by_raw_location;
  std::unordered_map<unsigned, ClangExpandedTokenOrder>
      p_expanded_token_order_by_equivalent_location;
  std::unordered_map<clang::Stmt *, SgNode *> p_stmt_translation_map;
  // Exact Clang producer nesting for Sage expressions. Semantic Clang
  // expressions can intentionally have invalid source ranges, so their
  // in-progress AST identity—not a fabricated position—is the construction
  // evidence used by provenance publication.
  std::vector<const clang::Stmt *> p_clang_statement_traversal_stack;
  // A GNU statement-expression owns its outer CompoundStmt through the typed
  // SgStatementExpression::statement edge, not through the active lexical
  // scope's statement list.  Keep the exact nested construction transaction so
  // VisitCompoundStmt can publish the detached body's semantic enclosing scope
  // without giving it a temporary structural parent.  The translated body and
  // construction scope are consumed together when the real expression owner
  // adopts the block.
  struct StatementExpressionBodyConstruction {
    const clang::CompoundStmt *clang_body = nullptr;
    SgScopeStatement *semantic_scope = nullptr;
    SgBasicBlock *sage_body = nullptr;
  };
  std::vector<StatementExpressionBodyConstruction>
      p_statement_expression_body_construction_stack;
  // Every declaration traversal publishes whether its Sage subtree belongs to
  // the importing translation unit's lexical token stream or to semantic state
  // deserialized from an external PCM.  A stack, rather than an ambient depth,
  // lets an on-demand source declaration temporarily override an imported
  // caller while preserving the role for statements beneath the current decl.
  std::vector<bool> p_imported_external_semantic_traversal_stack;
  // A suppressed or implicit declaration container can expose source-spelled
  // Clang children while owning only semantic Sage state. Track the exact child
  // currently translated from that container so tag producers do not stage
  // non-standalone source syntax for a declarator that is intentionally built
  // from canonical semantic types.
  std::vector<const clang::Decl *> p_semantic_container_child_stack;
  // Nodes registered here have no independent Clang source surface. Generic
  // VisitStmt and macro handling must preserve this producer decision rather
  // than first assigning and later repairing a source range.
  std::unordered_set<SgNode *> p_synthesized_source_nodes;
  // Lexical source provenance is a single producer transaction. Once a node
  // has consumed its exact Clang range, wrapper visitors and generic statement
  // handling may validate that publication but may not widen or replace it.
  std::unordered_map<SgNode *, clang::SourceRange> p_lexical_source_nodes;
  // An implicit conversion call owns no call/operator spelling. Classify its
  // exact Clang MemberExpr callee before traversing it so VisitMemberExpr can
  // assign synthesized provenance to the semantic member-reference wrappers
  // at construction time while leaving the source-written object untouched.
  std::unordered_set<const clang::Expr *> p_synthesized_callee_expressions;
  std::unordered_set<const clang::VarDecl *> p_templates_with_code;
  std::unordered_set<const clang::VarDecl *> p_templates_with_constants;
  // Cooked UDL arguments and imaginary components share their enclosing
  // literal's token. The owning producer supplies the exact scalar spelling
  // before the operand is constructed; synthesized UDL arguments have an
  // explicit generated role.
  struct ExactLiteralOperandSpelling {
    std::string spelling;
    bool consumed = false;
    bool compiler_generated = false;
  };
  std::unordered_map<const clang::Expr *, ExactLiteralOperandSpelling>
      p_exact_literal_operand_spellings;
  unsigned p_canonical_generated_literal_depth = 0;
  unsigned p_rebuild_translation_cache_depth = 0;
  class SemanticExpressionConstruction {
  public:
    SemanticExpressionConstruction(unsigned &depth, const char *context)
        : depth_(depth), context_(context) {
      if (context_ == nullptr || *context_ == '\0' ||
          depth_ == std::numeric_limits<unsigned>::max()) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[semantic-expression-construction]: "
                "invalid semantic expression construction context\n");
        ROSE_ABORT();
      }
      ++depth_;
    }

    ~SemanticExpressionConstruction() {
      if (depth_ == 0) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[semantic-expression-construction]: "
                "context=%s lost its exact construction depth\n",
                context_);
        ROSE_ABORT();
      }
      --depth_;
    }

    SemanticExpressionConstruction(const SemanticExpressionConstruction &) =
        delete;
    SemanticExpressionConstruction &
    operator=(const SemanticExpressionConstruction &) = delete;

  private:
    unsigned &depth_;
    const char *context_;
  };
  // A semantic QualType may contain expression-valued template arguments.
  // Keep that construction role explicit across recursive type translation so
  // those values are built from their constant APValue, never by traversing a
  // source expression into a semantic declaration scope.
  unsigned p_semantic_template_argument_expression_depth = 0;
  std::optional<const clang::DeclContext *>
      p_canonical_template_argument_context;
  clang::NonTypeTemplateParmDecl *resolveCanonicalNonTypeTemplateParameterUse(
      clang::NonTypeTemplateParmDecl *parameter);
  // The same for a function parameter.
  clang::ParmVarDecl *
  resolveCanonicalFunctionParameterUse(clang::ParmVarDecl *parameter) const;
  // A canonical type names a template template parameter through a
  // stand-in that no template declares.  Return the declared parameter at its
  // depth and index in the use's template context; any other parameter is
  // returned unchanged.
  clang::TemplateTemplateParmDecl *resolveCanonicalTemplateTemplateParameterUse(
      clang::TemplateTemplateParmDecl *parameter);
  // A canonical type or expression is interned across templates: its type
  // parameter is the one at `type`'s depth and index in the canonical
  // context, not `written`, which belongs to whichever template produced it
  // first.  Outside a canonical context `written` is returned unchanged.
  const clang::TemplateTypeParmDecl *resolveCanonicalTemplateTypeParameterUse(
      const clang::TemplateTypeParmType *type,
      const clang::TemplateTypeParmDecl *written);
  // Expressions owned only by semantic declarations must be constructed with
  // semantic provenance from their first node. Keep that role explicit while
  // traversing the whole expression so nested requires-parameter scopes and
  // non-expression descendants never acquire a temporary lexical role.
  unsigned p_semantic_expression_subtree_depth = 0;
  std::vector<
      std::pair<const clang::OpaqueValueExpr *, SgCxxArrayInitBinding *>>
      p_array_init_binding_stack;
  struct PseudoObjectConstructionFrame {
    std::map<const clang::OpaqueValueExpr *, SgOpaqueValueBinding *> bindings;
    SgOpaqueValueBindingPtrList captures;
    bool written = false;
  };
  std::deque<PseudoObjectConstructionFrame> p_pseudo_object_construction_frames;
  // Clang models a range-for's written range expression through an implicit
  // __range declaration.  The declaration/name/definition are semantic-only,
  // while the initializer expression remains the exact lexical source owner.
  // Track the exact Clang producer and the three Sage shell nodes rather than
  // a recursive depth: translating the declaration's type can materialize
  // unrelated source declarations, and those must retain lexical provenance.
  std::vector<clang::VarDecl *> p_semantic_range_for_declaration_shell_stack;
  std::unordered_set<SgNode *> p_semantic_range_declaration_shell_nodes;
  // A source-backed declaration can be deliberately absent from the Sage
  // lexical tree (for example, a required system-header template primary).
  // This transaction lets applySourceRange publish its exact physical
  // identity directly as semantic provenance without ever classifying the
  // declaration as a lexical source node.
  std::unordered_set<SgNode *> p_semantic_auxiliary_physical_source_range_nodes;
  // Preserve the completed producer role after the source-range transaction
  // ends.  A semantic auxiliary with exact Clang provenance is neither a
  // lexical source node nor a synthesized node: its auxiliary ownership
  // suppresses lexical publication, while its file information remains the
  // exact source occurrence.
  std::unordered_set<SgNode *> p_semantic_auxiliary_source_nodes;
  // A declaration-local explicit template-id type use must not reuse or
  // mutate the canonical specialization type, whose arguments can correctly
  // be wholly deduced.  Keep this construction mode non-cached.
  unsigned p_explicit_template_id_type_use_depth = 0;
  // Only a TypeLoc-backed explicit template-id transaction has an exact
  // written type surface. Keep that fact distinct from a QualType-backed
  // declaration-local semantic type use: the latter must preserve explicit
  // template arguments, but cannot claim spelling that Clang did not provide.
  unsigned p_explicit_template_id_type_loc_use_depth = 0;
  // A semantic TemplateArgumentList normally owns canonical identities only.
  // A producer that reconstructs an exact written prefix without a usable
  // TemplateArgumentLoc activates this transaction so each argument can keep
  // canonical identity in `type` and a separate per-use spelling in
  // `sourceSpelledType`.
  unsigned p_reconstructed_template_argument_surface_depth = 0;
  // A reference to a function or variable template has the expressions that are
  // written as its arguments, before their conversion to the types of the
  // parameters.  These are the converted arguments for them.
  std::map<const clang::Expr *, clang::TemplateArgument>
      p_converted_reference_arguments;
  std::map<const clang::TemplateParamObjectDecl *, SgVariableSymbol *>
      p_template_parameter_objects;
  // A source UDL owns one lexical token surface plus a distinct semantic call
  // path.  Keep both transactions explicit: VisitUserDefinedLiteral activates
  // the call role, and VisitCallExpr activates semantic construction only while
  // translating its callee and arguments.  The enclosing SgFunctionCallExp
  // therefore remains the lexical owner while every internal call component
  // is generated at its producer.
  unsigned p_user_defined_literal_semantic_call_depth = 0;
  unsigned p_user_defined_literal_semantic_expression_depth = 0;
  // The top entry is the exact Sage function whose Clang statement body is
  // currently being translated. It remains stable across nested on-demand
  // declaration translation (including members of a local class), where the
  // ordinary Sage scope stack can temporarily name another function.
  struct FunctionBodyTranslationOwner {
    const clang::FunctionDecl *clang_declaration = nullptr;
    SgScopeStatement *sage_owner = nullptr;
  };
  std::vector<FunctionBodyTranslationOwner>
      p_function_body_translation_owner_stack;
  // Publishes one exact function-body owner for the lifetime of a body
  // translation, including a constructor's ctor-initializer.
  class FunctionBodyTranslationOwnerScope {
  public:
    FunctionBodyTranslationOwnerScope(
        std::vector<FunctionBodyTranslationOwner> &owner_stack,
        const clang::FunctionDecl *clang_owner, SgScopeStatement *sage_owner)
        : stack_(owner_stack), clang_owner_(clang_owner),
          sage_owner_(sage_owner) {
      if (clang_owner_ == nullptr || sage_owner_ == nullptr) {
        fprintf(stderr, "REX_FRONTEND_INVARIANT[function-body-owner-stack]: "
                        "body translation has no exact Clang/Sage function "
                        "owner\n");
        ROSE_ABORT();
      }
      stack_.push_back({clang_owner_, sage_owner_});
    }
    FunctionBodyTranslationOwnerScope(
        const FunctionBodyTranslationOwnerScope &) = delete;
    FunctionBodyTranslationOwnerScope &
    operator=(const FunctionBodyTranslationOwnerScope &) = delete;
    ~FunctionBodyTranslationOwnerScope() {
      if (stack_.empty() || stack_.back().clang_declaration != clang_owner_ ||
          stack_.back().sage_owner != sage_owner_) {
        fprintf(stderr, "REX_FRONTEND_INVARIANT[function-body-owner-stack]: "
                        "body translation owner stack changed before scope "
                        "exit\n");
        ROSE_ABORT();
      }
      stack_.pop_back();
    }

  private:
    std::vector<FunctionBodyTranslationOwner> &stack_;
    const clang::FunctionDecl *clang_owner_;
    SgScopeStatement *sage_owner_;
  };
  // A deduced function return type can name a lambda closure whose expression
  // is owned by that function body.  The type is required while the signature
  // is still under construction, before the defining function builder creates
  // its body placeholder.  Publish the one real body scope as an explicit
  // pending transaction so the closure and the later CompoundStmt producer
  // share one identity instead of temporarily assigning the closure to an
  // ambient class/global scope.
  std::unordered_map<const clang::FunctionDecl *, SgBasicBlock *>
      p_pending_function_body_scopes;
  // The same for the blocks inside of such a body.
  std::unordered_map<const clang::CompoundStmt *, SgBasicBlock *>
      p_pending_inner_blocks;
  // A lambda body can be instantiated after the captured declaration's
  // original function cache has been retired.  The LambdaExpr producer
  // already resolves every capture to one exact Sage declaration; preserve
  // that typed semantic edge by call-operator/captured-declaration identity
  // for the later body-reference producer.
  std::map<std::pair<const clang::FunctionDecl *, const clang::ValueDecl *>,
           SgInitializedName *>
      p_lambda_capture_declaration_map;
  // VisitLambdaExpr is the unique producer that upgrades the closure's
  // canonical call-operator signature to the body-owning definition.  Keep
  // that phase explicit so pre-source type dependencies and class population
  // cannot publish preliminary parameters as final identities.
  std::unordered_set<const clang::FunctionDecl *>
      p_lambda_call_operator_definition_transactions;
  // Clang gives an init-capture VarDecl the enclosing lexical function as its
  // declaration context even though the declaration is semantically owned by
  // the lambda call operator's body.  VisitLambdaExpr publishes that exact
  // VarDecl -> call-operator relation before translating the body and retains
  // it until every capture has been materialized.  VisitVarDecl must consume
  // this typed transaction; the ambient enclosing function is never a valid
  // fallback owner.
  struct LambdaInitCaptureOwnerFrame {
    const clang::FunctionDecl *call_operator = nullptr;
    std::unordered_set<const clang::VarDecl *> declarations;
  };
  std::vector<LambdaInitCaptureOwnerFrame> p_lambda_init_capture_owner_stack;
  using ContextualLocalTypeDeclarationKey =
      std::tuple<uintptr_t, unsigned, unsigned, unsigned, uintptr_t>;
  // Clang clones local type declarations for a concrete function-template
  // body but can retain the primary declaration in shared TypedefType and
  // RecordType nodes. Key the translated local identity by its exact active
  // Sage function, source declaration surface, and declaration scope. The
  // scope component is required because Clang can also reuse one local
  // declaration while rebuilding a different statement block inside the same
  // Sage function.
  std::map<ContextualLocalTypeDeclarationKey, SgDeclarationStatement *>
      p_contextual_local_type_declaration_map;
  std::unordered_map<const clang::Type *, SgNode *> p_type_translation_map;
  using ContextualTypeTranslationKey =
      std::tuple<uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t,
                 uintptr_t, bool, std::uint64_t>;
  // Dependent types and member-owned typedef/using types cannot be keyed by
  // their Clang Type pointer alone: Clang shares those nodes across template
  // declarations while their exact Sage names and owners come from the active
  // translation context.  Preserve that distinction in the cache key instead
  // of rebuilding duplicate semantic identities on every reference.
  std::map<ContextualTypeTranslationKey, SgNode *>
      p_contextual_type_translation_map;
  std::map<uintptr_t, SgType *> p_qualified_type_translation_map;
  // The type of each parameter pack inside of an expansion, where the pack is
  // written without its ellipsis.
  std::unordered_map<SgTemplateType *, SgTemplateType *>
      p_unexpanded_template_parameter_uses;
  std::map<clang::RecordDecl *, SgType *> p_record_decl_type_map;
  std::map<clang::RecordDecl *, SgClassDeclaration *>
      p_record_type_placeholder_decl_map;
  // Source syntax can contribute additional lexical class redeclaration
  // surfaces that do not correspond one-to-one with a Clang RecordDecl (for
  // example, a class-owned friend declaration or an explicit-instantiation
  // directive child).  Register those surfaces with their canonical Sage
  // family while they are constructed so publishing a later definition can
  // complete every semantic edge atomically.
  std::unordered_map<SgClassDeclaration *,
                     std::unordered_set<SgClassDeclaration *>>
      p_class_redeclaration_surfaces;
  // A closure record is built before its SgLambdaExp exists. The lambda
  // visitor publishes the exact attached source scope for that bounded
  // construction transaction; VisitRecordDecl must consume the same entry.
  std::unordered_map<const clang::CXXRecordDecl *, SgScopeStatement *>
      p_lambda_closure_construction_output_owners;
  std::map<clang::DeclContext *, SgScopeStatement *> p_decl_context_map;
  std::map<SgFunctionDefinition *, const clang::Stmt *> p_function_body_map;
  SgGlobal *p_global_scope;

  RoseOpenMPPragmaCallback *p_openmp_pragma_callback;
  using PragmaIndex = RoseOpenMPPragmaCallback::PragmaIndex;
  std::set<PragmaIndex> p_consumed_pragmas;
  // An expression, a parameter or an enumerator next to the pragma
  using PragmaNeighbor =
      llvm::PointerUnion<const clang::Expr *, const clang::Decl *>;
  using AttachedPragmaOwner =
      std::pair<PragmaNeighbor, PreprocessingInfo::RelativePositionType>;
  using LexicalPragmaOwner =
      std::variant<const clang::DeclContext *, const clang::CompoundStmt *,
                   AttachedPragmaOwner>;
  std::map<LexicalPragmaOwner, std::vector<PragmaIndex>> p_lexical_pragmas;

  // Canonical template/argument identity and exact native alias dependencies;
  // formatted source names are not identity keys.
  std::unordered_map<ClangTemplateInstantiationCacheKey,
                     SgDeclarationStatement *,
                     ClangTemplateInstantiationCacheKeyHash>
      p_template_inst_cache;
  struct CapturedPragma {
    clang::FileID physical_file_id;
    unsigned physical_line;
    std::string filename;
    unsigned line;
    unsigned column;
    unsigned end_line;
    unsigned end_column;
    std::string text;
    std::string source_text;
    bool is_structured_directive;
    bool is_rose_semantic;
    SgPragmaDeclaration::cxx_macro_expansion_list macro_expansions;
    // The text in the source file, and the position in the token stream
    clang::SourceRange physical_range;
    clang::SourceRange lexical_range;
    // Not set for the directive of an attribute
    std::optional<PragmaIndex> index;
    bool is_macro_fragment = false;
  };
  CapturedPragma describePragma(PragmaIndex index) const;
  std::map<unsigned, std::vector<CapturedPragma>> p_openmp_attribute_pragmas;
  void prepareOpenMPAttributePragmas();
  void collectOpenMPAttributePragmas(clang::Stmt *stmt,
                                     std::vector<CapturedPragma> &pragmas);

  // Recursion guard for decl translation to avoid re-entrant Traverse()
  // calls (e.g., when forcing translation of direct callees).
  std::set<clang::Decl *> p_decl_translation_in_progress;
  // Constructor translation has a specialized second phase for initializer
  // lists and constructor modifiers after the common function declaration is
  // published. Translating the owner class can complete that exact phase
  // while an earlier traversal of the same Clang constructor is suspended.
  // A function-template-local class can reuse one Clang constructor identity
  // for multiple concrete Sage definitions. Record the exact contextual
  // identity so a suspended traversal consumes only completion in its own
  // class. The semantic first declaration and later defining source
  // declaration are distinct typed surfaces in one reciprocal family; record
  // each completed surface so neither suppresses the other's initializer-list
  // transaction.
  using ConstructorPostTranslationKey =
      std::pair<clang::CXXConstructorDecl *, SgClassDefinition *>;
  std::map<ConstructorPostTranslationKey,
           std::set<SgMemberFunctionDeclaration *>>
      p_completed_constructor_post_translations;
  // A physical function body can be intentionally unrepresented only after
  // the function producer proves that the exact body has neither an emission
  // surface nor a required semantic-analysis owner.  Preserve that completed
  // definition-free transaction explicitly.  The semantic scope is part of
  // the key because one Clang identity can be materialized in multiple
  // contextual Sage owners while instantiating a function-local class.
  using DefinitionFreeSemanticFunctionCompletionKey =
      std::pair<clang::FunctionDecl *, SgScopeStatement *>;
  std::map<DefinitionFreeSemanticFunctionCompletionKey, SgFunctionDeclaration *>
      p_completed_definition_free_semantic_functions;
  // Track declarations translated on demand so their construction selects
  // semantic-only versus exact source ownership before publication.
  std::set<clang::Decl *> p_decl_translation_on_demand;
  enum class OnDemandSourcePublicationState {
    e_semantic_publication_complete,
    e_lexical_publication_in_progress
  };
  // A source-written function or typedef can be needed semantically before its
  // lexical DeclContext is traversed.  Record that bounded two-phase
  // transaction explicitly.  Functions replace the preliminary semantic
  // identity with a source declaration in the same family; typedefs preserve
  // their one type identity and transfer its explicitly pending auxiliary
  // owner to the exact lexical surface.  A cached node is never treated as
  // implicitly complete merely because a later traversal might encounter it.
  std::unordered_map<clang::Decl *, OnDemandSourcePublicationState>
      p_on_demand_source_publication_state;
  // The semantic declarations that source declarations of the same function,
  // the last of which is the key, replaced.  No Clang declaration maps to them.
  std::map<SgFunctionDeclaration *, std::vector<SgFunctionDeclaration *>>
      p_replaced_semantic_functions;
  // The friends that name a member function, by its first Clang declaration.
  std::unordered_map<const clang::FunctionDecl *,
                     std::vector<SgMemberFunctionDeclaration *>>
      p_friend_member_functions;
  // A class specialization can be required through a QualType before the
  // source-order walk reaches its written explicit-instantiation declaration.
  // The first transaction publishes only the canonical semantic class; the
  // exact Clang declaration must be revisited later to create its directive.
  std::set<clang::ClassTemplateSpecializationDecl *>
      p_deferred_explicit_class_instantiation_publications;
  // Clang can attach a borrowed source range to a synthesized function body
  // (implicit special members commonly use the class-name location), and
  // instantiated functions can retain the pattern body's ranges.  While an
  // exactly semantic function definition is being populated, every owned
  // statement/expression must be born with semantic provenance; physical
  // coordinates are construction evidence, not a second lexical surface.
  unsigned p_semantic_function_body_traversal_depth = 0;
  // TraverseOnDemand deliberately suspends the caller's expression/body
  // provenance while constructing an independent declaration.  Preserve only
  // the fact that the request originated in a semantic-only function body so a
  // function-local declaration with borrowed pattern coordinates cannot open a
  // nonexistent future lexical-publication transaction.
  unsigned p_on_demand_declaration_from_semantic_function_body_traversal_depth =
      0;
  // A declaration producer that has already assigned its exact typed source
  // or semantic provenance may call the generic Clang base visitors for
  // attributes and modifiers only.  During that bounded call, VisitDecl must
  // validate the producer's provenance instead of overwriting it from a
  // pattern/reused Clang range.  The base visitors can translate other
  // declarations (for example a record named by an alignas operand) whose
  // producers make their own bounded calls, so the state is per declaration.
  std::unordered_set<SgNode *> p_declarations_with_finalized_provenance;
  // Track class definitions already populated to avoid duplicate member
  // insertion during on-demand/re-entrant translation.
  std::set<const SgClassDefinition *> p_record_definitions_populated;
  // Some on-demand record lookups only need a class-definition shell so
  // member functions can attach to the correct scope. Allow those lookups to
  // defer recursive C++ member population until the real class traversal.
  unsigned p_defer_on_demand_cxx_record_population_depth = 0;
  // Function signatures must publish their exact declaration before lowering
  // default arguments.  A default can call the function currently being
  // declared (constructors are a common case), so translating it while the
  // parameter-list shell is built would re-enter an unpublished declaration.
  unsigned p_defer_parameter_default_argument_depth = 0;
  struct BindingStorageConstruction {
    clang::DecompositionDecl *decomposition;
    SgDeclarationScope *scope;
  };
  std::unordered_map<const clang::VarDecl *, BindingStorageConstruction>
      p_binding_storage_constructions;
  // A semantic function declaration and a source-written function declaration
  // require different parameter provenance at construction.  Clang can expose
  // the parameter objects of an instantiated/redeclared signature with one
  // exact FunctionDecl as their DeclContext while the signature being built is
  // another exact FunctionDecl.  Record only that producer-proven relationship;
  // canonical declaration-family membership is too broad and can leak an
  // outer semantic policy into a re-entrant source redeclaration.
  struct FunctionParameterConstructionFrame {
    const clang::FunctionDecl *declaration = nullptr;
    const clang::FunctionDecl *parameter_owner = nullptr;
    bool semantic = false;
    SgDeclarationScope *declaration_scope = nullptr;
    // The scope current when the declarator's construction began.
    SgScopeStatement *enclosing_scope = nullptr;
    SgFunctionParameterList *parameter_list = nullptr;
    // The parameters that an explicit instantiation writes.  They belong to no
    // function.
    llvm::ArrayRef<clang::ParmVarDecl *> instantiation_parameters;
    std::pair<const clang::ParmVarDecl *, SgType *> semantic_parameter_type{};
    clang::QualType semantic_parameter_qual_type;
    SgInitializedName *written_parameter = nullptr;
    std::set<const clang::TagDecl *> source_declarator_tags;

    bool ownsParameterUnderConstruction(SgInitializedName *parameter) const {
      if (parameter == nullptr || declaration_scope == nullptr ||
          parameter->get_scope() != declaration_scope ||
          parameter->get_declptr() != nullptr)
        return false;
      if (parameter->get_parent() == declaration_scope)
        return true;
      return parameter_list != nullptr &&
             parameter->get_parent() == parameter_list &&
             parameter_list->get_parent() == nullptr &&
             std::count(parameter_list->get_args().begin(),
                        parameter_list->get_args().end(), parameter) == 1;
    }
  };
  std::deque<FunctionParameterConstructionFrame>
      p_function_parameter_construction_stack;
  // The innermost signature under construction for the function that owns
  // `body_owner`'s body.  A type in that signature, such as a deduced return
  // type, can reach a local class or closure of the body before the body is
  // translated.
  const FunctionParameterConstructionFrame *
  activeSignatureFrameForBody(const clang::FunctionDecl *body_owner) const;
  SgType *
  constructFunctionParameterType(FunctionParameterConstructionFrame &frame);
  enum class ParameterCloneRole { semantic_lookup, lexical_lookup, written };
  SgInitializedName *cloneParameter(SgInitializedName *source,
                                    const clang::ParmVarDecl *parameter,
                                    SgType *type, ParameterCloneRole role);
  struct FunctionTypeParameterConstructionFrame {
    SgFunctionParameterScope *scope;
    const clang::FunctionProtoType *type;
    std::unordered_map<const clang::ParmVarDecl *, SgInitializedName *>
        parameters;
  };
  std::vector<FunctionTypeParameterConstructionFrame>
      p_function_type_parameter_construction_stack;
  struct FunctionExceptionConstructionFrame {
    const clang::FunctionProtoType *type;
    bool semantic;
    size_t body_depth;
  };
  const FunctionExceptionConstructionFrame *p_function_exception_construction =
      nullptr;
  // Requires-expression local parameters are ParmVarDecl nodes, but their
  // exact semantic owner is a RequiresExprBodyDecl rather than a
  // FunctionDecl. Keep that distinct producer transaction explicit so the
  // general parameter visitor never has to infer ownership from an ambient
  // scope.
  struct RequiresParameterConstructionFrame {
    const clang::RequiresExpr *expression = nullptr;
    SgFunctionParameterScope *scope = nullptr;
    std::set<const clang::ParmVarDecl *> parameters;
    std::unordered_map<const clang::ParmVarDecl *, SgInitializedName *>
        translated_parameters;
    SgInitializedName *written_parameter = nullptr;
  };
  std::vector<RequiresParameterConstructionFrame>
      p_requires_parameter_construction_stack;
  // Non-function declarators can introduce tags below nested pointer, array,
  // and function-type layers.  The declaration node does not exist when its
  // TypeLoc is translated, so keep the exact detached source scope and the
  // finite set of Clang tag identities in one bounded producer transaction.
  struct SourceDeclaratorTagConstructionFrame {
    const clang::Decl *owner = nullptr;
    SgDeclarationScope *declaration_scope = nullptr;
    std::set<const clang::TagDecl *> source_declarator_tags;
    std::string context;
  };
  std::vector<SourceDeclaratorTagConstructionFrame>
      p_source_declarator_tag_construction_stack;
  // A direct elaborated tag introduction in a declarator (for example the
  // `struct dirent` in a function-pointer field type) is ultimately owned by
  // the typed declaration's base-type edge.  The declaration does not exist
  // while its TypeLoc is translated, so publish the exact semantic scope and
  // Clang identity for that bounded construction phase.
  struct DeclaratorOwnedTagIntroductionConstructionFrame {
    const clang::Decl *owner = nullptr;
    const clang::TagDecl *source_tag = nullptr;
    const clang::TagDecl *canonical_tag = nullptr;
    SgScopeStatement *semantic_scope = nullptr;
    std::string context;
  };
  std::vector<DeclaratorOwnedTagIntroductionConstructionFrame>
      p_declarator_owned_tag_introduction_construction_stack;
  // Track tag declarations defined inline in declarators (even when Clang does
  // not mark them as embedded) so their builders select embedded-child
  // ownership and never publish a standalone lexical surface.
  std::set<const clang::TagDecl *> p_inline_tag_decls;
  // A source-defined tag written inside a type operand/declarator must be
  // constructed in the exact semantic symbol scope of that typed owner.
  // Recursive TypeLoc translation can run under an unrelated active scope, so
  // the owner must publish that scope explicitly: the canonical semantic shell
  // and symbol are born there, while the source defining declaration stays
  // detached until its typed owner adopts it directly.
  struct TypedOwnerTagConstruction {
    const clang::TagDecl *source_tag = nullptr;
    const clang::TagDecl *canonical_tag = nullptr;
    SgScopeStatement *semantic_scope = nullptr;
    SgDeclarationStatement *defining_declaration = nullptr;
    std::string context;
  };
  std::vector<TypedOwnerTagConstruction> p_typed_owner_tag_construction_stack;
  // Track friend declarations that explicitly used a global qualifier ("::")
  // so we can preserve it during translation/unparsing.
  std::set<const clang::Decl *> p_explicit_global_friend_decls;
  // A hidden friend has two identities that must not be conflated.  Its
  // source surface is lexically owned by the class, while references bind to
  // the durable namespace/global declaration family that owns the symbol.
  // Keep both mappings explicit: declaration traversal uses the lexical map
  // to preserve source structure, and expression translation uses the
  // callable map to preserve semantic identity.
  std::unordered_map<const clang::FunctionDecl *, SgFunctionDeclaration *>
      p_hidden_friend_function_decl_map;
  std::unordered_map<const clang::FunctionDecl *, SgFunctionDeclaration *>
      p_hidden_friend_callable_decl_map;
  struct ReceiverMemberResolutionCacheEntry {
    bool has_cached_result = false;
    SgMemberFunctionDeclaration *resolved_decl = nullptr;
    const SgDeclarationStatementPtrList *member_list = nullptr;
    size_t member_list_size = 0;
  };
  // Member-expression lowering can repeatedly resolve the same Clang method
  // against the same receiver class scope (for example the generated
  // `isSg*` helpers in `Cxx_Grammar.C`). Cache those scope-local resolutions
  // until the class declaration list changes.
  std::map<std::pair<const clang::Decl *, const SgScopeStatement *>,
           ReceiverMemberResolutionCacheEntry>
      p_receiver_member_resolution_cache;
  // Track when we are translating a for-init so we avoid appending decls
  // directly into the enclosing scope statement list.
  bool p_in_for_init_translation = false;
  // A condition variable is constructed before its if/for/while/switch node
  // publishes the dedicated condition edge.  Record that exact typed owner so
  // VisitVarDecl keeps the declaration detached for the statement producer;
  // Clang's FunctionDecl context cannot represent this lexical relationship.
  std::vector<PendingConditionDeclarationConstruction>
      p_pending_condition_declaration_scope_stack;
  SgScopeStatement *activePendingConditionDeclarationScopeFor(
      const clang::VarDecl *declaration) const {
    if (declaration == nullptr) {
      return nullptr;
    }

    for (auto frame = p_pending_condition_declaration_scope_stack.rbegin();
         frame != p_pending_condition_declaration_scope_stack.rend(); ++frame) {
      if (frame->statement == nullptr || frame->scope == nullptr) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[condition-declaration-transaction]: "
                "active condition frame is incomplete\n");
        ROSE_ABORT();
      }

      unsigned direct_declaration_count = 0;
      unsigned exact_declaration_count = 0;
      for (const clang::Decl *direct_declaration : frame->statement->decls()) {
        ++direct_declaration_count;
        if (direct_declaration == declaration) {
          ++exact_declaration_count;
        }
      }
      if (exact_declaration_count == 0) {
        continue;
      }
      if (exact_declaration_count != 1 || direct_declaration_count != 1) {
        fprintf(stderr,
                "REX_FRONTEND_INVARIANT[condition-declaration-transaction]: "
                "condition DeclStmt does not own exactly one exact "
                "declaration\n");
        ROSE_ABORT();
      }
      return frame->scope;
    }
    return nullptr;
  }
  // A DeclStmt owns only its exact direct Clang declarations.  Keep that
  // identity and its lexical Sage scope together so re-entrant on-demand
  // translation cannot inherit an unrelated ambient "inside DeclStmt" flag.
  struct DeclStatementConstruction {
    const clang::DeclStmt *statement = nullptr;
    SgScopeStatement *lexical_scope = nullptr;
    SgStatement *typed_child_owner = nullptr;
    std::unordered_set<const clang::Decl *> direct_declarations;
  };
  // Translation is re-entrant: resolving one declaration can push nested
  // declaration-statement frames while a caller still holds the exact active
  // frame returned below.  A vector would invalidate that pointer whenever a
  // nested push reallocates its storage.  A deque preserves references and
  // pointers to existing elements across pushes at either end.
  std::deque<DeclStatementConstruction> p_decl_statement_constructions;
  // Removes the frame that beginDeclStatementConstruction published.
  struct DeclStatementConstructionGuard {
    std::deque<DeclStatementConstruction> &frames;
    const clang::DeclStmt *statement;
    ~DeclStatementConstructionGuard();
  };
  // Publishes the construction frame of a source DeclStmt, wherever it
  // occurs (a block or a for-init), in the current lexical scope.  A
  // declaration statement that a statement owns through a typed edge (a
  // for-init) names that owner; its declarations stay detached for it.
  [[nodiscard]] DeclStatementConstructionGuard
  beginDeclStatementConstruction(clang::DeclStmt *decl_stmt,
                                 SgStatement *typed_child_owner = nullptr);
  const DeclStatementConstruction *
  activeDeclStatementConstructionFor(const clang::Decl *declaration) const {
    if (declaration == nullptr) {
      return nullptr;
    }
    for (auto frame = p_decl_statement_constructions.rbegin();
         frame != p_decl_statement_constructions.rend(); ++frame) {
      if (frame->direct_declarations.count(declaration) != 0) {
        return &*frame;
      }
    }
    return nullptr;
  }
  struct TypedStatementChildConstruction {
    const clang::Stmt *statement = nullptr;
    SgStatement *owner = nullptr;
    const char *context = nullptr;
  };
  std::vector<TypedStatementChildConstruction>
      p_typed_statement_child_constructions;
  const TypedStatementChildConstruction *
  activeTypedStatementChildConstructionFor(const clang::Stmt *statement) const {
    if (statement == nullptr) {
      return nullptr;
    }
    for (auto frame = p_typed_statement_child_constructions.rbegin();
         frame != p_typed_statement_child_constructions.rend(); ++frame) {
      if (frame->statement == statement) {
        return &*frame;
      }
    }
    return nullptr;
  }
  SgNode *statementConstructionOwner(const clang::Stmt *statement,
                                     const char *context) const;
  // Some source-backed contexts, such as function return type syntax, must
  // preserve an explicitly written template-id even when it names the same
  // specialization as a defaulted or injected form.
  unsigned p_force_written_template_specialization_depth = 0;
  // Default template type arguments have no separate declaration reference
  // on which to store their exact qualifier. Preserve explicitly written
  // qualified named types, including aliases and tags, in the source type
  // subtree instead of lowering them to an unqualified semantic type.
  unsigned p_force_written_named_type_qualification_depth = 0;
  std::vector<SgScopeStatement *> p_type_loc_semantic_owner_scope_stack;
  // Preserve explicitly written qualification while lowering out-of-line
  // member signatures. These translations intentionally use the enclosing
  // class scope for template-parameter lookup, but that should not erase the
  // qualifier as written in the source.
  unsigned p_preserve_current_class_qualifier_depth = 0;
  // Clang sometimes represents a template parameter reference only by its
  // exact depth/index identity. Keep the active declaration contexts so type
  // translation can resolve that identity against the owning parameter list.
  std::vector<const clang::DeclContext *>
      p_template_parameter_decl_context_stack;
  // A source declaration may rename template parameters from an earlier
  // redeclaration (out-of-line class-template members are the common case).
  // While that declaration is under construction, keep its exact Clang list
  // paired with the Sage syntax nodes that the declaration will adopt.  This
  // is deliberately transaction-local: the global declaration map continues
  // to name the canonical semantic parameter identity and never points at a
  // detached construction node.
  struct TemplateParameterSurfaceFrame {
    const clang::TemplateParameterList *clang_parameters = nullptr;
    const SgTemplateParameterPtrList *sage_parameters = nullptr;
    SgDeclarationStatement *owner = nullptr;
    const SgTemplateParameterPtrList *semantic_parameters = nullptr;
    SgDeclarationScope *construction_scope = nullptr;
    // The scope of a declaration that is built after its parameters
    SgScopeStatement *pending_scope = nullptr;
  };
  std::vector<TemplateParameterSurfaceFrame> p_template_parameter_surface_stack;
  class OuterTemplateHeaders;
  // Partial specializations whose members still have to be translated, with
  // the parameters that the members name.
  std::map<clang::ClassTemplatePartialSpecializationDecl *,
           TemplateParameterSurfaceFrame>
      p_unpopulated_partial_specializations;
  void translateClassTemplateAround(clang::CXXRecordDecl *member);
  void populatePartialSpecialization(
      clang::ClassTemplatePartialSpecializationDecl *partial,
      SgClassDefinition *definition);
  // Constructor initializers are translated by VisitCXXConstructorDecl after
  // the common function producer has completed.  Preserve the exact
  // source-written Clang/Sage template-parameter pairs across that one typed
  // phase boundary; rebuilding them from the semantic class owner aliases an
  // out-of-line header's distinct parameter declarations.
  struct PostTranslationTemplateParameterSurface {
    const clang::TemplateParameterList *clang_parameters = nullptr;
    std::unique_ptr<SgTemplateParameterPtrList> sage_parameters;
    SgDeclarationStatement *owner = nullptr;
    const SgTemplateParameterPtrList *semantic_parameters = nullptr;
  };
  std::unordered_map<const clang::Decl *,
                     std::vector<PostTranslationTemplateParameterSurface>>
      p_post_translation_template_parameter_surfaces;
  SgDeclarationScope *currentTemplateParameterConstructionScope() const {
    for (auto frame = p_template_parameter_surface_stack.rbegin();
         frame != p_template_parameter_surface_stack.rend(); ++frame) {
      if (frame->construction_scope != nullptr) {
        return frame->construction_scope;
      }
    }
    return nullptr;
  }
  ClangTemplateParameterContextStack p_exact_template_parameter_stack;
  // Clang can retain a member typedef from a class-template pattern as the
  // written result type of an instantiated member function when the typedef's
  // canonical type does not itself depend on template arguments.  Keep the
  // concrete member-call owner while translating that result type so the Sage
  // type is owned by the specialization rather than the primary template.
  std::vector<const clang::ClassTemplateSpecializationDecl *>
      p_member_call_specialization_context_stack;

  const clang::DeclContext *currentTemplateParameterDeclContext() const {
    return p_template_parameter_decl_context_stack.empty()
               ? nullptr
               : p_template_parameter_decl_context_stack.back();
  }
  const clang::ClassTemplateSpecializationDecl *
  currentMemberCallSpecializationContext() const {
    return p_member_call_specialization_context_stack.empty()
               ? nullptr
               : p_member_call_specialization_context_stack.back();
  }
  const clang::TemplateTypeParmDecl *
  resolveExactTemplateTypeParameterDeclaration(unsigned depth,
                                               unsigned index) const {
    return llvm::cast_or_null<clang::TemplateTypeParmDecl>(
        p_exact_template_parameter_stack.find(depth, index));
  }

  // Deferred body-completion queue for semantic functions discovered while
  // traversing user code.  Initial traversal publishes the exact declaration
  // and callable type only; Phase C lowers the body after declaration owners
  // are complete.  This includes implicit function-template instantiations and
  // semantic-only class members discovered through on-demand header
  // dependencies.
  std::vector<clang::FunctionDecl *> p_pending_function_body_completions;
  std::set<clang::FunctionDecl *> p_pending_function_body_completions_set;
  // Queue membership records future work and must never authorize body
  // construction during an owner-population transaction.  Only the exact
  // declaration currently consumed by Phase C is active.
  std::set<clang::FunctionDecl *> p_active_function_body_completions;

  struct PendingConstructorPostTranslation {
    clang::CXXConstructorDecl *constructor = nullptr;
    SgMemberFunctionDeclaration *published = nullptr;
    SgMemberFunctionDeclaration *surface = nullptr;
    std::vector<PostTranslationTemplateParameterSurface> template_parameters;
  };
  struct ClassDefinitionPopulationFrame {
    clang::RecordDecl *record = nullptr;
    SgClassDefinition *definition = nullptr;
    bool members_ready = false;
    std::vector<PendingConstructorPostTranslation> pending_constructors;
  };
  // Function-local classes remain structurally detached from their enclosing
  // function until the DeclStmt commits.  This exact construction frame lets
  // complete-class member lookup reuse declarations already published in the
  // active class without accepting identities from another function body.
  std::vector<ClassDefinitionPopulationFrame>
      p_class_definition_population_stack;

  // Deferred translation queue for implicit class template specializations.
  // Translating these while the primary template is still being constructed
  // can expose synthetic first-nondefining declarations before the real
  // defining declaration is available in source order.
  std::vector<clang::ClassTemplateSpecializationDecl *>
      p_pending_implicit_class_template_specializations;
  std::set<clang::ClassTemplateSpecializationDecl *>
      p_pending_implicit_class_template_specializations_set;
  // Implicit specializations of variable templates that the walk of a class or
  // a namespace has passed
  std::vector<clang::VarTemplateSpecializationDecl *>
      p_pending_implicit_variable_template_specializations;
  bool postponeImplicitVariableSpecialization(clang::Decl *declaration);
  clang::CompilerInstance *const p_compiler_instance;
  SagePreprocessorRecord *p_sage_preprocessor_recorder;
  SgSourceFile *p_sage_source_file; // Parent file for connecting global scope

  Language language;

  SgSymbol *GetSymbolFromSymbolTable(clang::NamedDecl *decl);

  SgScopeStatement *resolveScopeFromDeclContext(clang::DeclContext *context);
  //! What the source writes for one explicit instantiation.
  struct ExplicitInstantiationSource {
    std::size_t declaration_begin_index = 0; //!< after the word `template`
    std::size_t name_index = 0;              //!< the name without its qualifier
    std::size_t semicolon_index = 0;
    clang::SourceRange declaration_range; //!< without the semicolon
    clang::SourceRange directive_range;
    SourceQualification qualification; //!< of the name
  };
  ExplicitInstantiationSource explicitInstantiationSource(
      const clang::ExplicitInstantiationDecl &record) const;
  SgTemplateInstantiationDirectiveStatement *
  translateExplicitInstantiation(clang::ExplicitInstantiationDecl &record);
  SgVariableDeclaration *
  declareInstantiatedVariable(const clang::ExplicitInstantiationDecl &record,
                              const ExplicitInstantiationSource &source);
  SgFunctionDeclaration *declareInstantiatedFunction(
      const clang::ExplicitInstantiationDecl &record,
      const ExplicitInstantiationSource &source,
      SgTemplateInstantiationDirectiveStatement *directive);
  SgFunctionType *buildWrittenFunctionType(
      const clang::FunctionDecl *function_decl,
      llvm::ArrayRef<clang::ParmVarDecl *> source_parameters,
      bool exception_specification_is_written, SgFunctionType *existing_type,
      SgType *syntax_return_type, SgFunctionParameterList *syntax_parameters);
  SgNode *lookupUsingDeclTargetNode(clang::Decl *decl);
  SgNode *resolveUsingDeclTargetNode(clang::Decl *decl);
  bool extractUsingTargetFromNode(SgNode *target_node,
                                  SgDeclarationStatement *&target_decl,
                                  SgInitializedName *&target_init);
  bool extractUsingTargetFromSymbol(SgSymbol *symbol,
                                    SgDeclarationStatement *&target_decl,
                                    SgInitializedName *&target_init);

  void attachSymbolToExactScope(SgSymbol *symbol, SgScopeStatement *scope);
  void requireSymbolInExactScope(SgSymbol *symbol, SgScopeStatement *scope,
                                 const char *context);
  void requireMemberFunctionScope(SgFunctionDeclaration *decl,
                                  SgClassDefinition *parent_def);
  SgSymbol *buildSymbolForDeclaration(SgDeclarationStatement *decl);
  SgFunctionDeclaration *
  publishHiddenFriendCallable(clang::FunctionDecl *clang_decl,
                              SgFunctionDeclaration *surface_decl);
  void registerDeclarationSymbol(SgDeclarationStatement *decl);
  SgFunctionRefExp *buildFunctionReference(SgFunctionSymbol *symbol,
                                           clang::QualType type, bool semantic);
  void
  ensureDeclInScopeChildList(SgDeclarationStatement *decl,
                             SgScopeStatement *scope,
                             const char *context = "ClangToSageTranslator");
  void detachDeclFromScopeChildList(SgDeclarationStatement *decl,
                                    SgScopeStatement *scope);
  SgScopeStatement *
  activeFunctionBodyOwnerForDeclaration(clang::Decl *decl) const;
  SgClassDefinition *
  activeClassDefinitionOwnerForRecord(clang::RecordDecl *record,
                                      const char *context) const;
  SgClassDefinition *
  activeClassDefinitionOwnerForDeclaration(clang::Decl *decl,
                                           const char *context) const;
  SgClassDefinition *exactClassDefinitionOwnerForFieldTranslation(
      clang::ValueDecl *field, SgNode *translation, const char *context) const;
  SgClassDefinition *exactClassDefinitionOwnerForFunctionTranslation(
      clang::Decl *function, SgNode *translation, const char *context);
  bool declaration_has_exact_lexical_source_ownership(
      SgDeclarationStatement *declaration) const;
  bool declaration_has_exact_source_surface_ownership(
      SgDeclarationStatement *declaration) const;
  bool declaration_has_exact_auxiliary_ownership(
      SgDeclarationStatement *declaration) const;
  SgScopeStatement *
  validate_exact_auxiliary_owner(SgDeclarationStatement *declaration,
                                 const char *operation) const;
  size_t exact_direct_structural_successor_count(SgNode *owner,
                                                 SgNode *child) const;
  bool activeSourceFunctionBodyDeclStmtOwnsDeclaration(
      clang::Decl *decl, SgScopeStatement *structural_scope) const;
  SgDeclarationStatement *lookupContextualLocalTypeDeclaration(
      clang::NamedDecl *decl, SgScopeStatement *active_function,
      SgNode *construction_locus, const char *context) const;
  bool localDeclarationMatchesCurrentConstruction(
      clang::Decl *decl, SgDeclarationStatement *declaration,
      SgScopeStatement *active_function, SgNode *construction_locus,
      const char *context) const;
  void publishContextualLocalTypeDeclaration(
      clang::NamedDecl *decl, SgScopeStatement *active_function,
      SgDeclarationStatement *declaration, SgNode *construction_locus,
      const char *context);
  SgInitializedName *
  lookupActiveFunctionBodyParameter(const clang::ParmVarDecl *parameter);
  // The current scope, or the one around the requires expressions whose
  // parameters are being used.
  SgScopeStatement *scopeAroundRequiresExpressions() const;
  SgInitializedName *
  lookupFunctionParameterFromOwner(const clang::ParmVarDecl *parameter);
  SgInitializedName *
  lookupActiveRequiresExpressionParameter(const clang::ParmVarDecl *parameter);
  SgInitializedName *
  lookupParameterFromExactOwner(const clang::ParmVarDecl *parameter);
  SgNode *lookupCachedTranslationForTraverse(clang::Decl *decl,
                                             bool *needs_translation);
  // The parameter in the header that a use refers to
  SgTemplateParameter *
  resolveTemplateTemplateParameter(clang::TemplateTemplateParmDecl *parameter,
                                   const char *context);
  SgDeclarationStatement *
  resolveNonrealTemplateDeclarationTarget(clang::Decl *template_decl,
                                          const char *context);
  SgFunctionDeclaration *
  requireSelectedFunctionDeclaration(clang::FunctionDecl *selected);
  enum class DeclarationLookupPurpose { Ordinary, SelectedCallableReference };
  SgDeclarationStatement *lookupExactSgDeclarationForClangDecl(
      clang::Decl *key, bool allow_on_demand,
      DeclarationLookupPurpose purpose = DeclarationLookupPurpose::Ordinary);
  SgDeclarationStatement *lookupSgDeclarationForClangDecl(clang::Decl *key,
                                                          bool allow_on_demand);
  SgClassDeclaration *
  lookupRecordTypePlaceholderDecl(clang::RecordDecl *record_decl) const;
  SgType *
  buildUnqualifiedWrittenRecordMemberType(const clang::Type *written_type,
                                          SgScopeStatement *scope);
  SgClassDeclaration *
  buildRecordTypePlaceholderDecl(clang::RecordDecl *record_decl);
  void cacheRecordTypePlaceholderDecl(clang::RecordDecl *record_decl,
                                      SgClassDeclaration *decl);
  void bindClassRedeclarationSurface(SgClassDeclaration *surface,
                                     SgClassDeclaration *canonical);
  void completeClassRedeclarationFamily(SgClassDeclaration *canonical,
                                        SgClassDeclaration *defining);

  bool scopeIsWithinNamespaceChain(SgScopeStatement *scope,
                                   clang::DeclContext *context) const;
  bool scopeReachableFromCurrentFile(SgScopeStatement *scope);

  SgType *buildTypeFromQualifiedType(const clang::QualType &qual_type,
                                     SgType *unqualified_type = nullptr);
  SgType *buildSemanticTypeFromQualifiedType(const clang::QualType &qual_type,
                                             const char *context);
  struct FunctionExceptionSpecification {
    SgFunctionType::exception_specification_kind_enum kind =
        SgFunctionType::e_exception_none;
    std::unique_ptr<SgExpression> expression;
    SgTypePtrList types;
    std::vector<bool> type_pack_expansions;
    SgFunctionDeclaration *source = nullptr;
    SgFunctionDeclaration *pattern = nullptr;
    bool source_is_self = false;
    bool is_written = false;
  };
  FunctionExceptionSpecification
  prepareFunctionExceptionSpecification(const clang::FunctionProtoType *type,
                                        const clang::FunctionDecl *owner,
                                        bool is_written, bool semantic);
  SgFunctionType *buildFunctionTypeForClangProto(
      SgType *return_type,
      std::unique_ptr<SgFunctionParameterTypeList> parameters,
      const clang::FunctionProtoType *type, SgType *class_type = nullptr,
      const clang::FunctionProtoTypeLoc *source = nullptr);
  SgFunctionType *buildDeclaredFunctionExceptionSignature(
      SgFunctionType *canonical_type, const clang::FunctionProtoType *type,
      const clang::FunctionDecl *owner, bool is_written, bool semantic);
  SageBuilder::function_declaration_ownership
  prepareFunctionDeclarationExceptionOwnership(
      SageBuilder::function_declaration_ownership ownership,
      const clang::FunctionDecl *declaration, SgFunctionType *canonical_type,
      bool is_written, bool semantic = false);
  SgType *buildExplicitTemplateIdTypeUseFromQualifiedType(
      const clang::QualType &qual_type, const char *context);
  SgType *
  buildExplicitTemplateIdTypeUseFromTypeLoc(const clang::TypeLoc &type_loc,
                                            const char *context);
  SgType *buildTypeFromTypeLoc(const clang::TypeLoc &type_loc,
                               SgType *member_function_class = nullptr);
  SgType *
  buildTypeFromTypeLocWithSemanticOwner(const clang::TypeLoc &type_loc,
                                        SgScopeStatement *semantic_owner_scope,
                                        const char *context);
  SgType *buildTypeFromTypeLocImpl(const clang::TypeLoc &type_loc,
                                   SgType *member_function_class);
  void
  preserveExplicitFunctionReturnTypeQualifier(SgFunctionDeclaration *function,
                                              clang::TypeLoc return_type_loc);
  bool exactTypeLocSourceQualification(const clang::TypeLoc &type_loc,
                                       SgStringList &tokens,
                                       bool &global_qualification);
  SgNonrealDecl::source_elaboration_kind_enum
  exactTypeLocSourceElaborationKind(const clang::TypeLoc &type_loc) const;
  SgDeclarationScope *
  activeSourceDeclaratorTagScope(const clang::TagDecl *tag_decl) const;
  std::vector<clang::TagDecl *>
  nestedDeclaratorTags(const clang::NamedDecl *owner, clang::TypeLoc type_loc,
                       const clang::TagDecl *base_tag);
  SgDeclarationScope *beginNestedDeclaratorTagConstruction(
      const clang::Decl *owner, const std::vector<clang::TagDecl *> &tags,
      const char *context);
  void finishNestedDeclaratorTagConstruction(
      const clang::Decl *owner, SgDeclarationScope *declaration_scope,
      const std::vector<clang::TagDecl *> &tags);
  // The type that a written specialization or explicit instantiation of a
  // variable spells, and the scope of the tags that it introduces.
  struct WrittenSpecializationType {
    clang::TypeLoc type_loc;
    SgType *type = nullptr;
    SgDeclarationScope *tag_scope = nullptr;
  };
  WrittenSpecializationType
  buildWrittenSpecializationType(clang::VarDecl *specialization,
                                 const clang::TypeSourceInfo *type_source_info,
                                 SgDeclarationScope *parameter_scope,
                                 const char *context);
  void recordWrittenSpecializationType(SgVariableDeclaration *declaration,
                                       const clang::VarDecl *specialization,
                                       const WrittenSpecializationType &written,
                                       const char *context);
  SgScopeStatement *activeDeclaratorOwnedTagIntroductionScope(
      const clang::TagDecl *tag_decl) const;
  void beginTypedOwnerTagConstruction(clang::TagDecl *tag_decl,
                                      SgScopeStatement *semantic_scope,
                                      const char *context);
  SgScopeStatement *
  activeTypedOwnerTagConstructionScope(const clang::TagDecl *tag_decl) const;
  // The semantic scope of a tag defined in an expression's type operand
  // (sizeof, alignof, a cast or a compound literal) at the current point.
  SgScopeStatement *
  expressionTypeOperandTagScope(const clang::TagDecl *tag_decl) const;
  SgScopeStatement *
  cRecordMemberTagScope(const clang::TagDecl *member_tag) const;
  SgScopeStatement *memberTagScope(clang::TagDecl *member_tag);
  SgDeclarationStatement *
  activeTypedOwnerTagDefinition(const clang::TagDecl *tag_decl) const;
  SgBasicBlock *pendingFunctionBody(clang::FunctionDecl *function);
  SgBasicBlock *pendingBlock(clang::FunctionDecl *function,
                             const clang::CompoundStmt *compound_stmt);
  SgBasicBlock *takePendingInnerBlock(const clang::CompoundStmt *compound_stmt);
  void applyPendingBlockSource(clang::FunctionDecl *function,
                               const clang::Stmt *source, SgBasicBlock *block);
  const clang::CompoundStmt *
  nearestCompoundStmt(const clang::DynTypedNode &node) const;
  SgBasicBlock *localTagBodyScope(clang::TagDecl *tag_decl,
                                  clang::FunctionDecl *function);
  void publishPendingLocalTag(clang::TagDecl *tag_decl,
                              SgDeclarationStatement *declaration);
  // Whether the scope is a block of the function that waits for its body.
  bool isPendingBlock(const clang::FunctionDecl *function,
                      const SgScopeStatement *scope) const;
  // Whether the tag is detached in the pending body of its function.
  bool awaitsPendingBodyDeclStmt(clang::Decl *decl,
                                 SgDeclarationStatement *tag) const;
  void
  publishTypedOwnerTagDefinition(clang::TagDecl *tag_decl,
                                 SgDeclarationStatement *defining_declaration);
  SgDeclarationStatement *
  finishTypedOwnerTagConstruction(clang::TagDecl *tag_decl,
                                  const char *context);
  bool tagIsSemanticTemplateInstantiation(const clang::TagDecl *tag_decl) const;
  SgType *getTypeFromTranslatedRecordDecl(clang::RecordDecl *record_decl);
  SgExpression *copyExpressionForFrontendReuse(SgExpression *expr);
  SgExpression *prepareExpressionForAttachment(SgExpression *expr);
  void requireDetachedSourceExpressionProvenance(SgExpression *expression,
                                                 const char *context) const;
  bool friendStandsInDeclarationGroup(clang::FunctionDecl *function) const;
  clang::Decl *nextSourceDeclaration(clang::Decl *declaration);
  bool tagOwnerIsInDeclarationGroup(clang::FunctionDecl *function);
  bool declarationTextIsWritten(clang::Decl *declaration);
  bool sharesPreviousSourceDeclaration(clang::Decl *declaration);
  bool declarationOwnsTrailingSemicolon(clang::Decl *declaration);
  clang::SourceRange rangeWithTrailingSemicolon(clang::Decl *declaration);
  bool declarationsShareSourceDeclaration(clang::Decl *previous,
                                          clang::Decl *current) const;
  SgDeclarationGroupStatement *
  prepareExactSourceDeclarationGroup(clang::Decl *first_member,
                                     SgScopeStatement *lexical_scope);
  SgDeclarationGroupStatement *
  activeExactSourceDeclarationGroupOwner(clang::Decl *member) const;
  bool activeExactDeclarationGroupIsSemantic(clang::Decl *member) const;
  bool earlierDeclaratorIntroducesTag(const clang::TagDecl *tag);
  bool activeExactSourceDeclarationGroupOwnsPublishedMember(
      clang::Decl *clang_member, SgDeclarationStatement *sage_member) const;
  SgDeclarationGroupStatement *completeExactSourceDeclarationGroupMember(
      clang::Decl *clang_member, SgDeclarationStatement *sage_member);
  SgVariableDeclaration *requireExactVariableDeclaratorSurface(
      clang::Decl *clang_decl, SgNode *sage_node, const char *context) const;

  // Template helper methods
  SgTemplateArgumentPtrList cloneTemplateArgumentSurfacePreservingIdentity(
      const SgTemplateArgumentPtrList &source) const;

  // Resolve the one exact Clang primary-template identity.  A specialization
  // must never manufacture a primary declaration from its name or arguments.
  SgTemplateClassDeclaration *requireExactTemplateDeclaration(
      const clang::TemplateSpecializationType *clang_type);

  // Helper: Build a nonreal scope chain for a nested name qualifier.
  SgScopeStatement *
  buildNonrealScopeFromNestedNameSpecifier(clang::NestedNameSpecifier qualifier,
                                           SgScopeStatement *scope);

  // Helper: Get or create template instantiation
  SgTemplateInstantiationDecl *getOrCreateTemplateInstantiation(
      SgTemplateClassDeclaration *template_decl,
      const clang::TemplateSpecializationType *clang_type);

  // Helper: Build template arguments from Clang
  SgTemplateArgumentPtrList
  buildTemplateArguments(const clang::TemplateSpecializationType *clang_type,
                         bool reconstruct_explicit_source_surface);
  SgTemplateArgumentPtrList
  buildTemplateArguments(const clang::TemplateArgumentListInfo &arg_info,
                         bool explicitlySpecified = false);
  SgTemplateArgumentPtrList buildSemanticTemplateArguments(
      const clang::TemplateArgumentListInfo &arg_info, bool explicitlySpecified,
      const char *context);
  SgTemplateArgumentPtrList buildTemplateArguments(
      const clang::TemplateArgumentList &args, size_t explicit_count = 0,
      bool reconstruct_explicit_source_surface = false,
      const clang::ASTTemplateArgumentListInfo *written_args = nullptr);
  size_t countExpandedTemplateArguments(
      const clang::TemplateArgumentListInfo &arg_info);
  size_t
  countExpandedTemplateArguments(const clang::TemplateArgumentList &args);
  SgType *translateTypeTemplateArgument(const clang::TemplateArgumentLoc &arg,
                                        SgScopeStatement *semantic_owner_scope);

  // Helper: Append translated template argument(s), flattening Clang
  // argument packs (TemplateArgument::Pack) into individual arguments.
  void appendTemplateArguments(SgTemplateArgumentPtrList &arg_list,
                               const clang::TemplateArgument &arg,
                               bool explicitlySpecified = false);
  void appendTemplateArguments(SgTemplateArgumentPtrList &arg_list,
                               const clang::TemplateArgumentLoc &arg_loc,
                               bool explicitlySpecified = false);

  // Helper: Translate a single template argument
  SgExpression *buildTemplateDeclarationValue(SgExpression *expression,
                                              SgType *parameter_type);
  SgVariableSymbol *buildUnwrittenVariable(const SgName &name, SgType *type,
                                           SgInitializer *initializer,
                                           SgScopeStatement *scope,
                                           SgType *source_type);
  SgVariableSymbol *
  templateParameterObject(clang::TemplateParamObjectDecl *object);
  SgExpression *buildConstantReference(clang::ValueDecl *decl);
  SgExpression *buildIntegralConstant(const llvm::APSInt &value,
                                      clang::QualType type);
  SgExpression *buildConstantValue(const clang::APValue &value,
                                   clang::QualType type);
  SgExpression *replaceByWrittenName(SgExpression *constant,
                                     SgExpression *reference,
                                     SgExpression *written);
  // Remembers the converted arguments for the written ones of a reference, and
  // replaces overloaded names among these by references to the functions.
  void setConvertedArguments(clang::TemplateArgumentListInfo &written,
                             const clang::TemplateArgumentList &converted);
  SgExpression *buildConstantExpression(const clang::APValue &value,
                                        clang::QualType type);
  SgExpression *buildConstantObject(const clang::APValue &pointer);
  SgExprListExp *buildConstantMembers(const clang::APValue &value,
                                      clang::QualType type);
  SgExpression *buildConstantAddress(SgExpression *operand,
                                     SgType *result_type);
  SgTemplateArgument *translateTemplateArgument(
      const clang::TemplateArgument &arg, bool explicitlySpecified = false,
      clang::NestedNameSpecifier source_qualifier = std::nullopt);
  SgTemplateArgument *
  translateTemplateArgument(const clang::TemplateArgumentLoc &arg_loc,
                            bool explicitlySpecified = false);

  // Helper: Build an exact Clang-canonical instantiation cache key.
  ClangTemplateInstantiationCacheKey buildTemplateInstantiationCacheKey(
      const clang::TemplateDecl *primary_template,
      const clang::TemplateSpecializationType *spec_type,
      const clang::DeclContext *semantic_owner,
      const SgType *aliased_type = nullptr);

  // Declaration overload.
  ClangTemplateInstantiationCacheKey buildTemplateInstantiationCacheKey(
      const clang::ClassTemplateDecl *primary_template,
      const clang::TemplateArgumentList &args,
      const clang::DeclContext *semantic_owner);

  enum class TemplateParameterOwnership {
    attached,
    semantic_attached,
    detached,
    source_spelled,
    source_pending_adoption,
    prepared_source
  };

  // Helper: Translate template parameter lists on declarations
  SgTemplateParameter *translateTemplateParameterImpl(
      clang::NamedDecl *param_decl, SgDeclarationStatement *owning_template,
      unsigned position, TemplateParameterOwnership ownership,
      SgScopeStatement *detached_semantic_scope,
      SgTemplateParameter *semantic_parameter,
      SgTemplateParameterPtrList *construction_parameters,
      bool include_defaults = true);

  SgDeclarationStatement *
  resolveTemplateParameterOwner(clang::NamedDecl *param_decl,
                                bool allow_on_demand);

  SgTemplateParameter *lookupActiveTemplateParameterSurface(
      const clang::NamedDecl *param_decl, const char *consumer,
      const TemplateParameterSurfaceFrame **matched_frame = nullptr);

  SgTemplateParameter *lookupPublishedTemplateTypeParameterFamily(
      const clang::TemplateTypeParmDecl *param_decl, const char *consumer,
      bool require_exact_owner);

  SgDeclarationScope *lookupActiveTemplateParameterConstructionScope(
      const clang::NamedDecl *param_decl, const char *consumer);

  SgDeclarationStatement *
  lookupActiveTemplateParameterSurfaceOwner(const clang::NamedDecl *param_decl,
                                            const char *consumer);

  clang::TemplateTypeParmDecl *
  resolveActiveTemplateTypeParameterSurface(unsigned depth, unsigned index,
                                            const char *consumer);

  clang::TemplateTypeParmDecl *
  resolveActiveTemplateTypeParameterSourceCounterpart(
      const clang::TemplateTypeParmDecl *semantic_parameter,
      const char *consumer);

  SgTemplateParameter *lookupActiveSemanticTemplateParameterSurface(
      const clang::NamedDecl *param_decl, const char *consumer);

  SgTemplateParameter *
  requirePublishedTemplateParameter(clang::NamedDecl *param_decl,
                                    SgDeclarationStatement *owning_template,
                                    const char *consumer);

  std::unique_ptr<SgTemplateParameterPtrList>
  translateTemplateParameterList(clang::TemplateParameterList *param_list,
                                 SgDeclarationStatement *owning_template,
                                 TemplateParameterOwnership ownership =
                                     TemplateParameterOwnership::attached);

  // Adopt a completed typed parameter list and publish its Clang identities.
  void publishTemplateParameterList(clang::TemplateParameterList *param_list,
                                    SgTemplateParameterPtrList &parameters,
                                    SgDeclarationStatement *owning_template);

  const SgTemplateParameterPtrList *resolvePublishedTemplateParameterList(
      clang::TemplateParameterList *source_parameters, const char *consumer);

  std::unique_ptr<SgTemplateParameterPtrList>
  translateDetachedTemplateParameterList(
      clang::TemplateParameterList *param_list,
      SgScopeStatement *semantic_scope,
      const SgTemplateParameterPtrList *semantic_parameters = nullptr,
      const char *source_consumer = nullptr,
      SgDeclarationScope *construction_scope = nullptr,
      TemplateParameterOwnership construction_ownership =
          TemplateParameterOwnership::detached,
      bool include_defaults = true);

  // Build a header that the source writes in front of a declaration outside of
  // its class template, from the translated parameters.
  SgTemplateParameterList *
  buildWrittenTemplateHeader(const clang::TemplateParameterList *written,
                             const SgTemplateParameterPtrList &parameters,
                             SgDeclarationStatement *declaration,
                             const char *producer, bool semantic = false);
  SgExpression *
  translateWrittenRequiresClause(const clang::TemplateParameterList *written,
                                 const SgTemplateParameterPtrList &parameters,
                                 bool semantic);

  // Record each `template<>` of an explicit specialization that the source
  // writes behind the headers which the declaration already has.
  void publishSpecializationHeaders(
      SgDeclarationStatement *declaration,
      SgTemplateParameterListPtrList &headers,
      llvm::ArrayRef<clang::TemplateParameterList *> written_headers,
      const char *producer);
  void publishSourceSpelledOuterClassTemplateHeaders(
      clang::CXXRecordDecl *record_decl, SgClassDeclaration *source_declaration,
      unsigned outer_header_count, const char *consumer);

  SgTemplateClassDeclaration *translateClassTemplateDecl(
      clang::ClassTemplateDecl *class_template_decl,
      SgScopeStatement *override_semantic_scope,
      SgScopeStatement *override_lexical_parent,
      const clang::Decl *source_decl_for_matching = nullptr,
      SgTemplateClassDeclaration *canonical_friend_owner = nullptr);
  bool isHiddenSystemOrBuiltinDecl(const clang::Decl *decl) const;
  bool shouldQueueImplicitClassTemplateSpecialization(
      clang::ClassTemplateSpecializationDecl *spec,
      bool allow_hidden_system) const;
  void queuePendingImplicitClassTemplateSpecialization(
      clang::ClassTemplateSpecializationDecl *spec,
      bool allow_hidden_system = false);
  // Queue a published specialization shell for Phase C member population.
  void queuePendingClassTemplateSpecializationPopulation(
      clang::ClassTemplateSpecializationDecl *spec);

  bool translateFunctionDeclCommon(clang::FunctionDecl *function_decl,
                                   clang::FunctionTemplateDecl *template_decl,
                                   SgNode **node);

  void validateWrittenTypedefDependenciesForOutputSurface(
      clang::TypeLoc written_type_loc, SgType *sage_type,
      SgNode *output_surface_anchor, const std::string &surface_kind,
      const std::string &surface_name);
  void queueWrittenTypedefDependenciesForOutputSurface(
      clang::TypeLoc written_type_loc, SgType *sage_type,
      SgNode *output_surface_anchor, const std::string &surface_kind,
      const std::string &surface_name);
  void validateQueuedWrittenTypedefDependenciesForOutputSurfaces();

  void populateClassDefinition(clang::RecordDecl *record_decl,
                               SgClassDefinition *class_def);
  bool collectPragmas(clang::Stmt *stmt, std::vector<CapturedPragma> &pragmas);
  // Collects the unconsumed pragmas between the token before `token` and
  // `token`, except those a statement's pragma attributes own.
  bool collectPragmasBeforeToken(
      clang::SourceLocation token,
      const std::set<PragmaIndex> &semantically_owned_loop_pragmas,
      std::vector<CapturedPragma> &pragmas);
  void attachBodyHeadPragmas(clang::SourceLocation opening_brace,
                             SgStatement *body, const char *boundary);
  bool pragmaFileHasLexicalOwner(clang::FileID file_id) const;
  void planLexicalPragmas(clang::TranslationUnitDecl *translation_unit);
  void constructAttachedPragmas(PragmaNeighbor source, SgLocatedNode *node);
  void attachCapturedPragmas(SgLocatedNode *owner,
                             const std::vector<CapturedPragma> &pragmas,
                             PreprocessingInfo::RelativePositionType position,
                             const char *context);
  void constructLexicalPragmas(LexicalPragmaOwner owner,
                               SgScopeStatement *scope);
  SgPragmaDeclaration *
  buildCapturedPragmaDeclaration(const CapturedPragma &captured,
                                 SgScopeStatement *scope,
                                 bool source_file_only_owner = false);
  std::vector<CapturedPragma>
  appendPragmas(const std::vector<CapturedPragma> &pragmas,
                SgBasicBlock *block);
  SgStatement *wrapStatementWithPragmas(clang::Stmt *stmt,
                                        SgStatement *statement);
  SgStatement *translateStatement(clang::Stmt *stmt, const char *context,
                                  bool expression_owns_terminator = true);
  SgStatement *translateControlledSubstatement(clang::Stmt *stmt,
                                               SgScopeStatement *typed_owner,
                                               const char *context);
  SgStatement *translateTypedStatementChild(clang::Stmt *stmt,
                                            SgStatement *typed_owner,
                                            const char *context);

  SgNamespaceDeclarationStatement *
  ensureNamespaceDeclaration(clang::NamespaceDecl *ns_decl);

  struct NamespaceSourceRanges {
    NamespaceSourceRanges(clang::SourceRange declaration,
                          clang::SourceRange definition,
                          clang::SourceRange opening_introducer_fragment,
                          clang::SourceRange opening_fragment,
                          clang::SourceRange closing_fragment,
                          unsigned int source_order,
                          unsigned int opening_suffix_source_order,
                          unsigned int opening_brace_source_order,
                          unsigned int closing_brace_source_order,
                          bool opening_introducer_contains_name)
        : declaration(declaration), definition(definition),
          opening_introducer_fragment(opening_introducer_fragment),
          opening_fragment(opening_fragment),
          closing_fragment(closing_fragment), source_order(source_order),
          opening_suffix_source_order(opening_suffix_source_order),
          opening_brace_source_order(opening_brace_source_order),
          closing_brace_source_order(closing_brace_source_order),
          opening_introducer_contains_name(opening_introducer_contains_name) {}

    const clang::SourceRange declaration;
    const clang::SourceRange definition;
    // Invalid for an ordinary single-owner opening.  A valid range owns the
    // exact physical prefix preceding opening_fragment in the expanded stream.
    const clang::SourceRange opening_introducer_fragment;
    const clang::SourceRange opening_fragment;
    const clang::SourceRange closing_fragment;
    // Exact producer-wide namespace order in the final expanded token stream.
    const unsigned int source_order;
    const unsigned int opening_suffix_source_order;
    // Exact occurrences of the namespace braces in that same expanded stream.
    const unsigned int opening_brace_source_order;
    const unsigned int closing_brace_source_order;
    const bool opening_introducer_contains_name;
  };
  NamespaceSourceRanges
  namespaceSourceRanges(const clang::NamespaceDecl *namespace_decl) const;
  void applyNamespaceSourceFragments(
      const clang::NamespaceDecl *clang_declaration,
      SgNamespaceDeclarationStatement *sage_declaration);
  void publishImportedNamespaceProvenance(
      const clang::NamespaceDecl *clang_declaration,
      SgNamespaceDeclarationStatement *sage_declaration);
  void validateImportedNamespaceProvenance(
      const clang::NamespaceDecl *clang_declaration,
      SgNamespaceDeclarationStatement *sage_declaration);
  void publishFrontendSupportNamespaceProvenance(
      const clang::NamespaceDecl *clang_declaration,
      SgNamespaceDeclarationStatement *sage_declaration);
  void validateFrontendSupportNamespaceProvenance(
      const clang::NamespaceDecl *clang_declaration,
      SgNamespaceDeclarationStatement *sage_declaration);

  void publishClangSynthesizedNamespaceProvenance(
      const clang::NamespaceDecl *clang_declaration,
      SgNamespaceDeclarationStatement *sage_declaration);

  void validateClangSynthesizedNamespaceProvenance(
      const clang::NamespaceDecl *clang_declaration,
      SgNamespaceDeclarationStatement *sage_declaration);

  // Spell the GNU-predeclared namespace an alias names when no source
  // declaration of it precedes the alias.
  void spellPredeclaredAliasTarget(clang::NamespaceAliasDecl *alias);
  SgNamespaceDeclarationStatement *p_spelled_predeclared_namespace = nullptr;

  // Helpers: build a non-real qualified type from a Clang nested-name
  // specifier plus a terminal name. Template arguments must already
  // satisfy the semantic construction contract.
  SgNonrealType *buildSemanticNonrealTypeFromNestedNameSpecifier(
      clang::NestedNameSpecifier qualifier, SgScopeStatement *scope,
      const SgName &terminalName,
      const SgTemplateArgumentPtrList *terminalTemplateArgs,
      SgDeclarationStatement *terminalDeclaration = nullptr,
      SgType *aliasedType = nullptr);
  SgType *buildDependentAliasUnderlyingType(
      const clang::TemplateSpecializationType *type);

  SgNonrealRefExp *buildNonrealRefExpFromNestedNameSpecifier(
      clang::NestedNameSpecifier qualifier, SgScopeStatement *scope,
      const SgName &terminalName, bool terminalHasTemplateKeyword,
      const SgTemplateArgumentPtrList *terminalSemanticTemplateArgs,
      const SgTemplateArgumentPtrList *terminalReferenceTemplateArgs,
      SgDeclarationStatement *terminalDeclaration = nullptr);
  // Build `this`, also where Clang leaves out the object of a member access.
  SgThisExp *buildThisExpression(clang::QualType type);

  void buildConversionFunctionId(SgExpression *reference,
                                 const clang::DeclarationNameInfo &name,
                                 bool source_written = true);

  // Helper: Translate a Clang type used in a nested-name-specifier
  // (TypeSpec / TypeSpecWithTemplate) into a SgNonrealType, created in
  // the provided scope.
  SgNonrealType *buildNonrealTypeForNestedNameSpecifierType(
      const clang::Type *clang_type, SgScopeStatement *scope,
      bool prefer_current_scope = false,
      SgScopeStatement *template_use_scope = nullptr);

  // Helper: Translate a constraint expression into a ROSE expression.
  SgExpression *translateConstraintExpression(const clang::Expr *expr);
  // Gives a class template or partial specialization its requires-clause.
  // `declaration` is the one being translated, `first` the first one.
  void attachRequiresClause(const clang::TemplateParameterList *parameters,
                            SgTemplateClassDeclaration *declaration,
                            SgTemplateClassDeclaration *first, bool semantic);
  SgExpression *translateSemanticExpressionSubtree(const clang::Expr *expr,
                                                   const char *context);

  ConstraintSatisfactionResult evaluateConstraintSatisfaction(
      const clang::NamedDecl *constraint_owner,
      llvm::ArrayRef<clang::AssociatedConstraint> constraints,
      const clang::NamedDecl *instantiation,
      clang::SourceRange template_id_range);
  ConstraintSatisfactionResult
  evaluateConstraintSatisfaction(clang::FunctionDecl *function);
  // Evaluate non-constraint SFINAE for a template instantiation.
  SFINAEFailureResult
  evaluateSFINAEFailure(const clang::FunctionDecl *function_decl);

  void attachConstraintSatisfaction(SgNode *node,
                                    const ConstraintSatisfactionResult &result);
  void attachSFINAEFailure(SgNode *node, const SFINAEFailureResult &result);
  bool shouldSkipSymbolForConstraints(const SgDeclarationStatement *decl) const;
  void pruneSymbolsForConstraints(SgDeclarationStatement *decl);
  void buildCoroutineAwaitExpression(
      clang::Expr *operand, clang::QualType result_type,
      clang::SourceRange source_range,
      SgAwaitExpression::coroutine_keyword_kind_enum keyword,
      const char *operand_description, SgNode **node);

public:
  ClangToSageTranslator(clang::CompilerInstance *compiler_instance,
                        Language language_, SgSourceFile *sage_source_file,
                        SagePreprocessorRecord *preprocessor_recorder);

  virtual ~ClangToSageTranslator();

  SgGlobal *getGlobalScope() const;
  void sortPreprocessorList();

  void setOpenMPPragmaCallback(RoseOpenMPPragmaCallback *callback) {
    p_openmp_pragma_callback = callback;
    callback->setExpandedTokenCounter(
        [this]() { return static_cast<unsigned>(p_expanded_tokens.size()); });
  }


  SgFunctionDeclaration *
  lookupTranslatedFunctionDecl(clang::FunctionDecl *decl,
                               bool allow_on_demand = true) {
    return isSgFunctionDeclaration(
        lookupSgDeclarationForClangDecl(decl, allow_on_demand));
  }

  /* ASTConsumer's methods overload */

  virtual void HandleTranslationUnit(clang::ASTContext &ast_context);
  void translateDeclarationsNamedInDirectives(
      clang::TranslationUnitDecl *translation_unit);
  virtual void HandleCXXStaticMemberVarInstantiation(clang::VarDecl *variable);
  bool needsCodeAtRunTime(clang::VarDecl &variable) const;

  /* Traverse methods */

  virtual SgNode *Traverse(clang::Decl *decl);
  virtual SgNode *Traverse(clang::Stmt *stmt);
  virtual SgNode *Traverse(const clang::Type *type);
  virtual bool TraverseForDeclContext(clang::DeclContext *decl_context);
  virtual SgNode *TraverseOnDemand(clang::Decl *decl);
  // Translates the owner of a member requested by exact identity.  Owner
  // population is the sole producer of class members, so this owner is a
  // population root: record-population deferral established by an enclosing
  // scope, type, or template-argument lookup applies to the records that
  // lookup reaches, not to an owner whose complete member sequence is required.
  SgNode *TraverseMemberIdentityOwner(clang::RecordDecl *owner);

  /* Visit methods */
  virtual bool VisitDecl(clang::Decl *decl, SgNode **node);
  virtual bool VisitAccessSpecDecl(clang::AccessSpecDecl *access_spec_decl,
                                   SgNode **node);
  virtual bool VisitBlockDecl(clang::BlockDecl *block_decl, SgNode **node);
  virtual bool VisitCapturedDecl(clang::CapturedDecl *capture_decl,
                                 SgNode **node);
  virtual bool VisitEmptyDecl(clang::EmptyDecl *empty_decl, SgNode **node);
  virtual bool VisitExportDecl(clang::ExportDecl *export_decl, SgNode **node);
  virtual bool VisitExternCContextDecl(clang::ExternCContextDecl *ccontext_decl,
                                       SgNode **node);
  virtual bool
  VisitFileScopeAsmDecl(clang::FileScopeAsmDecl *file_scope_asm_decl,
                        SgNode **node);
  virtual bool VisitFriendDecl(clang::FriendDecl *friend_decl, SgNode **node);
  virtual bool VisitImportDecl(clang::ImportDecl *import_decl, SgNode **node);
  virtual bool VisitNamedDecl(clang::NamedDecl *named_decl, SgNode **node);
  virtual bool VisitLabelDecl(clang::LabelDecl *label_decl, SgNode **node);
  virtual bool
  VisitNamespaceAliasDecl(clang::NamespaceAliasDecl *namespace_alias_decl,
                          SgNode **node);
  virtual bool VisitNamespaceDecl(clang::NamespaceDecl *namespace_decl,
                                  SgNode **node);
  virtual bool VisitLinkageSpecDecl(clang::LinkageSpecDecl *linkage_spec_decl,
                                    SgNode **node);
  virtual bool
  VisitBuiltinTemplateDecl(clang::BuiltinTemplateDecl *builtin_template_decl,
                           SgNode **node);
  virtual bool VisitConceptDecl(clang::ConceptDecl *concept_decl,
                                SgNode **node);
  virtual bool
  VisitClassTemplateDecl(clang::ClassTemplateDecl *class_template_decl,
                         SgNode **node);
  virtual bool
  VisitFunctionTemplateDecl(clang::FunctionTemplateDecl *function_template_decl,
                            SgNode **node);
  virtual bool VisitTypeAliasTemplateDecl(
      clang::TypeAliasTemplateDecl *type_alias_template_decl, SgNode **node);
  virtual bool VisitVarTemplateDecl(clang::VarTemplateDecl *var_template_decl,
                                    SgNode **node);
  virtual bool VisitTemplateTemplateParmDecl(
      clang::TemplateTemplateParmDecl *template_template_parm_decl,
      SgNode **node);
  virtual bool VisitTypeDecl(clang::TypeDecl *type_decl, SgNode **node);
  virtual bool VisitTagDecl(clang::TagDecl *tag_decl, SgNode **node);
  virtual bool VisitRecordDecl(clang::RecordDecl *record_decl, SgNode **node);
  virtual bool VisitCXXRecordDecl(clang::CXXRecordDecl *cxx_record_decl,
                                  SgNode **node);
  virtual bool VisitClassTemplateSpecializationDecl(
      clang::ClassTemplateSpecializationDecl *class_tpl_spec_decl,
      SgNode **node);
  virtual bool VisitClassTemplatePartialSpecializationDecl(
      clang::ClassTemplatePartialSpecializationDecl *class_tpl_part_spec_decl,
      SgNode **node);

  virtual bool VisitEnumDecl(clang::EnumDecl *enum_decl, SgNode **node);
  virtual bool VisitTemplateTypeParmDecl(
      clang::TemplateTypeParmDecl *template_type_parm_decl, SgNode **node);
  virtual bool VisitTypedefNameDecl(clang::TypedefNameDecl *typedef_name_decl,
                                    SgNode **node);
  virtual bool VisitTypedefDecl(clang::TypedefDecl *typedef_decl,
                                SgNode **node);
  virtual bool VisitTypeAliasDecl(clang::TypeAliasDecl *type_alias_decl,
                                  SgNode **node);
  virtual bool VisitUnresolvedUsingTypenameDecl(
      clang::UnresolvedUsingTypenameDecl *unresolved_using_type_name_decl,
      SgNode **node);
  virtual bool VisitUsingDecl(clang::BaseUsingDecl *using_decl, SgNode **node);
  virtual bool
  VisitUsingDirectiveDecl(clang::UsingDirectiveDecl *using_directive_decl,
                          SgNode **node);
  virtual bool VisitUsingPackDecl(clang::UsingPackDecl *using_pack_decl,
                                  SgNode **node);
  virtual bool VisitUsingShadowDecl(clang::UsingShadowDecl *using_shadow_decl,
                                    SgNode **node);
  virtual bool VisitConstructorUsingShadowDecl(
      clang::ConstructorUsingShadowDecl *constructor_using_shadow_decl,
      SgNode **node);
  virtual bool VisitValueDecl(clang::ValueDecl *value_decl, SgNode **node);
  virtual bool VisitBindingDecl(clang::BindingDecl *binding_decl,
                                SgNode **node);
  virtual bool VisitDeclaratorDecl(clang::DeclaratorDecl *declarator_decl,
                                   SgNode **node);
  virtual bool VisitFieldDecl(clang::FieldDecl *field_decl, SgNode **node);
  virtual bool VisitFunctionDecl(clang::FunctionDecl *function_decl,
                                 SgNode **node);
  virtual bool VisitCXXDeductionGuideDecl(
      clang::CXXDeductionGuideDecl *cxx_deduction_guide_guide, SgNode **node);
  virtual bool
  VisitCXXConstructorDecl(clang::CXXConstructorDecl *cxx_constructor_decl,
                          SgNode **node);
  virtual bool
  VisitCXXConversionDecl(clang::CXXConversionDecl *cxx_conversion_decl,
                         SgNode **node);
  virtual bool
  VisitCXXDestructorDecl(clang::CXXDestructorDecl *cxx_destructor_decl,
                         SgNode **node);
  void constructDestructorEpilogue(clang::CXXDestructorDecl *declaration,
                                   SgFunctionDefinition *definition);
  static SgInitializedName *
  exactInitializedNameFromTranslatedVariableNode(SgNode *translated);
  virtual bool VisitMSPropertyDecl(clang::MSPropertyDecl *ms_property_decl,
                                   SgNode **node);
  virtual bool VisitNonTypeTemplateParmDecl(
      clang::NonTypeTemplateParmDecl *non_type_template_param_decl,
      SgNode **node);
  virtual bool VisitVarDecl(clang::VarDecl *var_decl, SgNode **node);
  // The initializer of a variable or an init-capture.  Clang's expression does
  // not contain the parentheses of `x(value)`.
  SgInitializer *
  buildDeclaratorInitializer(SgExpression *expression, clang::SourceRange range,
                             SgType *type,
                             clang::VarDecl::InitializationStyle style);
  void translateTemplateInitializer(clang::VarDecl *variable,
                                    SgVariableDeclaration *declaration,
                                    SgType *type, bool semantic,
                                    clang::SourceRange declaration_range);
  virtual bool
  VisitDecompositionDecl(clang::DecompositionDecl *decomposition_decl,
                         SgNode **node);
  void constructStructuredBindingPattern(clang::DecompositionDecl *,
                                         SgVariableDeclaration *);
  virtual bool
  VisitImplicitParamDecl(clang::ImplicitParamDecl *implicit_param_decl,
                         SgNode **node);
  virtual bool VisitParmVarDecl(clang::ParmVarDecl *param_var_decl,
                                SgNode **node);
  virtual bool VisitVarTemplateSpecializationDecl(
      clang::VarTemplateSpecializationDecl *var_template_specialization_decl,
      SgNode **node);
  virtual bool VisitVarTemplatePartialSpecializationDecl(
      clang::VarTemplatePartialSpecializationDecl
          *var_template_partial_specialization,
      SgNode **node);
  virtual bool
  VisitEnumConstantDecl(clang::EnumConstantDecl *enum_constant_decl,
                        SgNode **node);
  virtual bool
  VisitIndirectFieldDecl(clang::IndirectFieldDecl *indirect_field_decl,
                         SgNode **node);
  virtual bool VisitUnresolvedUsingValueDecl(
      clang::UnresolvedUsingValueDecl *unresolved_using_value_decl,
      SgNode **node);
  virtual bool
  VisitPragmaCommentDecl(clang::PragmaCommentDecl *pragma_comment_decl,
                         SgNode **node);
  virtual bool VisitPragmaDetectMismatchDecl(
      clang::PragmaDetectMismatchDecl *pragma_detect_mismatch, SgNode **node);
  virtual bool
  VisitStaticAssertDecl(clang::StaticAssertDecl *static_assert_decl,
                        SgNode **node);
  virtual bool
  VisitTranslationUnitDecl(clang::TranslationUnitDecl *translation_unit_decl,
                           SgNode **node);

  virtual bool VisitStmt(clang::Stmt *stmt, SgNode **node);
  virtual bool VisitGCCAsmStmt(clang::GCCAsmStmt *gcc_asm_stmt, SgNode **node);
  virtual bool VisitMSAsmStmt(clang::MSAsmStmt *ms_asm_stmt, SgNode **node);
  virtual bool VisitBreakStmt(clang::BreakStmt *break_stmt, SgNode **node);
  virtual bool VisitCapturedStmt(clang::CapturedStmt *captured_stmt,
                                 SgNode **node);
  virtual bool VisitCompoundStmt(clang::CompoundStmt *compound_stmt,
                                 SgNode **node);
  virtual bool VisitContinueStmt(clang::ContinueStmt *continue_stmt,
                                 SgNode **node);
  virtual bool VisitCoreturnStmt(clang::CoreturnStmt *coreturn_stmt,
                                 SgNode **node);
  virtual bool
  VisitCoroutineBodyStmt(clang::CoroutineBodyStmt *coroutine_body_stmt,
                         SgNode **node);
  virtual bool VisitCXXCatchStmt(clang::CXXCatchStmt *cxx_catch_stmt,
                                 SgNode **node);
  virtual bool VisitCXXForRangeStmt(clang::CXXForRangeStmt *cxx_for_range_stmt,
                                    SgNode **node);
  virtual bool VisitCXXTryStmt(clang::CXXTryStmt *cxx_try_stmt, SgNode **node);
  virtual bool VisitDeclStmt(clang::DeclStmt *decl_stmt, SgNode **node);
  virtual bool VisitDoStmt(clang::DoStmt *do_stmt, SgNode **node);
  virtual bool VisitForStmt(clang::ForStmt *for_stmt, SgNode **node);
  virtual bool VisitGotoStmt(clang::GotoStmt *goto_stmt, SgNode **node);
  virtual bool VisitIfStmt(clang::IfStmt *if_stmt, SgNode **node);
  virtual bool
  VisitIndirectGotoStmt(clang::IndirectGotoStmt *indirect_goto_stmt,
                        SgNode **node);
  virtual bool VisitMSDependentExistsStmt(
      clang::MSDependentExistsStmt *ms_dependent_exists_stmt, SgNode **node);
  virtual bool VisitNullStmt(clang::NullStmt *null_stmt, SgNode **node);
  virtual bool VisitReturnStmt(clang::ReturnStmt *return_stmt, SgNode **node);
  virtual bool VisitSEHExceptStmt(clang::SEHExceptStmt *seh_except_stmt,
                                  SgNode **node);
  virtual bool VisitSEHFinallyStmt(clang::SEHFinallyStmt *seh_finally_stmt,
                                   SgNode **node);
  virtual bool VisitSEHLeaveStmt(clang::SEHLeaveStmt *seh_leave_stmt,
                                 SgNode **node);
  virtual bool VisitSEHTryStmt(clang::SEHTryStmt *seh_try_stmt, SgNode **node);
  virtual bool VisitSwitchCase(clang::SwitchCase *switch_case, SgNode **node);
  virtual bool VisitCaseStmt(clang::CaseStmt *case_stmt, SgNode **node);
  virtual bool VisitDefaultStmt(clang::DefaultStmt *default_stmt,
                                SgNode **node);
  virtual bool VisitSwitchStmt(clang::SwitchStmt *switch_stmt, SgNode **node);
  virtual bool VisitValueStmt(clang::ValueStmt *value_stmt, SgNode **node);
  virtual bool VisitAttributedStmt(clang::AttributedStmt *attributed_stmt,
                                   SgNode **node);
  SgExpression *wrapMacroExpansionExpression(clang::Expr *clang_expression,
                                             SgExpression *expanded_expression);
  virtual bool VisitExpr(clang::Expr *expr, SgNode **node);
  virtual bool VisitAbstractConditionalOperator(
      clang::AbstractConditionalOperator *abstract_conditional_operator,
      SgNode **node);
  virtual bool VisitBinaryConditionalOperator(
      clang::BinaryConditionalOperator *binary_conditional_operator,
      SgNode **node);
  virtual bool
  VisitConditionalOperator(clang::ConditionalOperator *conditional_operator,
                           SgNode **node);
  virtual bool VisitAddrLabelExpr(clang::AddrLabelExpr *addr_label_expr,
                                  SgNode **node);
  virtual bool
  VisitArrayInitLoopExpr(clang::ArrayInitLoopExpr *array_init_loop_expr,
                         SgNode **node);
  virtual bool VisitArrayInitIndexExpr(clang::ArrayInitIndexExpr *expression,
                                       SgNode **node);
  virtual bool
  VisitArraySubscriptExpr(clang::ArraySubscriptExpr *array_subscript_expr,
                          SgNode **node);
  virtual bool
  VisitArrayTypeTraitExpr(clang::ArrayTypeTraitExpr *array_type_trait_expr,
                          SgNode **node);
  virtual bool VisitAtomicExpr(clang::AtomicExpr *atomic_expr, SgNode **node);
  virtual bool VisitBinaryOperator(clang::BinaryOperator *binary_operator,
                                   SgNode **node);
  virtual bool VisitCompoundAssignOperator(
      clang::CompoundAssignOperator *compound_assign_operator, SgNode **node);
  virtual bool VisitBlockExpr(clang::BlockExpr *block_expr, SgNode **node);
  virtual bool VisitCallExpr(clang::CallExpr *call_expr, SgNode **node);
  virtual bool
  VisitCUDAKernelCallExpr(clang::CUDAKernelCallExpr *cuda_kernel_call_expr,
                          SgNode **node);
  virtual bool
  VisitCXXMemberCallExpr(clang::CXXMemberCallExpr *cxx_member_call_expr,
                         SgNode **node);
  virtual bool
  VisitCXXOperatorCallExpr(clang::CXXOperatorCallExpr *cxx_operator_call_expr,
                           SgNode **node);
  virtual bool
  VisitUserDefinedLiteral(clang::UserDefinedLiteral *user_defined_literal,
                          SgNode **node);
  virtual bool
  VisitExplicitCastExpr(clang::ExplicitCastExpr *explicit_cast_expr,
                        SgNode **node);
  virtual bool
  VisitBuiltinBitCastExpr(clang::BuiltinBitCastExpr *builtin_bit_cast_expr,
                          SgNode **node);
  virtual bool VisitCStyleCastExpr(clang::CStyleCastExpr *c_style_cast,
                                   SgNode **node);
  virtual bool VisitCXXFunctionalCastExpr(
      clang::CXXFunctionalCastExpr *cxx_functional_cast_expr, SgNode **node);
  virtual bool VisitCXXAddrspaceCastExpr(
      clang::CXXAddrspaceCastExpr *cxx_addrspace_cast_expr, SgNode **node);
  virtual bool
  VisitImplicitCastExpr(clang::ImplicitCastExpr *implicit_cast_expr,
                        SgNode **node);
  // A literal built inside a semantic construction has no token surface.
  bool semanticLiteralConstruction() const;
  // Publish a literal Clang built rather than parsed, such as a substituted
  // template argument, as a canonical value without a token surface.
  void publishCanonicalLiteral(SgValueExp *value, const clang::Expr *literal);
  virtual bool VisitCharacterLiteral(clang::CharacterLiteral *character_literal,
                                     SgNode **node);
  virtual bool VisitChooseExpr(clang::ChooseExpr *choose_expr, SgNode **node);
  virtual bool
  VisitCompoundLiteralExpr(clang::CompoundLiteralExpr *compound_literal,
                           SgNode **node);
  SgNonrealRefExp *buildConceptReference(
      const clang::ConceptReference &reference,
      const clang::ConceptSpecializationExpr *specialization = nullptr);
  // A reference without source position and qualifier.
  SgNonrealRefExp *
  buildConceptReference(clang::TemplateDecl *concept_decl,
                        const SgTemplateArgumentPtrList &arguments,
                        bool explicit_arguments);
  SgTypePtrList translateCastBasePath(const clang::CastExpr &cast);
  virtual bool VisitConceptSpecializationExpr(
      clang::ConceptSpecializationExpr *concept_specialization_expr,
      SgNode **node);
  virtual bool
  VisitConvertVectorExpr(clang::ConvertVectorExpr *convert_vector_expr,
                         SgNode **node);
  virtual bool VisitCoawaitExpr(clang::CoawaitExpr *coawait_expr,
                                SgNode **node);
  virtual bool VisitCoyieldExpr(clang::CoyieldExpr *coyield_expr,
                                SgNode **node);
  virtual bool VisitCXXBindTemporaryExpr(
      clang::CXXBindTemporaryExpr *cxx_bind_temporary_expr, SgNode **node);
  virtual bool
  VisitCXXBoolLiteralExpr(clang::CXXBoolLiteralExpr *cxx_bool_literal_expr,
                          SgNode **node);
  virtual bool
  VisitCXXConstructExpr(clang::CXXConstructExpr *cxx_construct_expr,
                        SgNode **node);
  virtual bool VisitCXXTemporaryObjectExpr(
      clang::CXXTemporaryObjectExpr *cxx_temporary_object_expr, SgNode **node);
  virtual bool
  VisitCXXDefaultArgExpr(clang::CXXDefaultArgExpr *cxx_default_arg_expr,
                         SgNode **node);
  virtual bool
  VisitCXXDefaultInitExpr(clang::CXXDefaultInitExpr *cxx_default_init_expr,
                          SgNode **node);
  virtual bool VisitCXXDeleteExpr(clang::CXXDeleteExpr *cxx_delete_expr,
                                  SgNode **node);
  virtual bool VisitCXXDependentScopeMemberExpr(
      clang::CXXDependentScopeMemberExpr *cxx_dependent_scope_member_expr,
      SgNode **node);
  virtual bool VisitCXXFoldExpr(clang::CXXFoldExpr *cxx_fold_expr,
                                SgNode **node);
  virtual bool VisitCXXNewExpr(clang::CXXNewExpr *cxx_new_expr, SgNode **node);
  virtual bool VisitCXXNoexceptExpr(clang::CXXNoexceptExpr *cxx_noexcept_expr,
                                    SgNode **node);
  virtual bool VisitCXXNullPtrLiteralExpr(
      clang::CXXNullPtrLiteralExpr *cxx_null_ptr_literal_expr, SgNode **node);
  virtual bool VisitCXXPseudoDestructorExpr(
      clang::CXXPseudoDestructorExpr *cxx_pseudo_destructor_expr,
      SgNode **node);
  virtual bool VisitCXXRewrittenBinaryOperator(
      clang::CXXRewrittenBinaryOperator *cxx_rewrite_binary_operator,
      SgNode **node);
  virtual bool VisitCXXScalarValueInitExpr(
      clang::CXXScalarValueInitExpr *cxx_scalar_value_init_expr, SgNode **node);
  virtual bool VisitCXXStdInitializerListExpr(
      clang::CXXStdInitializerListExpr *cxx_std_initializer_list_expr,
      SgNode **node);
  virtual bool VisitCXXThisExpr(clang::CXXThisExpr *cxx_this_expr,
                                SgNode **node);
  virtual bool VisitCXXThrowExpr(clang::CXXThrowExpr *cxx_throw_expr,
                                 SgNode **node);
  virtual bool VisitCXXTypeidExpr(clang::CXXTypeidExpr *cxx_typeid_expr,
                                  SgNode **node);
  virtual bool VisitCXXUnresolvedConstructExpr(
      clang::CXXUnresolvedConstructExpr *cxx_unresolved_construct_expr,
      SgNode **node);
  virtual bool VisitDeclRefExpr(clang::DeclRefExpr *decl_ref_expr,
                                SgNode **node);
  virtual bool
  VisitDependentCoawaitExpr(clang::DependentCoawaitExpr *dependent_coawait_expr,
                            SgNode **node);
  virtual bool VisitDependentScopeDeclRefExpr(
      clang::DependentScopeDeclRefExpr *dependent_scope_decl_ref_expr,
      SgNode **node);
  virtual bool
  VisitDesignatedInitExpr(clang::DesignatedInitExpr *designated_init_expr,
                          SgNode **node);
  virtual bool VisitDesignatedInitUpdateExpr(
      clang::DesignatedInitUpdateExpr *designated_init_update_expr,
      SgNode **node);

  virtual bool
  VisitExpressionTraitExpr(clang::ExpressionTraitExpr *expression_trait_expr,
                           SgNode **node);
  virtual bool VisitExtVectorElementExpr(
      clang::ExtVectorElementExpr *ext_vector_element_expr, SgNode **node);
  virtual bool VisitFloatingLiteral(clang::FloatingLiteral *floating_literal,
                                    SgNode **node);
  virtual bool VisitFullExpr(clang::FullExpr *full_expr, SgNode **node);
  virtual bool VisitConstantExpr(clang::ConstantExpr *constant_expr,
                                 SgNode **node);
  virtual bool
  VisitExprWithCleanups(clang::ExprWithCleanups *expr_with_cleanups,
                        SgNode **node);
  virtual bool
  VisitGenericSelectionExpr(clang::GenericSelectionExpr *generic_selection_expr,
                            SgNode **node);
  virtual bool VisitGNUNullExpr(clang::GNUNullExpr *gnu_null_expr,
                                SgNode **node);
  virtual bool VisitImaginaryLiteral(clang::ImaginaryLiteral *imaginary_literal,
                                     SgNode **node);
  virtual bool VisitImplicitValueInitExpr(
      clang::ImplicitValueInitExpr *implicit_value_init_expr, SgNode **node);
  bool appendEmbeddedData(SgExprListExp *list, const clang::Expr *initializer,
                          const clang::ArrayType *array);
  virtual bool VisitInitListExpr(clang::InitListExpr *init_list_expr,
                                 SgNode **node);
  virtual bool VisitIntegerLiteral(clang::IntegerLiteral *integer_literal,
                                   SgNode **node);
  bool lambdaHasConstexprSpecifier(const clang::LambdaExpr *lambda) const;
  virtual bool VisitLambdaExpr(clang::LambdaExpr *lambda_expr, SgNode **node);
  virtual bool VisitMaterializeTemporaryExpr(
      clang::MaterializeTemporaryExpr *materialize_temporary_expr,
      SgNode **node);
  virtual bool VisitMemberExpr(clang::MemberExpr *member_expr, SgNode **node);
  virtual bool
  VisitMSPropertyRefExpr(clang::MSPropertyRefExpr *ms_property_expr,
                         SgNode **node);
  virtual bool VisitMSPropertySubscriptExpr(
      clang::MSPropertySubscriptExpr *ms_property_subscript_expr,
      SgNode **node);
  virtual bool VisitNoInitExpr(clang::NoInitExpr *no_init_expr, SgNode **node);
  virtual bool VisitRequiresExpr(clang::RequiresExpr *requires_expr,
                                 SgNode **node);
  virtual bool VisitOffsetOfExpr(clang::OffsetOfExpr *offset_of_expr,
                                 SgNode **node);
  virtual bool VisitOpaqueValueExpr(clang::OpaqueValueExpr *opaque_value_expr,
                                    SgNode **node);
  virtual bool
  VisitUnresolvedLookupExpr(clang::UnresolvedLookupExpr *unresolved_lookup_expr,
                            SgNode **node);
  virtual bool
  VisitUnresolvedMemberExpr(clang::UnresolvedMemberExpr *unresolved_member_expr,
                            SgNode **node);
  virtual bool
  VisitPackExpansionExpr(clang::PackExpansionExpr *pack_expansion_expr,
                         SgNode **node);
  virtual bool VisitCXXParenListInitExpr(
      clang::CXXParenListInitExpr *cxx_paren_list_init_expr, SgNode **node);
  virtual bool VisitParenExpr(clang::ParenExpr *paren_expr, SgNode **node);
  virtual bool VisitParenListExpr(clang::ParenListExpr *paran_list_expr,
                                  SgNode **node);
  virtual bool VisitPredefinedExpr(clang::PredefinedExpr *predefined_expr,
                                   SgNode **node);
  virtual bool
  VisitPseudoObjectExpr(clang::PseudoObjectExpr *pseudo_object_expr,
                        SgNode **node);
  virtual bool
  VisitShuffleVectorExpr(clang::ShuffleVectorExpr *shuffle_vector_expr,
                         SgNode **node);
  virtual bool VisitSizeOfPackExpr(clang::SizeOfPackExpr *size_of_pack_expr,
                                   SgNode **node);
  virtual bool VisitSourceLocExpr(clang::SourceLocExpr *source_loc_expr,
                                  SgNode **node);
  virtual bool VisitStmtExpr(clang::StmtExpr *stmt_expr, SgNode **node);
  virtual bool VisitStringLiteral(clang::StringLiteral *string_literal,
                                  SgNode **node);
  virtual bool VisitSubstNonTypeTemplateParmExpr(
      clang::SubstNonTypeTemplateParmExpr *subst_non_type_template_parm_expr,
      SgNode **node);
  virtual bool VisitSubstNonTypeTemplateParmPackExpr(
      clang::SubstNonTypeTemplateParmPackExpr
          *subst_non_type_template_parm_pack_expr,
      SgNode **node);
  virtual bool VisitTypeTraitExpr(clang::TypeTraitExpr *type_trait,
                                  SgNode **node);
  virtual bool VisitUnaryExprOrTypeTraitExpr(
      clang::UnaryExprOrTypeTraitExpr *unary_expr_or_type_trait_expr,
      SgNode **node);
  virtual bool VisitUnaryOperator(clang::UnaryOperator *unary_operator,
                                  SgNode **node);
  virtual bool VisitVAArgExpr(clang::VAArgExpr *va_arg_expr, SgNode **node);
  virtual bool VisitLabelStmt(clang::LabelStmt *label_stmt, SgNode **node);
  virtual bool VisitWhileStmt(clang::WhileStmt *while_stmt, SgNode **node);

  virtual bool VisitType(clang::Type *type, SgNode **node);
  virtual bool VisitAdjustedType(clang::AdjustedType *adjusted_type,
                                 SgNode **node);
  virtual bool VisitDecayedType(clang::DecayedType *decayed_type,
                                SgNode **node);
  virtual bool VisitArrayType(clang::ArrayType *array_type, SgNode **node);
  virtual bool
  VisitConstantArrayType(clang::ConstantArrayType *constant_array_type,
                         SgNode **node);
  virtual bool VisitBitIntType(clang::BitIntType *bit_int_type, SgNode **node);
  virtual bool
  VisitDependentBitIntType(clang::DependentBitIntType *bit_int_type,
                           SgNode **node);
  virtual bool VisitDependentSizedArrayType(
      clang::DependentSizedArrayType *dependent_sized_array_type,
      SgNode **node);
  virtual bool
  VisitIncompleteArrayType(clang::IncompleteArrayType *incomplete_array_type,
                           SgNode **node);
  virtual bool
  VisitVariableArrayType(clang::VariableArrayType *variable_array_type,
                         SgNode **node);
  virtual bool VisitAtomicType(clang::AtomicType *atomic_type, SgNode **node);
  virtual bool VisitAttributedType(clang::AttributedType *attributed_type,
                                   SgNode **node);
  virtual bool
  VisitBlockPointerType(clang::BlockPointerType *block_pointer_type,
                        SgNode **node);
  virtual bool VisitBuiltinType(clang::BuiltinType *builtin_type,
                                SgNode **node);
  virtual bool VisitComplexType(clang::ComplexType *complex_type,
                                SgNode **node);
  virtual bool VisitDecltypeType(clang::DecltypeType *decltype_type,
                                 SgNode **node);
  virtual bool VisitDeducedType(clang::DeducedType *deduced_type,
                                SgNode **node);
  virtual bool VisitAutoType(clang::AutoType *auto_type, SgNode **node);
  virtual bool VisitDeducedTemplateSpecializationType(
      clang::DeducedTemplateSpecializationType
          *deduced_template_specialization_type,
      SgNode **node);
  // The operand of a type that depends on a template parameter, as an
  // expression without a parent
  SgExpression *buildDependentTypeOperand(const clang::Type *type,
                                          clang::Expr *operand,
                                          const char *context);
  virtual bool VisitDependentSizedExtVectorType(
      clang::DependentSizedExtVectorType *vector_type, SgNode **node);
  virtual bool VisitDependentVectorType(clang::DependentVectorType *vector_type,
                                        SgNode **node);
  virtual bool
  VisitFunctionNoProtoType(clang::FunctionNoProtoType *function_no_proto_type,
                           SgNode **node);
  virtual bool
  VisitFunctionProtoType(clang::FunctionProtoType *function_proass_symo_type,
                         SgNode **node);
  virtual bool VisitInjectedClassNameType(
      clang::InjectedClassNameType *injected_class_name_type, SgNode **node);
  virtual bool
  VisitMacroQualifiedType(clang::MacroQualifiedType *macro_qualified_type,
                          SgNode **node);
  virtual bool
  VisitMemberPointerType(clang::MemberPointerType *member_pointer_type,
                         SgNode **node);
  SgTemplateType *unexpandedTemplateParameterUse(SgTemplateType *parameter);
  virtual bool
  VisitPackExpansionType(clang::PackExpansionType *pack_expansion_type,
                         SgNode **node);
  virtual bool VisitParenType(clang::ParenType *paren_type, SgNode **node);
  virtual bool VisitPipeType(clang::PipeType *pipe_type, SgNode **node);
  virtual bool VisitPointerType(clang::PointerType *pointer_type,
                                SgNode **node);
  virtual bool VisitReferenceType(clang::ReferenceType *reference_type,
                                  SgNode **node);
  virtual bool
  VisitLValueReferenceType(clang::LValueReferenceType *lvalue_reference_type,
                           SgNode **node);
  virtual bool
  VisitRValueReferenceType(clang::RValueReferenceType *rvalue_reference_type,
                           SgNode **node);
  virtual bool VisitSubstTemplateTypeParmPackType(
      clang::SubstTemplateTypeParmPackType *subst_template_type_parm_pack_type,
      SgNode **node);
  virtual bool VisitSubstTemplateTypeParmType(
      clang::SubstTemplateTypeParmType *subst_template_type_parm_type,
      SgNode **node);
  virtual bool VisitEnumType(clang::EnumType *enum_type, SgNode **node);
  virtual bool VisitRecordType(clang::RecordType *record_type, SgNode **node);
  virtual bool VisitTemplateSpecializationType(
      clang::TemplateSpecializationType *template_specialization_type,
      SgNode **node);
  virtual bool VisitTemplateTypeParmType(
      clang::TemplateTypeParmType *template_type_parm_type, SgNode **node);
  virtual bool VisitTypedefType(clang::TypedefType *typedef_type,
                                SgNode **node);
  virtual bool VisitTypeOfExprType(clang::TypeOfExprType *type_of_expr_type,
                                   SgNode **node);
  virtual bool VisitTypeOfType(clang::TypeOfType *type_of_type, SgNode **node);
  virtual bool
  VisitDependentNameType(clang::DependentNameType *dependent_name_type,
                         SgNode **node);
  virtual bool
  VisitUnaryTransformType(clang::UnaryTransformType *unary_transform_type,
                          SgNode **node);
  virtual bool
  VisitUnresolvedUsingType(clang::UnresolvedUsingType *unresolved_using_type,
                           SgNode **node);
  virtual bool VisitVectorType(clang::VectorType *vector_type, SgNode **node);
  virtual bool VisitExtVectorType(clang::ExtVectorType *ext_vector_type,
                                  SgNode **node);
  virtual bool VisitUsingType(clang::UsingType *using_type, SgNode **node);

  // Preprocessing access
  std::pair<Sg_File_Info *, PreprocessingInfo *> preprocessor_top();
  // The tokens around a comment or directive that Clang has parsed.  A position
  // is `line << 32 | column`; it is 0 if there is no such token.  What is
  // written in a macro call only has the position of the call.
  struct NeighborTokens {
    uint64_t end_of_previous = 0;
    uint64_t begin_of_next = 0;
    uint64_t begin_of_macro_call = 0;
  };
  std::unordered_map<PreprocessingInfo *, NeighborTokens>
  findNeighborTokens() const;
  bool preprocessor_token_precedes(PreprocessingInfo *comment,
                                   unsigned length) const;
  bool preprocessor_pop();
  size_t preprocessor_list_size();
  std::vector<std::pair<Sg_File_Info *, PreprocessingInfo *>>
  preprocessor_remaining_records();
  void preprocessor_mark_attached(PreprocessingInfo *preprocessing_info);
  void validateDeclarationAttachmentSession();

  SgAsmOp::asm_operand_modifier_enum
  get_sgAsmOperandModifier(std::string modifier);

  std::string anonymousDeclarationId(const clang::NamedDecl *declaration);
};

void finishSageAST(ClangToSageTranslator &translator);

class SagePreprocessorRecord : public clang::PPCallbacks,
                               public clang::CommentHandler {
public:
  std::string getPhysicalFilename(clang::FileID file) const;
  std::string getPhysicalFilename(clang::FileEntryRef file) const;

  enum class IncludeOwnership {
    main_file,
    application_textual,
    system_textual,
    external,
    frontend_support,
    clang_pseudo_file
  };

protected:
  struct RecordedDirectiveLocationKey {
    std::string filename;
    unsigned line = 0;
    unsigned column = 0;
    int directive_type = 0;
    unsigned file_occurrence = 0;

    bool operator==(const RecordedDirectiveLocationKey &other) const {
      return filename == other.filename && line == other.line &&
             column == other.column && directive_type == other.directive_type &&
             file_occurrence == other.file_occurrence;
    }
  };

  struct RecordedDirectiveLocationKeyHash {
    size_t operator()(const RecordedDirectiveLocationKey &key) const {
      size_t hash = std::hash<std::string>{}(key.filename);
      hash ^= static_cast<size_t>(key.line) + 0x9e3779b9 + (hash << 6) +
              (hash >> 2);
      hash ^= static_cast<size_t>(key.column) + 0x9e3779b9 + (hash << 6) +
              (hash >> 2);
      hash ^= static_cast<size_t>(key.directive_type) + 0x9e3779b9 +
              (hash << 6) + (hash >> 2);
      hash ^= static_cast<size_t>(key.file_occurrence) + 0x9e3779b9 +
              (hash << 6) + (hash >> 2);
      return hash;
    }
  };

  struct RecordedDirectiveRef {
    Sg_File_Info *file_info = nullptr;
    PreprocessingInfo *preprocessing_info = nullptr;
  };

  struct RecordedDirectiveSourcePosition {
    clang::FileID file_id;
    clang::SourceLocation file_location;
    unsigned file_offset = 0;
  };

  // Tells where the parser is
  clang::CompilerInstance *p_compiler_instance = nullptr;
  clang::SourceManager *p_source_manager;
  clang::Preprocessor *p_preprocessor;

  std::vector<std::pair<Sg_File_Info *, PreprocessingInfo *>>
      p_preprocessor_record_list;
  std::unordered_map<RecordedDirectiveLocationKey,
                     std::vector<RecordedDirectiveRef>,
                     RecordedDirectiveLocationKeyHash>
      p_preprocessor_records_by_location;
  std::unordered_map<PreprocessingInfo *, RecordedDirectiveSourcePosition>
      p_preprocessor_record_positions;
  std::unordered_map<unsigned,
                     std::map<unsigned, std::vector<RecordedDirectiveRef>>>
      p_preprocessor_records_by_file_offset;
  std::unordered_map<unsigned, std::map<unsigned, RecordedDirectiveRef>>
      p_include_records_by_file_offset;
  std::unordered_map<unsigned,
                     std::map<unsigned, PreprocessingInfo::DirectiveType>>
      p_conditional_directives_by_file_offset;
  std::unordered_set<PreprocessingInfo *> p_removed_preprocessor_records;
  std::unordered_set<PreprocessingInfo *> p_attached_preprocessor_records;
  size_t p_preprocessor_record_cursor;
  bool p_preprocessor_record_list_sorted;
  bool p_record_header_directives;
  // The files that functions and classes of the source file include inside of
  // their bodies
  std::set<clang::FileID> p_files_in_bodies;
  std::map<std::string, IncludeOwnership> p_include_ownership_paths;
  std::map<std::string, std::set<PreprocessingInfo *>>
      p_resolved_include_directives;
  mutable std::unordered_map<std::string, std::string>
      p_normalized_include_ownership_paths;
  std::map<std::string, bool> p_search_directories;
  mutable std::unordered_map<unsigned, std::string>
      p_normalized_physical_paths_by_file_id;
  std::unordered_map<unsigned, unsigned>
      p_physical_occurrences_by_clang_file_id;
  std::map<std::string, size_t> p_pending_module_import_names;
  std::set<clang::SourceLocation> p_embed_directives;
  bool p_condition_asks_for_data = false;
  // How often the condition being read expands __COUNTER__
  unsigned p_condition_counter_steps = 0;
  // The functions and classes around the definitions of macros
  std::map<const clang::MacroInfo *, const clang::Decl *> p_macro_owners;
  struct ExpandedMacro {
    const clang::IdentifierInfo *name;
    const clang::MacroInfo *macro;
  };
  // The macros that the program uses, by their places in the files
  std::multimap<clang::SourceLocation, ExpandedMacro> p_expanded_macros;
  // A branch that is not compiled, up to the directive that ends it.
  struct SkippedFileRange {
    unsigned end_offset;
    unsigned closing_directive_offset;
  };
  // By file and by the offset of the directive that starts the branch.
  std::unordered_map<unsigned, std::map<unsigned, SkippedFileRange>>
      p_skipped_ranges;

  // The function or class whose body is being parsed, or null
  const clang::Decl *bodyBeingParsed() const;
  bool shouldRecordDirective(clang::SourceLocation loc) const;
  std::string getFilenameForLocation(clang::SourceLocation loc) const;
  void registerRecordedDirective(Sg_File_Info *file_info,
                                 PreprocessingInfo *preprocessing_info,
                                 clang::SourceLocation file_location);
  void unregisterRecordedDirective(Sg_File_Info *file_info,
                                   PreprocessingInfo *preprocessing_info);
  void markRecordedDirectiveRemoved(Sg_File_Info *file_info,
                                    PreprocessingInfo *preprocessing_info);
  void releaseRecordedDirective(
      std::pair<Sg_File_Info *, PreprocessingInfo *> &record);
  void compactRemovedRecordedDirectives();
  PreprocessingInfo *
  recordDirective(clang::SourceLocation loc,
                  PreprocessingInfo::DirectiveType directive_type,
                  const std::string &text);
  void recordIncludeOwnershipPath(const std::string &path,
                                  IncludeOwnership ownership,
                                  const char *context);
  void transferIncludeDirectiveToBoundary(
      clang::SourceLocation include_location,
      SgLocatedNode *source_interval_owner, SgLocatedNode *boundary_owner,
      PreprocessingInfo::RelativePositionType relative_position,
      bool allow_at_interval_start, const char *contract);
  void transferRecordedDirectiveToBoundary(
      RecordedDirectiveRef directive, SgLocatedNode *source_interval_owner,
      SgLocatedNode *boundary_owner,
      PreprocessingInfo::RelativePositionType relative_position,
      bool allow_at_interval_start, const char *contract);
  std::vector<RecordedDirectiveRef>
  recordedDirectivesWithin(clang::SourceRange source_range,
                           bool allow_at_interval_start,
                           const char *contract) const;
  std::vector<clang::SourceLocation>
  includeDirectiveLocationsWithin(clang::SourceRange source_range,
                                  bool allow_at_interval_start) const;

public:
  SagePreprocessorRecord(clang::SourceManager *source_manager,
                         clang::Preprocessor *preprocessor,
                         bool record_header_directives);
  ~SagePreprocessorRecord() override;
  unsigned requirePhysicalFileOccurrence(clang::FileID file_id,
                                         const char *context);
  void sortRecordedDirectives();
  void markAttached(PreprocessingInfo *preprocessing_info);
  std::vector<clang::SourceLocation> includeDirectiveLocationsStrictlyInside(
      clang::SourceRange source_range) const;
  std::vector<clang::SourceLocation>
  includeDirectiveLocationsAtStartOrStrictlyInside(
      clang::SourceRange source_range) const;
  void transferIncludeDirectiveToInitializerBoundary(
      clang::SourceLocation include_location,
      SgAggregateInitializer *aggregate_initializer,
      SgExpression *following_initializer_element);
  void transferIncludeDirectiveToAssignmentInitializer(
      clang::SourceLocation include_location,
      SgAssignInitializer *assignment_initializer);
  void transferIncludeDirectiveToClassBoundary(
      clang::SourceLocation include_location,
      SgClassDefinition *class_definition,
      SgDeclarationStatement *following_member);
  void transferDirectivesToExternalEnumBoundaries(
      clang::SourceRange source_range, SgEnumDeclaration *enum_declaration,
      const std::vector<std::pair<clang::SourceLocation, SgInitializedName *>>
          &source_body_enumerators);
  void transferDirectivesToFunctionBodyBoundary(
      clang::SourceRange source_range,
      SgFunctionDeclaration *function_declaration,
      SgFunctionDefinition *function_definition);
  void transferDirectivesToDeclarationGroupBoundary(
      clang::SourceRange source_range,
      SgDeclarationGroupStatement *declaration_group,
      SgDeclarationStatement *following_member);
  void transferDirectivesToDeclarationGroupTerminator(
      clang::SourceRange source_range,
      SgDeclarationGroupStatement *declaration_group,
      SgDeclarationStatement *final_member);
  bool sourceRangeContainsSkippedTokens(clang::SourceRange source_range) const;
  // The next token after the one at `location` that Clang parsed: directives
  // and the branches that they exclude are passed over.
  std::optional<clang::Token>
  findNextParsedToken(clang::SourceLocation location) const;
  // The file of a recorded comment or directive, and its offset there.
  std::pair<clang::FileID, unsigned>
  recordedPosition(PreprocessingInfo *record) const;
  // Whether the `length` characters in front of a comment have other tokens
  // than separators.
  bool tokenPrecedes(PreprocessingInfo *comment, unsigned length) const;
  bool isEmbedDirective(clang::SourceLocation location) const {
    return p_embed_directives.count(location) != 0;
  }
  clang::Preprocessor &getPreprocessor() const { return *p_preprocessor; }
  // The directories that the compiler searches for headers, and those of them
  // that it has without an option of the user
  void setSearchDirectories(const clang::HeaderSearchOptions &options,
                            const std::vector<std::string> &own_directories);
  // Whether a header comes with the compiler or the system, such as <vector>.
  // Only the declarations that the program needs are translated.
  bool isCompilerHeader(const std::string &path) const;
  void setCompilerInstance(clang::CompilerInstance *compiler_instance) {
    p_compiler_instance = compiler_instance;
  }
  // Whether a macro in a part of a file is defined inside of a function or
  // class, or isn't what its name means at the end of the program
  bool usesTemporaryMacro(clang::CharSourceRange range) const;
  bool containsConditionalDirective(clang::FileID file_id,
                                    unsigned begin_offset,
                                    unsigned end_offset) const;
  bool isInsideConditionalRegion(clang::FileID file_id, unsigned offset) const;
  void consumeIncludeDirectiveInFlattenedSyntax(
      clang::SourceLocation include_location,
      SgLocatedNode *source_interval_owner, const char *contract);
  IncludeOwnership
  includeOwnershipForLocation(clang::SourceLocation location) const;
  IncludeOwnership includeOwnershipForPath(const std::string &path) const;
  // Whether the body of a function or a class of the source file includes the
  // file of this place.  A transformation can make such code a part of the
  // source file.
  bool isInFileOfBody(clang::SourceLocation place) const;
  void recordFrontendSupportOwnershipPath(const std::string &path,
                                          const char *context);
  void recordExternalOwnershipPath(const std::string &path,
                                   const char *context);
  void recordImportedModuleOwnership(const clang::Module *imported_module,
                                     const char *context);
  void publishIncludeOwnership(SgSourceFile *source_file) const;
  void markStatementsWithEmbeddedData(SgSourceFile *source_file) const;
  PreprocessingInfo *
  recordSourceDirective(clang::SourceLocation loc,
                        PreprocessingInfo::DirectiveType directive_type);
  void recordCondition(clang::SourceLocation loc,
                       PreprocessingInfo::DirectiveType directive_type,
                       clang::PPCallbacks::ConditionValueKind value);

  void
  InclusionDirective(clang::SourceLocation HashLoc,
                     const clang::Token &IncludeTok, llvm::StringRef FileName,
                     bool IsAngled, clang::CharSourceRange FilenameRange,
                     clang::OptionalFileEntryRef File,
                     llvm::StringRef SearchPath, llvm::StringRef RelativePath,
                     const clang::Module *SuggestedModule, bool ModuleImported,
                     clang::SrcMgr::CharacteristicKind FileType) override;
  void EmbedDirective(clang::SourceLocation location, llvm::StringRef name,
                      bool isAngled, clang::OptionalFileEntryRef file,
                      const clang::LexEmbedParametersResult &) override;
  void HasEmbed(clang::SourceLocation location, llvm::StringRef name,
                bool isAngled, clang::OptionalFileEntryRef file) override;
  void MacroExpands(const clang::Token &name, const clang::MacroDefinition &,
                    clang::SourceRange, const clang::MacroArgs *) override;
  void FileChanged(clang::SourceLocation Loc, FileChangeReason Reason,
                   clang::SrcMgr::CharacteristicKind FileType,
                   clang::FileID PrevFID) override;
  void moduleImport(clang::SourceLocation ImportLoc, clang::ModuleIdPath Path,
                    const clang::Module *Imported) override;
  bool HandleComment(clang::Preprocessor &PP,
                     clang::SourceRange Comment) override;
  void MacroDefined(const clang::Token &MacroNameTok,
                    const clang::MacroDirective *MD) override;
  void MacroUndefined(const clang::Token &MacroNameTok,
                      const clang::MacroDefinition &MD,
                      const clang::MacroDirective *Undef) override;
  void SourceRangeSkipped(clang::SourceRange Range,
                          clang::SourceLocation EndifLoc) override;
  void If(clang::SourceLocation Loc, clang::SourceRange ConditionRange,
          clang::PPCallbacks::ConditionValueKind ConditionValue) override;
  void Elif(clang::SourceLocation Loc, clang::SourceRange ConditionRange,
            clang::PPCallbacks::ConditionValueKind ConditionValue,
            clang::SourceLocation IfLoc) override;
  void Ifdef(clang::SourceLocation Loc, const clang::Token &MacroNameTok,
             const clang::MacroDefinition &MD) override;
  void Ifndef(clang::SourceLocation Loc, const clang::Token &MacroNameTok,
              const clang::MacroDefinition &MD) override;
  void Elifdef(clang::SourceLocation Loc, const clang::Token &MacroNameTok,
               const clang::MacroDefinition &MD) override;
  void Elifdef(clang::SourceLocation Loc, clang::SourceRange ConditionRange,
               clang::SourceLocation IfLoc) override;
  void Elifndef(clang::SourceLocation Loc, const clang::Token &MacroNameTok,
                const clang::MacroDefinition &MD) override;
  void Elifndef(clang::SourceLocation Loc, clang::SourceRange ConditionRange,
                clang::SourceLocation IfLoc) override;
  void Else(clang::SourceLocation Loc, clang::SourceLocation IfLoc) override;
  void Endif(clang::SourceLocation Loc, clang::SourceLocation IfLoc) override;

  std::pair<Sg_File_Info *, PreprocessingInfo *> top();
  bool pop();
  std::vector<std::pair<Sg_File_Info *, PreprocessingInfo *>>
  remainingRecords() const;
  size_t size() const {
    return p_preprocessor_record_cursor < p_preprocessor_record_list.size()
               ? p_preprocessor_record_list.size() -
                     p_preprocessor_record_cursor
               : 0;
  }
};

#endif /* _CLANG_FRONTEND_PRIVATE_HPP_ */
