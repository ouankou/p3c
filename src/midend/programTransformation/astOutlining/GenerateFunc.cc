/**
 *  \file Transform/GenerateFunc.cc
 *
 *  \brief Generates an outlined (independent) C-callable function
 *  from an SgBasicBlock.
 *
 *  This outlining implementation specifically generates C-callable
 *  routines for use in an empirical tuning application. Such routines
 *  can be isolated into their own, dynamically shareable modules.
 */

#include "sage3basic.h"

#include "rose_config.h"

#include "fixupCopy.h"
#include "omp_lowering.h"
#include "sageBuilder.h"

#include <algorithm>
#include <functional>
#include <iostream>

#include <map>

#include <memory>

#include <set>

#include <string>

#include <unordered_map>

#include <vector>

#include "ASTtools.hh"
#include "AstNodes/Expression/ExpressionTypeClassification.h"

#include "Copy.hh"

#include "Outliner.hh"

#include "RoseAst.h"

#include "VarSym.hh"

//! Stores a variable symbol remapping.
typedef std::map<const SgVariableSymbol *, SgVariableSymbol *> VarSymRemap_t;

using namespace std;
using namespace SageInterface;
using namespace SageBuilder;

static std::map<const SgInitializedName *, size_t> captured_value_depths;
static std::set<const SgInitializedName *> this_pointers;
static std::set<const SgInitializedName *> array_bounds;

size_t Outliner::capturedValueDepth(const SgInitializedName *variable) {
  const auto depth = captured_value_depths.find(variable);
  return depth == captured_value_depths.end() ? 0 : depth->second;
}

bool Outliner::isCapturePointer(const SgInitializedName *variable) {
  return capturedValueDepth(variable) > 0 || this_pointers.count(variable) != 0;
}

void Outliner::addThisPointer(const SgInitializedName *variable) {
  this_pointers.insert(variable);
}

void Outliner::addArrayBound(const SgInitializedName *variable) {
  array_bounds.insert(variable);
}

bool Outliner::isArrayBound(const SgInitializedName *variable) {
  return array_bounds.count(variable) != 0;
}

bool Outliner::namesArrayBound(SgType *type) {
  for (SgType *part : type->getInternalTypes()) {
    auto *array = isSgArrayType(part);
    auto *bound =
        array != nullptr ? isSgVarRefExp(array->get_index()) : nullptr;
    if (bound != nullptr &&
        isArrayBound(bound->get_symbol()->get_declaration()))
      return true;
  }
  return false;
}

void Outliner::copyCaptures(const SgCopyHelp::copiedNodeMapType &copies,
                            bool replace) {
  const auto copyOf = [&](const SgInitializedName *variable) {
    const auto copy = copies.find(variable);
    return copy != copies.end() && copy->second != variable
               ? isSgInitializedName(copy->second)
               : nullptr;
  };
  const auto depths = captured_value_depths;
  for (const auto &[variable, depth] : depths) {
    SgInitializedName *copy = copyOf(variable);
    if (copy == nullptr)
      continue;
    captured_value_depths[copy] = depth;
    if (replace)
      captured_value_depths.erase(variable);
  }
  for (auto *variables : {&this_pointers, &array_bounds}) {
    const std::set<const SgInitializedName *> originals = *variables;
    for (const SgInitializedName *variable : originals) {
      SgInitializedName *copy = copyOf(variable);
      if (copy == nullptr)
        continue;
      variables->insert(copy);
      if (replace)
        variables->erase(variable);
    }
  }
}

void Outliner::forgetCaptures(SgNode *root) {
  for (SgNode *node : NodeQuery::querySubTree(root, V_SgInitializedName)) {
    const auto *variable = isSgInitializedName(node);
    captured_value_depths.erase(variable);
    this_pointers.erase(variable);
    array_bounds.erase(variable);
  }
}

void Outliner::clearCaptures() {
  captured_value_depths.clear();
  this_pointers.clear();
  array_bounds.clear();
}

bool Outliner::isClauseVariableName(const SgVarRefExp *reference) {
  if (auto *flush =
          isSgOmpFlushStatement(reference->get_parent()->get_parent()))
    return reference->get_parent() == flush->get_variable_list();
  auto *clause = getEnclosingNode<SgOmpVariablesClause>(reference);
  return clause != nullptr &&
         (isSgOmpMapItem(reference->get_parent()) != nullptr ||
          reference->get_parent() == clause->get_variables());
}

namespace {

struct OutlinedFunctionParameterPlan {
  SgFunctionParameterList *definition_parameters = NULL;
  SgFunctionParameterList *syntax_parameters = NULL;
  bool has_distinct_source_parameters = false;
  std::map<SgType *, SgType *> types_in_signature;
  SgInitializedName *wrapper_parameter = NULL;
  std::map<const SgVariableSymbol *, SgInitializedName *> direct_parameters;
  std::map<const SgVariableSymbol *, SgInitializedName *>
      direct_syntax_parameters;
};

SgFunctionParameterList *
cloneCanonicalParameterList(SgFunctionParameterList *definition_parameters) {
  if (definition_parameters == NULL ||
      definition_parameters->get_parent() != NULL) {
    fprintf(stderr, "REX_OUTLINER_INVARIANT[function-signature-construction]: "
                    "defining parameter list is null or already owned\n");
    ROSE_ABORT();
  }

  for (SgInitializedName *definition_parameter :
       definition_parameters->get_args()) {
    if (definition_parameter == NULL ||
        definition_parameter->get_type() == NULL ||
        definition_parameter->get_initializer() != NULL ||
        definition_parameter->get_parent() != definition_parameters) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[function-signature-construction]: "
              "defining parameter is null, untyped, initialized, or "
              "structurally detached\n");
      ROSE_ABORT();
    }
  }
  return SageBuilder::buildSemanticFunctionParameterList(definition_parameters);
}

void validateOutlinedFunctionSignature(
    SgFunctionDeclaration *definition,
    SgFunctionParameterList *expected_definition_parameters) {
  SgFunctionDeclaration *canonical =
      definition != NULL ? isSgFunctionDeclaration(
                               definition->get_firstNondefiningDeclaration())
                         : NULL;
  SgFunctionParameterList *definition_parameters =
      definition != NULL ? definition->get_parameterList() : NULL;
  SgFunctionParameterList *canonical_parameters =
      canonical != NULL ? canonical->get_parameterList() : NULL;
  SgFunctionType *definition_type =
      definition != NULL ? definition->get_type() : NULL;
  SgFunctionType *canonical_type =
      canonical != NULL ? canonical->get_type() : NULL;

  if (definition == NULL || definition->get_definition() == NULL ||
      definition->get_definingDeclaration() != definition ||
      canonical == NULL || canonical == definition ||
      canonical->get_firstNondefiningDeclaration() != canonical ||
      canonical->get_definingDeclaration() != definition ||
      definition_parameters == NULL ||
      definition_parameters != expected_definition_parameters ||
      definition_parameters->get_parent() != definition ||
      canonical_parameters == NULL ||
      canonical_parameters == definition_parameters ||
      canonical_parameters->get_parent() != canonical ||
      definition_type == NULL || canonical_type != definition_type) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[function-signature-family]: defining and "
            "canonical declarations were not published as one exact typed "
            "family\n");
    ROSE_ABORT();
  }

  SgScopeStatement *scope = canonical->get_scope();
  ROSE_ASSERT(scope != nullptr && definition->get_scope() == scope);
  SgSymbolTable *table = scope->get_symbol_table();
  ROSE_ASSERT(table != nullptr && table->get_parent() == scope);
  SgSymbol *symbol = scope->find_symbol_from_declaration(canonical);
  ROSE_ASSERT(symbol != nullptr);
  ROSE_ASSERT(symbol->variantT() ==
              (isSgTemplateFunctionDeclaration(canonical) != nullptr
                   ? V_SgTemplateFunctionSymbol
                   : V_SgFunctionSymbol));
  ROSE_ASSERT(symbol->get_symbol_basis() == canonical &&
              symbol->get_type() == canonical_type &&
              symbol->get_parent() == table && table->exists(symbol));

  const SgInitializedNamePtrList &definition_arguments =
      definition_parameters->get_args();
  const SgInitializedNamePtrList &canonical_arguments =
      canonical_parameters->get_args();
  const SgTypePtrList &function_argument_types =
      definition_type->get_arguments();
  if (definition_arguments.size() != canonical_arguments.size() ||
      definition_arguments.size() != function_argument_types.size()) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[function-signature-family]: declaration "
            "and function-type arities differ\n");
    ROSE_ABORT();
  }

  for (size_t index = 0; index < definition_arguments.size(); ++index) {
    SgInitializedName *definition_argument = definition_arguments[index];
    SgInitializedName *canonical_argument = canonical_arguments[index];
    if (definition_argument == NULL || canonical_argument == NULL ||
        definition_argument == canonical_argument ||
        definition_argument->get_parent() != definition_parameters ||
        canonical_argument->get_parent() != canonical_parameters ||
        definition_argument->get_name() != canonical_argument->get_name() ||
        !SageInterface::isTypeOrCopy(definition_argument->get_type(),
                                     canonical_argument->get_type()) ||
        !SageInterface::isTypeOrCopy(
            SageBuilder::functionParameterTypeFromDeclaredType(
                definition_argument->get_type()),
            function_argument_types[index])) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[function-signature-family]: parameter "
              "index=%zu differs across the exact declaration family\n",
              index);
      ROSE_ABORT();
    }
  }
}

} // namespace

//! Creates a non-member function.
static SgFunctionDeclaration *
createFuncSkeleton(const string &name, SgType *ret_type,
                   const OutlinedFunctionParameterPlan &plan,
                   SgScopeStatement *scope) {
  ROSE_ASSERT(scope != NULL);
  ROSE_ASSERT(Outliner::isValidOutliningScope(scope));
  SgFunctionParameterList *params = plan.definition_parameters;
  ROSE_ASSERT(plan.syntax_parameters != nullptr);
  auto ownership =
      SageBuilder::function_declaration_ownership::sourceLexicalIn(scope);
  if (plan.has_distinct_source_parameters)
    ownership = ownership.withSourceParameterList(plan.syntax_parameters);
  else
    ROSE_ASSERT(plan.syntax_parameters == params);
  SgFunctionDeclaration *func;
  SgFunctionParameterList *canonical_params =
      cloneCanonicalParameterList(params);
  SgFunctionDeclaration *canonical =
      SageBuilder::buildNondefiningFunctionDeclaration(
          SageBuilder::function_declaration_ownership::semanticAuxiliary(),
          name, ret_type, canonical_params, scope);
  if (canonical == NULL ||
      canonical->get_firstNondefiningDeclaration() != canonical) {
    fprintf(stderr, "REX_OUTLINER_INVARIANT[function-signature-construction]: "
                    "outlined function has no exact canonical declaration\n");
    ROSE_ABORT();
  }
  func = SageBuilder::buildDefiningFunctionDeclaration(
      ownership, name, ret_type, params, scope,
      /*buildTemplateInstantiation=*/false, canonical,
      /*templateArgumentsList=*/NULL,
      /*forceFreeFunctionScope=*/false);

  validateOutlinedFunctionSignature(func, params);

  return func;
}

static bool collectNamedNamespaceQualifierTokens(SgScopeStatement *scope,
                                                 SgStringList &tokens) {
  tokens.clear();

  std::vector<std::string> reversed_tokens;
  std::set<SgScopeStatement *> visited;
  for (SgScopeStatement *current = scope; current != NULL;
       current = current->get_scope()) {
    if (!visited.insert(current).second)
      break;

    if (isSgGlobal(current) != NULL)
      break;

    SgNamespaceDefinitionStatement *namespace_definition =
        isSgNamespaceDefinitionStatement(current);
    if (namespace_definition == NULL)
      continue;

    SgNamespaceDeclarationStatement *namespace_declaration =
        namespace_definition->get_namespaceDeclaration();
    ROSE_ASSERT(namespace_declaration != NULL);

    if (namespace_declaration->get_isUnnamedNamespace())
      return false;
    const std::string name = namespace_declaration->get_name().getString();

    // These are source-spelling fragments for a newly generated qualified
    // reference, not semantic namespace names.  Preserve the delimiter in the
    // producer-owned token exactly as the Clang frontend does for written
    // qualifiers.
    reversed_tokens.push_back(name + "::");
  }

  if (reversed_tokens.empty())
    return false;

  for (std::vector<std::string>::reverse_iterator it = reversed_tokens.rbegin();
       it != reversed_tokens.rend(); ++it) {
    tokens.push_back(*it);
  }
  return true;
}

static void preserveMovedNamespaceFunctionBindings(SgBasicBlock *func_body) {
  ROSE_ASSERT(func_body != NULL);

  RoseAst ast(func_body);
  for (RoseAst::iterator it = ast.begin(); it != ast.end(); ++it) {
    SgFunctionRefExp *function_ref = isSgFunctionRefExp(*it);
    if (function_ref == NULL)
      continue;

    SgFunctionSymbol *function_symbol = function_ref->get_symbol();
    if (function_symbol == NULL)
      continue;

    SgFunctionDeclaration *function_declaration =
        function_symbol->get_declaration();
    if (function_declaration == NULL)
      continue;

    SgStringList qualifier_tokens;
    if (isSgClassDefinition(function_declaration->get_scope()) ||
        SageInterface::isHiddenFriend(function_declaration) ||
        !collectNamedNamespaceQualifierTokens(function_declaration->get_scope(),
                                              qualifier_tokens))
      continue;

    function_ref->set_explicit_global_qualification(true);
    function_ref->set_explicit_name_qualification_tokens(qualifier_tokens);
    function_ref->set_explicit_name_qualification_length(
        static_cast<int>(qualifier_tokens.size()));
    function_ref->set_global_qualification_required(true);
    function_ref->set_name_qualification_length(
        static_cast<int>(qualifier_tokens.size()));
    function_ref->markAsModified();
  }
}

static SgTemplateParameterPtrList *
copyTemplateParameterList(const SgTemplateParameterPtrList &params) {
  SgTemplateParameterPtrList *copy = new SgTemplateParameterPtrList();
  for (SgTemplateParameterPtrList::const_iterator it = params.begin();
       it != params.end(); ++it) {
    SgTemplateParameter *param = *it;
    ROSE_ASSERT(param != NULL);
    SgTemplateParameter *param_copy =
        SageInterface::cloneDetachedGeneratedTemplateParameter(
            param, "outlined-function-template-parameter");
    // Every use names all arguments.
    SageInterface::removeDefaultArgument(param_copy);
    // The arguments satisfy the constraints already.
    if (param_copy->get_sourceTypeConstraint() != NULL)
      param_copy->set_templateParameterKeyword(
          SgTemplateParameter::keyword_typename);
    for (SgExpression *constraint : {param_copy->get_typeConstraint(),
                                     param_copy->get_sourceTypeConstraint()}) {
      if (constraint == NULL)
        continue;
      constraint->set_parent(NULL);
      SageInterface::deleteAST(constraint);
    }
    param_copy->set_typeConstraint(NULL);
    param_copy->set_sourceTypeConstraint(NULL);
    copy->push_back(param_copy);
  }
  return copy;
}

// The template parameters a declaration's body can name are the ones its
// lexical template headers declare, outermost first.  A member defined inside
// its class sees the class's headers.  An out-of-line definition spells every
// enclosing header itself, the outer levels in sourceSpelledTemplateHeaders
// and the immediate one in its own parameter list; those are distinct
// parameters from the class's and may have different names.
static void
appendLexicalTemplateParameters(SgDeclarationStatement *declaration,
                                SgTemplateParameterPtrList &parameters) {
  ROSE_ASSERT(declaration != NULL);
  const SgTemplateParameterListPtrList *outer = NULL;
  const SgTemplateParameterPtrList *own = NULL;
  if (SgFunctionDeclaration *function = isSgFunctionDeclaration(declaration)) {
    outer = &function->get_sourceSpelledTemplateHeaders();
    if (SgTemplateFunctionDeclaration *function_template =
            isSgTemplateFunctionDeclaration(function))
      own = &function_template->get_templateParameters();
    else if (SgTemplateMemberFunctionDeclaration *member_template =
                 isSgTemplateMemberFunctionDeclaration(function))
      own = &member_template->get_templateParameters();
  } else if (SgClassDeclaration *class_decl =
                 isSgClassDeclaration(declaration)) {
    outer = &class_decl->get_sourceSpelledTemplateHeaders();
    if (SgTemplateClassDeclaration *class_template =
            isSgTemplateClassDeclaration(class_decl))
      own = &class_template->get_templateParameters();
  } else {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[template-header-owner]: declaration=%p "
            "kind=%s is neither a function nor a class\n",
            static_cast<void *>(declaration),
            declaration->class_name().c_str());
    ROSE_ABORT();
  }

  auto *enclosing = isSgClassDefinition(declaration->get_parent());
  if (isSgClassDeclaration(declaration)) {
    // A lambda and a local class can use the parameters of the function around
    // them.
    if (SgFunctionDeclaration *function =
            SageInterface::getEnclosingFunctionDeclaration(declaration))
      appendLexicalTemplateParameters(function, parameters);
  } else if (auto *closure = isSgClassDefinition(declaration->get_scope())) {
    // The function of a lambda is not a visible member of its class.
    if (closure->get_declaration()->get_class_type() ==
        SgClassDeclaration::e_lambda_closure)
      enclosing = closure;
  }

  if (enclosing != nullptr) {
    if (!outer->empty()) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[template-header-owner]: declaration=%p "
              "inside its class spells outer template headers\n",
              static_cast<void *>(declaration));
      ROSE_ABORT();
    }
    appendLexicalTemplateParameters(enclosing->get_declaration(), parameters);
  } else {
    for (SgTemplateParameterList *header : *outer) {
      ROSE_ASSERT(header != NULL);
      const SgTemplateParameterPtrList header_parameters = header->get_args();
      parameters.insert(parameters.end(), header_parameters.begin(),
                        header_parameters.end());
    }
  }
  if (own != NULL)
    parameters.insert(parameters.end(), own->begin(), own->end());
}

// The type of a value and the parameters of a template template parameter can
// depend on the parameters ahead of them.
static bool dependsOnParameters(SgTemplateParameter *parameter,
                                const std::set<std::string> &names) {
  if (SgInitializedName *value = parameter->get_initializedName())
    for (const std::string &used : ASTtools::namedTemplateParameters(value))
      if (names.count(used) != 0)
        return true;
  auto *declared =
      isSgTemplateDeclaration(parameter->get_templateDeclaration());
  if (parameter->get_parameterType() !=
          SgTemplateParameter::template_parameter ||
      declared == nullptr)
    return false;
  const SgTemplateParameterPtrList &own = declared->get_templateParameters();
  return std::any_of(own.begin(), own.end(), [&](SgTemplateParameter *inner) {
    return dependsOnParameters(inner, names);
  });
}

SgTemplateParameterPtrList
Outliner::outlinedTemplateParameters(SgFunctionDeclaration *function,
                                     std::set<std::string> *left_out) {
  SgTemplateParameterPtrList lexical;
  appendLexicalTemplateParameters(function, lexical);
  SgTemplateParameterPtrList parameters;
  SgTemplateParameterPtrList packs;
  std::set<std::string> behind_packs;
  for (SgTemplateParameter *parameter : lexical) {
    const std::string name = ASTtools::templateParameterName(parameter);
    if (name.empty())
      continue;
    if (parameter->get_is_parameter_pack()) {
      packs.push_back(parameter);
      behind_packs.insert(name);
      continue;
    }
    const bool depends = dependsOnParameters(parameter, behind_packs);
    if (depends)
      behind_packs.insert(name);
    else
      parameters.push_back(parameter);
    if (depends && left_out != nullptr)
      left_out->insert(name);
  }
  parameters.insert(parameters.end(), packs.begin(), packs.end());
  return parameters;
}

static const Outliner::OutlinedLocalTypeTemplateEntry *
findLocalTypeTemplateEntry(const Outliner::OutlinedLocalTypeTemplatePlan &plan,
                           const SgInitializedName *variable) {
  for (const Outliner::OutlinedLocalTypeTemplateEntry &entry : plan.entries)
    if (entry.variables.count(variable) != 0)
      return &entry;
  return nullptr;
}

// The parameters of an outlined function or of the structure for its arguments
static SgTemplateParameterPtrList outlinedTemplateParameters(
    SgFunctionDeclaration *source,
    const Outliner::OutlinedLocalTypeTemplatePlan &plan) {
  SgTemplateParameterPtrList parameters =
      Outliner::outlinedTemplateParameters(source);
  for (const Outliner::OutlinedLocalTypeTemplateEntry &entry : plan.entries)
    parameters.insert(parameters.begin() + entry.template_parameter_index,
                      entry.parameter);
  return parameters;
}

static void bindLocalTypeTemplatePlanToDefinition(
    SgFunctionDeclaration *function,
    Outliner::OutlinedLocalTypeTemplatePlan &plan) {
  if (plan.entries.empty())
    return;

  SgTemplateFunctionDeclaration *template_function =
      isSgTemplateFunctionDeclaration(function);
  const SgTemplateParameterPtrList *parameters =
      template_function != NULL ? &template_function->get_templateParameters()
                                : NULL;
  if (parameters == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[local-type-plan]: generated local-type "
            "plan has no defining function template\n");
    ROSE_ABORT();
  }

  for (Outliner::OutlinedLocalTypeTemplateEntry &entry : plan.entries) {
    if (entry.argument == NULL || entry.owning_function == NULL ||
        entry.template_parameter_index >= parameters->size()) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[local-type-plan]: entry source=%p "
              "owner=%p index=%zu is incomplete for %zu template "
              "parameters\n",
              static_cast<void *>(entry.argument),
              static_cast<void *>(entry.owning_function),
              entry.template_parameter_index, parameters->size());
      ROSE_ABORT();
    }
    SgTemplateParameter *parameter =
        (*parameters)[entry.template_parameter_index];
    SgTemplateType *parameter_type =
        parameter != NULL ? isSgTemplateType(parameter->get_type()) : NULL;
    if (parameter_type == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[local-type-plan]: generated parameter "
              "at index=%zu is not one exact type parameter\n",
              entry.template_parameter_index);
      ROSE_ABORT();
    }
    entry.defining_parameter_type = parameter_type;
  }
}

static SgFunctionDeclaration *
createTemplateFuncSkeleton(const string &name, SgType *ret_type,
                           const OutlinedFunctionParameterPlan &plan,
                           SgScopeStatement *scope,
                           const SgTemplateParameterPtrList &template_params) {
  ROSE_ASSERT(scope != NULL);
  ROSE_ASSERT(isSgGlobal(scope) != NULL);
  SgFunctionParameterList *params = plan.definition_parameters;
  ROSE_ASSERT(plan.syntax_parameters != nullptr);
  auto ownership =
      SageBuilder::function_declaration_ownership::sourceLexicalIn(scope);
  if (plan.has_distinct_source_parameters)
    ownership = ownership.withSourceParameterList(plan.syntax_parameters);
  else
    ROSE_ASSERT(plan.syntax_parameters == params);

  SgFunctionParameterList *nondef_params = cloneCanonicalParameterList(params);
  SgTemplateParameterPtrList *template_params_copy =
      copyTemplateParameterList(template_params);
  SgTemplateParameterPtrList *defining_template_params_copy =
      copyTemplateParameterList(template_params);

  SgTemplateFunctionDeclaration *nondef =
      SageBuilder::buildNondefiningTemplateFunctionDeclaration(
          SageBuilder::function_declaration_ownership::semanticAuxiliary(),
          name, ret_type, nondef_params, scope, template_params_copy);
  delete template_params_copy;
  ROSE_ASSERT(nondef != NULL);

  SgTemplateFunctionDeclaration *def =
      SageBuilder::buildDefiningTemplateFunctionDeclaration(
          ownership, name, ret_type, params, scope, nondef,
          defining_template_params_copy);
  delete defining_template_params_copy;
  ROSE_ASSERT(def != NULL);
  validateOutlinedFunctionSignature(def, params);

  return def;
}

SgClassDeclaration *Outliner::buildWrapperDeclaration(
    const SgName &name, SgFunctionDeclaration *source, SgScopeStatement *scope,
    const OutlinedLocalTypeTemplatePlan &local_type_template_plan) {
  const auto ownership =
      SageBuilder::declaration_ownership::transformationDetached();
  const SgTemplateParameterPtrList parameters =
      ::outlinedTemplateParameters(source, local_type_template_plan);
  if (parameters.empty())
    return SageBuilder::buildStructDeclaration(ownership, name, scope);

  const auto scopes =
      SageBuilder::template_class_declaration_scopes::fromExactSemanticScope(
          scope);
  SgTemplateArgumentPtrList no_arguments;
  std::unique_ptr<SgTemplateParameterPtrList> canonical_parameters(
      copyTemplateParameterList(parameters));
  std::unique_ptr<SgTemplateParameterPtrList> defining_parameters(
      copyTemplateParameterList(parameters));
  SgTemplateClassDeclaration *canonical =
      SageBuilder::buildNondefiningTemplateClassDeclaration(
          SageBuilder::declaration_ownership::semanticAuxiliary(), name,
          SgClassDeclaration::e_struct, scopes, canonical_parameters.get(),
          &no_arguments, &name);
  return SageBuilder::buildTemplateClassDeclaration(
      ownership, name, SgClassDeclaration::e_struct, scopes, canonical,
      canonical_parameters.get(), defining_parameters.get(), &no_arguments,
      &name);
}

static SgTypedefDeclaration *
canonicalTypedefDeclaration(SgDeclarationStatement *decl) {
  SgTypedefDeclaration *typedef_decl = isSgTypedefDeclaration(decl);
  if (typedef_decl == NULL)
    return NULL;

  if (SgTypedefDeclaration *defining_decl =
          isSgTypedefDeclaration(typedef_decl->get_definingDeclaration())) {
    return defining_decl;
  }

  return typedef_decl;
}

static SgClassDefinition *classDefinitionFromDeclaration(SgNode *node) {
  SgClassDeclaration *class_decl = isSgClassDeclaration(node);
  if (class_decl == NULL)
    return NULL;

  if (SgClassDefinition *definition = class_decl->get_definition())
    return definition;

  if (SgClassDeclaration *defining_decl =
          isSgClassDeclaration(class_decl->get_definingDeclaration())) {
    return defining_decl->get_definition();
  }

  return NULL;
}

static SgTypedefDeclaration *
lookupTypedefDeclarationInScope(const SgName &name, SgScopeStatement *scope) {
  if (scope == NULL)
    return NULL;

  if (SgTypedefSymbol *symbol = scope->lookup_typedef_symbol(name)) {
    if (SgTypedefDeclaration *typedef_decl =
            canonicalTypedefDeclaration(symbol->get_declaration())) {
      return typedef_decl;
    }
  }

  if (SgDeclarationScope *declaration_scope = isSgDeclarationScope(scope)) {
    if (SgClassDefinition *class_definition =
            classDefinitionFromDeclaration(declaration_scope->get_parent())) {
      if (SgTypedefSymbol *symbol =
              class_definition->lookup_typedef_symbol(name)) {
        return canonicalTypedefDeclaration(symbol->get_declaration());
      }
    }
  }

  return NULL;
}

static SgTypedefDeclaration *
typedefDeclarationFromNonrealType(SgNonrealType *nonreal_type) {
  if (nonreal_type == NULL)
    return NULL;

  SgNonrealDecl *nonreal_decl =
      isSgNonrealDecl(nonreal_type->get_declaration());
  if (nonreal_decl == NULL)
    return NULL;

  if (SgTypedefDeclaration *typedef_decl = canonicalTypedefDeclaration(
          nonreal_decl->get_templateDeclaration())) {
    return typedef_decl;
  }

  return lookupTypedefDeclarationInScope(nonreal_decl->get_name(),
                                         nonreal_decl->get_scope());
}

static void
collectTypedefsFromType(SgType *type,
                        std::vector<SgTypedefDeclaration *> &typedefs,
                        std::set<SgTypedefDeclaration *> &seen) {
  if (type == NULL)
    return;

  if (SgModifierType *modifier_type = isSgModifierType(type)) {
    collectTypedefsFromType(modifier_type->get_base_type(), typedefs, seen);
    return;
  }
  if (SgPointerType *pointer_type = isSgPointerType(type)) {
    collectTypedefsFromType(pointer_type->get_base_type(), typedefs, seen);
    return;
  }
  if (SgReferenceType *reference_type = isSgReferenceType(type)) {
    collectTypedefsFromType(reference_type->get_base_type(), typedefs, seen);
    return;
  }
  if (SgRvalueReferenceType *reference_type = isSgRvalueReferenceType(type)) {
    collectTypedefsFromType(reference_type->get_base_type(), typedefs, seen);
    return;
  }
  if (SgArrayType *array_type = isSgArrayType(type)) {
    collectTypedefsFromType(array_type->get_base_type(), typedefs, seen);
    return;
  }

  if (auto *function = isSgFunctionType(type)) {
    collectTypedefsFromType(function->get_return_type(), typedefs, seen);
    for (SgType *parameter : function->get_arguments())
      collectTypedefsFromType(parameter, typedefs, seen);
    return;
  }

  if (SgTypedefType *typedef_type = isSgTypedefType(type)) {
    SgTypedefDeclaration *typedef_decl =
        canonicalTypedefDeclaration(typedef_type->get_declaration());
    if (typedef_decl == NULL)
      return;

    collectTypedefsFromType(typedef_type->get_base_type(), typedefs, seen);

    if (seen.insert(typedef_decl).second)
      typedefs.push_back(typedef_decl);
  } else if (SgNonrealType *nonreal_type = isSgNonrealType(type)) {
    SgTypedefDeclaration *typedef_decl =
        typedefDeclarationFromNonrealType(nonreal_type);
    if (typedef_decl == NULL)
      return;

    collectTypedefsFromType(typedef_decl->get_base_type(), typedefs, seen);
    if (seen.insert(typedef_decl).second)
      typedefs.push_back(typedef_decl);
  }
}

static void
collectExplicitTypeReferences(SgNode *root,
                              std::vector<SgTypedefDeclaration *> &typedefs,
                              std::set<SgTypedefDeclaration *> &seen) {
  ROSE_ASSERT(root != NULL);
  RoseAst ast(root);
  for (RoseAst::iterator i = ast.begin(); i != ast.end(); ++i) {
    SgNode *node = *i;
    if (SgInitializedName *initialized_name = isSgInitializedName(node))
      collectTypedefsFromType(initialized_name->get_type(), typedefs, seen);
    if (auto *function = isSgFunctionDeclaration(node)) {
      collectTypedefsFromType(function->get_type(), typedefs, seen);
      collectTypedefsFromType(function->get_type_syntax(), typedefs, seen);
    }

    // The moved outlined body can contain only a reference to a variable that
    // is reconstructed later as an outlined-function local.  Its typedef is
    // therefore observable through the reference symbol even though no
    // SgInitializedName is structurally present in the moved block yet.
    if (SgVarRefExp *var_ref = isSgVarRefExp(node)) {
      SgVariableSymbol *symbol = var_ref->get_symbol();
      SgInitializedName *declaration =
          symbol != NULL ? symbol->get_declaration() : NULL;
      if (declaration == NULL || declaration->get_type() == NULL) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[local-typedef-source]: var-ref=%p "
                "has no typed declaration\n",
                static_cast<void *>(var_ref));
        ROSE_ABORT();
      }
      collectTypedefsFromType(declaration->get_type(), typedefs, seen);
    }

    if (SgConstructorInitializer *ctor_init =
            isSgConstructorInitializer(node)) {
      collectTypedefsFromType(ctor_init->get_expression_type(), typedefs, seen);
    }

    if (SgExpression *expression = isSgExpression(node)) {
      if (expression->hasExplicitType())
        collectTypedefsFromType(expression->get_type(), typedefs, seen);
    }
  }
}

static bool isScopeVisibleFromScope(SgScopeStatement *decl_scope,
                                    SgScopeStatement *scope) {
  if (decl_scope == NULL || scope == NULL)
    return false;

  for (SgScopeStatement *current = scope; current != NULL;) {
    if (current == decl_scope)
      return true;

    if (current->get_parent() == NULL || isSgGlobal(current) != NULL)
      break;
    current = current->get_scope();
  }

  return false;
}

static bool isTypedefVisibleFromScope(SgTypedefDeclaration *typedef_decl,
                                      SgScopeStatement *scope) {
  if (typedef_decl == NULL || scope == NULL)
    return true;

  return isScopeVisibleFromScope(typedef_decl->get_scope(), scope);
}

static bool
isCopiedClassTypedefBaseVisibleFromScope(SgTypedefDeclaration *typedef_decl,
                                         SgScopeStatement *scope) {
  ROSE_ASSERT(typedef_decl != NULL);
  ROSE_ASSERT(typedef_decl->get_base_type() != NULL);
  ROSE_ASSERT(scope != NULL);

  SgType *root_type = typedef_decl->get_base_type()->stripType();
  ROSE_ASSERT(root_type != NULL);
  SgNamedType *named_type = isSgNamedType(root_type);
  if (named_type == NULL)
    return true;

  SgDeclarationStatement *base_decl = named_type->get_declaration();
  if (base_decl == NULL || base_decl->get_scope() == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[class-typedef-base-owner]: "
            "typedef=%s base-type=%p has no exact declaration scope\n",
            typedef_decl->get_name().getString().c_str(),
            static_cast<void *>(root_type));
    ROSE_ABORT();
  }
  return isScopeVisibleFromScope(base_decl->get_scope(), scope) &&
         Outliner::canBeWritten(typedef_decl->get_base_type());
}

static bool isExactCArrayParameterDecay(SgType *source_type,
                                        SgType *parameter_type) {
  SgArrayType *source_array = isSgArrayType(source_type);
  SgPointerType *parameter_pointer = isSgPointerType(parameter_type);
  return source_array != NULL && parameter_pointer != NULL &&
         source_array->get_base_type() == parameter_pointer->get_base_type();
}

// What a dependent name is a member of, if it has a qualifier
static SgNonrealDecl *qualifierOf(const SgNonrealDecl *name) {
  auto *scope = isSgDeclarationScope(name->get_scope());
  return isSgNonrealDecl(scope != nullptr
                             ? SageBuilder::getDeclarationScopeOwner(scope)
                             : nullptr);
}

static void collectTypes(SgType *type, std::set<SgType *> &types) {
  if (type == nullptr || !types.insert(type).second)
    return;
  for (SgType *inner : type->getInternalTypes())
    collectTypes(inner, types);
  if (auto *name = isSgNonrealType(type))
    if (SgNonrealDecl *qualifier =
            qualifierOf(isSgNonrealDecl(name->get_declaration())))
      collectTypes(qualifier->get_type(), types);
}

// The types in the region and those of the variables that it captures
static std::set<SgType *>
collectWrittenTypes(SgNode *region, const ASTtools::VarSymSet_t &symbols) {
  std::set<SgType *> types;
  for (SgNode *node : ASTtools::writtenNodes(region))
    for (const auto &member : node->returnDataMemberPointers())
      collectTypes(isSgType(member.first), types);
  for (const SgVariableSymbol *symbol : symbols) {
    collectTypes(symbol->get_declaration()->get_type(), types);
    collectTypes(
        Outliner::exactCapturedVariableSourceType(symbol->get_declaration()),
        types);
  }
  return types;
}

// Does an expression name a member or a local variable that the region doesn't
// declare?
static bool dependsOnFunction(SgExpression *expression,
                              const SgBasicBlock *region) {
  for (SgNode *node : NodeQuery::querySubTree(expression, V_SgExpression)) {
    if (isSgThisExp(node) != nullptr)
      return true;
    auto *reference = isSgVarRefExp(node);
    if (reference == nullptr)
      continue;
    SgInitializedName *name = reference->get_symbol()->get_declaration();
    SgScopeStatement *scope = name->get_scope();
    if (isSgGlobal(scope) == nullptr &&
        isSgNamespaceDefinitionStatement(scope) == nullptr &&
        !SageInterface::isAncestor(const_cast<SgBasicBlock *>(region), name))
      return true;
  }
  return false;
}

// The type that a parameter `auto x` gives its template
static bool isUnnamedParameter(SgType *type) {
  auto *parameter = isSgTemplateType(type);
  return parameter != nullptr && parameter->get_name().is_null();
}

static bool isUnnamed(SgDeclarationStatement *declaration) {
  if (auto *record = isSgClassDeclaration(declaration))
    return record->get_isUnNamed();
  auto *enumeration = isSgEnumDeclaration(declaration);
  return enumeration != nullptr && enumeration->get_isUnNamed();
}

// Whether a name, such as `std::set<T, decltype(compare)>`, has an argument
// that leads to a type without a name.  Only the source can name such a type.
// `done` are the declarations that were looked at before.
static bool dependsOnUnnamedType(SgDeclarationStatement *declaration,
                                 std::set<SgDeclarationStatement *> &done) {
  while (declaration != nullptr && done.insert(declaration).second) {
    for (SgTemplateArgument *argument :
         ASTtools::allTemplateArguments(declaration))
      if (argument->get_type() != nullptr &&
          ASTtools::namesDeclaration(
              argument->get_type(), [&done](SgDeclarationStatement *part) {
                return isUnnamed(part) || dependsOnUnnamedType(part, done);
              }))
        return true;
    auto *owner = isSgClassDefinition(declaration->get_scope());
    declaration = owner != nullptr ? owner->get_declaration() : nullptr;
  }
  return false;
}

static bool dependsOnUnnamedType(SgDeclarationStatement *declaration) {
  std::set<SgDeclarationStatement *> done;
  return dependsOnUnnamedType(declaration, done);
}

bool Outliner::canBeWritten(SgType *type) {
  std::set<SgType *> parts, named;
  collectTypes(type, parts);
  // typedef struct { int a; } S;
  for (SgType *part : parts)
    if (auto *alias = isSgTypedefType(part))
      named.insert(alias->get_base_type());
  std::set<SgDeclarationStatement *> done;
  return std::none_of(parts.begin(), parts.end(), [&](SgType *part) {
    if (named.count(part) != 0)
      return false;
    if (auto *name = isSgNamedType(part)) {
      SgDeclarationStatement *declaration = name->get_declaration();
      if (auto *use = isSgNonrealDecl(declaration))
        declaration = use->get_templateDeclaration();
      return isUnnamed(declaration) || dependsOnUnnamedType(declaration, done);
    }
    return isSgAutoType(part) != nullptr ||
           isSgTypeDependent(part) != nullptr || isUnnamedParameter(part);
  });
}

// The variable or member that an expression consists of
static SgInitializedName *namedVariable(SgExpression *expression) {
  if (isSgDotExp(expression) != nullptr || isSgArrowExp(expression) != nullptr)
    expression = isSgBinaryOp(expression)->get_rhs_operand();
  auto *reference = isSgVarRefExp(expression);
  return reference != nullptr ? reference->get_symbol()->get_declaration()
                              : nullptr;
}

// The number of elements that an initializer gives an array.  Null if only
// instances of a template know it.
static SgExpression *countElements(SgExpression *value) {
  if (auto *assignment = isSgAssignInitializer(value))
    value = assignment->get_operand();
  if (auto *array = isSgArrayType(value->get_type());
      array != nullptr && array->get_index() != nullptr)
    return copyExpression(array->get_index());
  auto *list = isSgAggregateInitializer(value);
  if (list == nullptr)
    return nullptr;
  const SgExpressionPtrList &elements =
      list->get_initializers()->get_expressions();
  if (std::any_of(elements.begin(), elements.end(),
                  [](const SgExpression *element) {
                    return isSgPackExpansionExpr(element) != nullptr ||
                           isSgDesignatedInitializer(element) != nullptr;
                  }))
    return nullptr;
  return buildUnsignedLongVal(elements.size());
}

// The type of a variable with the number of elements that an initializer has
static SgType *completeType(SgInitializedName *variable, SgType *type) {
  if (SageInterface::isReferenceType(type))
    return type;
  auto *array = isSgArrayType(Rose::AST::unspelledType(type));
  if (array != nullptr && array->get_index() == nullptr &&
      variable->get_initializer() != nullptr) {
    SgExpression *count = countElements(variable->get_initializer());
    if (count == nullptr)
      return nullptr;
    type = buildArrayType(SageInterface::isConstType(type)
                              ? SageInterface::addConst(array->get_base_type())
                              : array->get_base_type(),
                          count);
  }
  return type;
}

// The type that `decltype(x)` or `typeof(x)` means, or null if there is only
// this way to write it.
static SgType *typeOfExpression(SgType *type) {
  if (auto *deduced = isSgTypeOfType(type)) {
    SgType *result = deduced->get_base_type();
    if (SgInitializedName *variable =
            namedVariable(deduced->get_base_expression())) {
      // The T of `T &&x` can be a reference itself.
      if (Outliner::isForwardingReference(variable->get_type()))
        return nullptr;
      result = completeType(variable, result);
    }
    if (result != nullptr)
      result = Rose::AST::referencedType(result);
    return result != nullptr && Outliner::canBeWritten(result) ? result
                                                               : nullptr;
  }
  auto *deduced = isSgDeclType(type);
  SgExpression *expression = deduced->get_base_expression();
  SgType *result = deduced->get_base_type();
  // The type of a variable or member is known in a template, too.
  if (SgInitializedName *variable =
          !expression->get_need_paren() ? namedVariable(expression) : nullptr) {
    result = completeType(variable, result);
    return result != nullptr && Outliner::canBeWritten(result) ? result
                                                               : nullptr;
  }
  // Only instances know the result of an expression that depends on a template.
  std::set<SgType *> parts;
  collectTypes(result, parts);
  const bool is_dependent =
      std::any_of(parts.begin(), parts.end(), [](const SgType *part) {
        return isSgTemplateType(part) != nullptr ||
               isSgNonrealType(part) != nullptr ||
               isSgDeclType(part) != nullptr;
      });
  return !is_dependent && Outliner::canBeWritten(result) ? result : nullptr;
}

// The expression x of `decltype(x)` and `typeof(x)`
static SgExpression *deducedExpression(SgType *type) {
  if (auto *deduced = isSgDeclType(type))
    return deduced->get_base_expression();
  auto *deduced = isSgTypeOfType(type);
  return deduced != nullptr ? deduced->get_base_expression() : nullptr;
}

// Does a type depend on a variable of the function around the region, with no
// other way to write it?
static bool isBoundToFunction(SgType *type, const SgBasicBlock *region) {
  SgExpression *expression = deducedExpression(type);
  return expression != nullptr && dependsOnFunction(expression, region) &&
         typeOfExpression(type) == nullptr;
}

static std::string unusedParameterName(size_t number,
                                       const SgTemplateParameterPtrList &used) {
  const std::string base =
      "__rex_outlined_local_type_" + std::to_string(number);
  std::string name = base;
  for (size_t suffix = 1;
       std::any_of(used.begin(), used.end(),
                   [&](const SgTemplateParameter *parameter) {
                     return ASTtools::templateParameterName(parameter) == name;
                   });
       ++suffix)
    name = base + "_" + std::to_string(suffix);
  return name;
}

namespace {
// A member or an enumerator that the source names without an object
struct MemberName {
  SgName name;
  // The class, or the enumeration of a scoped enumerator
  SgDeclarationStatement *owner = nullptr;
};
} // namespace

static MemberName findMemberName(SgNode *node) {
  MemberName result;
  if (isSgDotExp(node->get_parent()) || isSgArrowExp(node->get_parent()))
    return result;
  SgScopeStatement *scope = nullptr;
  if (auto *enumerator = isSgEnumVal(node)) {
    result.name = enumerator->get_name();
    if (enumerator->get_declaration()->get_isScopedEnum())
      result.owner = enumerator->get_declaration();
    else
      scope = enumerator->get_declaration()->get_scope();
  } else if (auto *reference = isSgVarRefExp(node)) {
    SgInitializedName *variable = reference->get_symbol()->get_declaration();
    result.name = variable->get_name();
    if (isSgAddressOfOp(node->get_parent()) || variable->get_declaration()
                                                   ->get_declarationModifier()
                                                   .get_storageModifier()
                                                   .isStatic())
      scope = variable->get_scope();
  } else {
    SgFunctionSymbol *function = nullptr;
    if (auto *reference = isSgFunctionRefExp(node))
      function = reference->get_symbol();
    else if (auto *reference = isSgMemberFunctionRefExp(node))
      function = reference->get_symbol();
    else if (auto *reference = isSgTemplateMemberFunctionRefExp(node))
      function = reference->get_symbol();
    if (function != nullptr) {
      result.name = function->get_name();
      scope = function->get_declaration()->get_scope();
    }
  }
  if (auto *record = isSgClassDefinition(scope))
    result.owner = record->get_declaration();
  return result;
}

static bool isPartOfType(SgNode *node) {
  // The arguments of a function template belong to its name.
  while (isSgExpression(node) ||
         (isSgTemplateArgument(node) && isSgExpression(node->get_parent())))
    node = node->get_parent();
  return isSgType(node) != nullptr || isSgTemplateArgument(node) != nullptr;
}

// The class or enumeration that a member or an enumerator belongs to
static SgType *typeOfOwner(SgNode *node) {
  SgDeclarationStatement *owner = nullptr;
  if (auto *enumerator = isSgEnumVal(node)) {
    owner = enumerator->get_declaration();
  } else if (auto *name = isSgNonrealRefExp(node)) {
    auto *scope = isSgDeclarationScope(
        name->get_symbol()->get_declaration()->get_scope());
    auto *qualifier = isSgNonrealDecl(
        scope != nullptr ? SageBuilder::getDeclarationScopeOwner(scope)
                         : nullptr);
    if (qualifier != nullptr)
      owner = qualifier->get_templateDeclaration();
  } else {
    owner = findMemberName(node).owner;
  }
  if (auto *record = isSgClassDeclaration(owner))
    return record->get_type();
  auto *enumeration = isSgEnumDeclaration(owner);
  return enumeration != nullptr ? enumeration->get_type() : nullptr;
}

// Is this a class or an enumeration of the function around the region?
static bool isDeclaredAround(SgType *type, SgBasicBlock *region) {
  if (!isSgClassType(type) && !isSgEnumType(type))
    return false;
  return ASTtools::functionOwningHiddenNamedType(type) != nullptr &&
         !SageInterface::isAncestor(region,
                                    isSgNamedType(type)->get_declaration());
}

// Does a type name such a class or enumeration in a bound or an argument, like
// `T[count]` or `vector<Local>`?  `done` are the types that were looked at
// before, as `T` and `pair<T, T>` in `pair<T, pair<T, T>>`.
static bool namesTypeAround(SgType *type, SgBasicBlock *region,
                            std::set<SgType *> &done) {
  if (!done.insert(type).second)
    return false;
  auto is_or_names = [region, &done](SgType *used) {
    const auto parts = used->getInternalTypes();
    return std::any_of(parts.begin(), parts.end(), [&](SgType *part) {
      return isDeclaredAround(part, region) ||
             namesTypeAround(part, region, done);
    });
  };
  for (SgExpression *expression : ASTtools::expressionsOf(type)) {
    const std::vector<SgNode *> nodes = ASTtools::writtenNodes(expression);
    // Around the region, its variables aren't known.
    if (std::any_of(nodes.begin(), nodes.end(), [region](SgNode *node) {
          auto *use = isSgVarRefExp(node);
          return use != nullptr &&
                 SageInterface::isAncestor(
                     region, use->get_symbol()->get_declaration());
        }))
      continue;
    for (SgNode *node : nodes) {
      SgType *owner = typeOfOwner(node);
      if (owner != nullptr && is_or_names(owner))
        return true;
      for (const auto &member : node->returnDataMemberPointers())
        if (auto *used = isSgType(member.first);
            used != nullptr && used != node->get_parent() && is_or_names(used))
          return true;
    }
  }
  for (SgTemplateArgument *argument : ASTtools::templateArgumentsOf(type))
    if (argument->get_type() != nullptr && is_or_names(argument->get_type()))
      return true;
  SgType *owner = ASTtools::classAround(type);
  return owner != nullptr && is_or_names(owner);
}

static bool namesTypeAround(SgType *type, SgBasicBlock *region) {
  std::set<SgType *> done;
  return namesTypeAround(type, region, done);
}

// The type that a name stands for, if it doesn't depend on a parameter
static SgType *namedType(SgType *type) {
  auto *name = isSgNonrealType(type);
  SgDeclarationStatement *target =
      name != nullptr
          ? isSgNonrealDecl(name->get_declaration())->get_templateDeclaration()
          : nullptr;
  if (isSgTemplateClassDeclaration(target) != nullptr ||
      isSgTemplateTypedefDeclaration(target) != nullptr)
    return type;
  if (auto *record = isSgClassDeclaration(target))
    return record->get_type();
  if (auto *alias = isSgTypedefDeclaration(target))
    return alias->get_type();
  if (auto *enumeration = isSgEnumDeclaration(target))
    return enumeration->get_type();
  return type;
}

// Does a type name something that the region declares?
static bool namesTypeInside(SgType *type, SgBasicBlock *region) {
  return ASTtools::namesDeclaration(
      type, [region](SgDeclarationStatement *declaration) {
        return SageInterface::isAncestor(region, declaration);
      });
}

// The names of templates that a class or a lambda of the region uses move away
// with it.  A call can only write the value of a bound that has such a name.
//   struct { int a[count<Local>]; }  ->  outlined<int[8]>()
static void evaluateArrayBounds(SgType *type, SgBasicBlock *region,
                                SgCopyHelp &type_bindings) {
  auto *array = isSgArrayType(type);
  if (array == nullptr || type_bindings.get_copiedNodeMap().count(array) != 0)
    return;
  bool is_replaced = false;
  for (SgType *part : array->get_base_type()->getInternalTypes()) {
    evaluateArrayBounds(part, region, type_bindings);
    is_replaced |= type_bindings.get_copiedNodeMap().count(part) != 0;
  }
  SgExpression *bound = array->get_index();
  auto *value = isSgValueExp(bound);
  if (value != nullptr && value->get_originalExpressionTree() != nullptr) {
    const std::vector<SgNode *> nodes =
        ASTtools::writtenNodes(value->get_originalExpressionTree());
    if (std::any_of(nodes.begin(), nodes.end(), [region](SgNode *node) {
          auto *name = isSgNonrealRefExp(node);
          return name != nullptr &&
                 SageInterface::isAncestor(
                     region, name->get_symbol()->get_declaration());
        })) {
      bound = SageBuilder::buildUnsignedLongVal(
          SageInterface::getIntegerConstantValue(value));
      is_replaced = true;
    }
  }
  if (is_replaced)
    type_bindings.insertCopiedNodePair(
        array, SageBuilder::buildArrayType(
                   SageInterface::materializeTypeWithCopyMap(
                       array->get_base_type(), type_bindings),
                   bound != array->get_index() || bound == nullptr
                       ? bound
                       : copyExpression(bound)));
}

Outliner::OutlinedLocalTypeTemplatePlan
Outliner::planTypeParameters(SgBasicBlock *region,
                             const ASTtools::VarSymSet_t &symbols,
                             const ASTtools::VarSymSet_t *by_address) {
  forgetWrittenNames(region);
  OutlinedLocalTypeTemplatePlan plan;
  if (!SageInterface::is_Cxx_language())
    return plan;
  SgFunctionDeclaration *function = getEnclosingFunctionDeclaration(region);
  const SgTemplateParameterPtrList outer = outlinedTemplateParameters(function);
  // Packs are the last parameters.
  const size_t first = std::find_if(outer.begin(), outer.end(),
                                    [](const SgTemplateParameter *parameter) {
                                      return parameter->get_is_parameter_pack();
                                    }) -
                       outer.begin();
  auto add =
      [&](SgType *argument,
          SgFunctionDeclaration *owner) -> OutlinedLocalTypeTemplateEntry & {
    const SgName name = unusedParameterName(plan.entries.size(), outer);
    OutlinedLocalTypeTemplateEntry entry;
    entry.argument = argument;
    entry.owning_function = owner;
    entry.parameter = SageBuilder::buildTemplateParameter(
        SgTemplateParameter::type_parameter,
        SageBuilder::buildTemplateType(name), name, nullptr,
        SgTemplateParameter::keyword_typename);
    entry.template_parameter_index = first + plan.entries.size();
    plan.entries.push_back(entry);
    return plan.entries.back();
  };

  auto entry_of =
      [&](SgType *argument,
          SgFunctionDeclaration *owner) -> OutlinedLocalTypeTemplateEntry & {
    const auto known = std::find_if(
        plan.entries.begin(), plan.entries.end(), [&](const auto &entry) {
          return namedType(entry.argument) == namedType(argument);
        });
    return known != plan.entries.end() ? *known : add(argument, owner);
  };

  std::set<SgType *> known;
  // Gives a type that names one of the function around a parameter.
  auto add_type = [&](SgType *type) {
    if (namesTypeInside(type, region))
      return;
    SgType *instance = namedType(type);
    // Only the source can name an instance for a type without a name.
    SgType *argument = canBeWritten(instance) ? instance : type;
    if (argument == instance && !canBeWritten(instance))
      return;
    OutlinedLocalTypeTemplateEntry &entry = entry_of(argument, function);
    for (SgType *part : {type, instance})
      if (std::find(entry.types.begin(), entry.types.end(), part) ==
          entry.types.end()) {
        entry.types.push_back(part);
        known.insert(part);
      }
  };

  std::map<const SgInitializedName *, size_t> typeof_entries;
  for (const SgVariableSymbol *symbol : symbols) {
    SgInitializedName *variable = symbol->get_declaration();
    SgType *type = variable->get_type();
    SgFunctionDeclaration *owner =
        ASTtools::functionOwningHiddenNamedType(type);
    if (owner != nullptr &&
        !ASTtools::isLexicallyWithinFunction(function, owner)) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[local-type-owner]: the type of %s is not "
              "visible in the source of the outlined function\n",
              variable->get_name().str());
      ROSE_ABORT();
    }
    const auto parts = type->getInternalTypes();
    const bool has_name =
        std::none_of(parts.begin(), parts.end(), [&](SgType *part) {
          return isSgAutoType(part) != nullptr || isUnnamedParameter(part) ||
                 isBoundToFunction(part, region);
        });
    const bool is_copied = by_address != nullptr &&
                           by_address->count(symbol) == 0 &&
                           !isCapturePointer(variable);
    if (has_name && owner == nullptr &&
        std::none_of(
            parts.begin(), parts.end(),
            [region](SgType *part) { return namesTypeAround(part, region); }) &&
        !(is_copied && (ASTtools::namesUndeclaredInFront(type, region) ||
                        classWithHiddenType(type) != nullptr ||
                        isForwardingReference(type)))) {
      // `box<sizeof(Local)>` names a type of the function only in the source.
      if (SgType *written = exactCapturedVariableSourceType(variable))
        for (SgType *part : written->getInternalTypes())
          if (namesTypeAround(part, region))
            add_type(part);
      continue;
    }
    // Only `typeof(x)` is the type of what x refers to in every instance.
    if (has_name && canBeWritten(type) &&
        !(is_copied && isForwardingReference(type))) {
      // The copy of what a reference stands for is an object.
      entry_of(is_copied ? captureValueType(type) : type,
               owner != nullptr ? owner : function)
          .variables.insert(variable);
      continue;
    }
    auto *use = buildVarRefExp(const_cast<SgVariableSymbol *>(symbol));
    OutlinedLocalTypeTemplateEntry &entry =
        add(SageBuilder::buildTypeOfType(use, nullptr, false), function);
    entry.variables.insert(variable);
    typeof_entries[variable] = entry.template_parameter_index - first;
  }

  for (SgNode *node : ASTtools::writtenNodes(region)) {
    if (SgType *type = typeOfOwner(node);
        type != nullptr && !isPartOfType(node) &&
        (isDeclaredAround(type, region) ||
         (namesTypeAround(type, region) && !namesTypeInside(type, region) &&
          canBeWritten(type))) &&
        known.insert(type).second) {
      // An enumeration without a name is the type of its enumerators.
      auto *enumerator = isSgEnumVal(node);
      (canBeWritten(type) || enumerator == nullptr
           ? entry_of(type, function)
           : add(SageBuilder::buildTypeOfType(copyExpression(enumerator),
                                              nullptr, false),
                 function))
          .types.push_back(type);
    }
    // The type of a name isn't one that the source writes.
    if (isSgNonrealDecl(node))
      continue;
    for (const auto &member : node->returnDataMemberPointers()) {
      auto *type = isSgType(member.first);
      if (type == nullptr)
        continue;
      for (SgType *part : type->getInternalTypes()) {
        const bool is_around = isDeclaredAround(part, region);
        // The enumerators can stand for a type without a name.
        if ((is_around && !canBeWritten(part)) || !known.insert(part).second)
          continue;
        if (is_around || namesTypeAround(part, region)) {
          add_type(part);
          continue;
        }
        if (!isBoundToFunction(part, region))
          continue;
        // Private copies of a variable have the type `typeof(x)`, too.
        auto *use = isSgTypeOfType(part) != nullptr
                        ? isSgVarRefExp(deducedExpression(part))
                        : nullptr;
        SgInitializedName *variable =
            use != nullptr ? use->get_symbol()->get_declaration() : nullptr;
        const auto entry = typeof_entries.find(variable);
        if (entry != typeof_entries.end()) {
          plan.entries[entry->second].types.push_back(part);
          continue;
        }
        if (variable != nullptr)
          typeof_entries[variable] = plan.entries.size();
        add(part, function).types.push_back(part);
      }
    }
  }
  SgTreeCopy evaluated;
  for (OutlinedLocalTypeTemplateEntry &entry : plan.entries) {
    for (SgType *part : entry.argument->getInternalTypes())
      evaluateArrayBounds(part, region, evaluated);
    entry.argument =
        SageInterface::materializeTypeWithCopyMap(entry.argument, evaluated);
  }
  return plan;
}

using DeducedTypes = std::vector<std::pair<SgType *, SgType *>>;

// The deduced types among these with their results.  Those that a result needs
// come before it.  With a region, only those are of interest that don't mean
// the same in the outlined function: x can be a reference or a pointer to the
// variable there, and neither `this` nor the names of members are known.
static void collectDeducedTypes(const std::set<SgType *> &types,
                                const SgBasicBlock *region,
                                std::set<SgType *> &known,
                                DeducedTypes &results) {
  for (SgType *type : types) {
    if (!known.insert(type).second)
      continue;
    SgExpression *expression = deducedExpression(type);
    if (expression == nullptr ||
        (region != nullptr && !dependsOnFunction(expression, region)))
      continue;
    if (SgType *result = typeOfExpression(type)) {
      std::set<SgType *> parts;
      collectTypes(result, parts);
      collectDeducedTypes(parts, region, known, results);
      results.emplace_back(type, result);
    }
  }
}

static DeducedTypes collectDeducedTypes(SgBasicBlock *region,
                                        const ASTtools::VarSymSet_t &symbols) {
  std::set<SgType *> known;
  DeducedTypes results;
  collectDeducedTypes(collectWrittenTypes(region, symbols), region, known,
                      results);
  return results;
}

// Declarations of the same template have their own parameters.
static SgTemplateParameter *canonicalParameter(SgTemplateParameter *parameter) {
  SgTemplateParameter *canonical = parameter->get_canonicalNonTypeParameter();
  return canonical != nullptr ? canonical : parameter;
}

// The parameter that replaces the one that a value names, or null
static SgTemplateParameter *boundParameter(SgNode *node,
                                           const SgCopyHelp &type_bindings) {
  auto *value = isSgTemplateParameterVal(node);
  if (value == nullptr)
    return nullptr;
  const auto &bound = type_bindings.get_copiedNodeMap();
  const auto found =
      bound.find(canonicalParameter(value->get_template_parameter()));
  return found != bound.end() ? isSgTemplateParameter(found->second) : nullptr;
}

static bool namesBoundParameter(SgExpression *expression,
                                const SgCopyHelp &type_bindings) {
  const std::vector<SgNode *> nodes = ASTtools::writtenNodes(expression);
  return std::any_of(nodes.begin(), nodes.end(), [&](SgNode *node) {
    return boundParameter(node, type_bindings) != nullptr;
  });
}

static void bindParameters(SgExpression *expression,
                           const SgCopyHelp &type_bindings) {
  for (SgNode *node : ASTtools::writtenNodes(expression))
    if (SgTemplateParameter *parameter = boundParameter(node, type_bindings))
      isSgTemplateParameterVal(node)->set_template_parameter(parameter);
}

// The bound of an array is a part of its type. Outside of the namespace or
// class that declares them, its names need qualifiers.
//   int values[size];  ->  int (&values)[n::size] = ...
static void copyArrayBounds(SgType *type, SgCopyHelp &type_bindings) {
  auto *array = isSgArrayType(type);
  if (array == nullptr || array->get_index() == nullptr ||
      type_bindings.get_copiedNodeMap().count(array) != 0 ||
      (!namesBoundParameter(array->get_index(), type_bindings) &&
       !ASTtools::namesDeclaration(
           array, [](SgDeclarationStatement *declaration) {
             return isSgNamespaceDefinitionStatement(
                        declaration->get_scope()) ||
                    isSgClassDefinition(declaration->get_scope());
           })))
    return;
  for (SgType *part : array->get_base_type()->getInternalTypes())
    copyArrayBounds(part, type_bindings);
  SgExpression *bound = copyExpression(array->get_index());
  Outliner::forgetWrittenNames(bound);
  bindParameters(bound, type_bindings);
  // Clang can't read `T (&values)[Pair<T, U>::size]` without parentheses.
  SgExpression *written = bound->get_originalExpressionTree();
  (written != nullptr ? written : bound)->set_need_paren(true);
  SgArrayType *copy = buildArrayType(SageInterface::materializeTypeWithCopyMap(
                                         array->get_base_type(), type_bindings),
                                     bound);
  copy->set_is_variable_length_array(array->get_is_variable_length_array());
  type_bindings.insertCopiedNodePair(array, copy);
}

using Outliner::bindType;

void Outliner::bindType(SgType *type, SgType *result,
                        SgCopyHelp &type_bindings) {
  type_bindings.insertCopiedNodePair(type, result);
  // The result isn't a copy of the type.  Several can share it.
  if (type_bindings.get_copiedNodeMap().count(result) == 0)
    type_bindings.insertCopiedNodePair(result, result);
}

static void bindDeducedTypes(const DeducedTypes &types,
                             SgCopyHelp &type_bindings) {
  for (const auto &[type, result] : types) {
    if (type_bindings.get_copiedNodeMap().count(type) != 0)
      continue;
    std::set<SgType *> parts;
    collectTypes(result, parts);
    for (SgType *part : parts)
      copyArrayBounds(part, type_bindings);
    bindType(type,
             SageInterface::materializeTypeWithCopyMap(result, type_bindings),
             type_bindings);
  }
}

static void prepareLocalTypedefAliases(SgFunctionDeclaration *func,
                                       SgBasicBlock *source_body,
                                       const ASTtools::VarSymSet_t &symbols,
                                       SgCopyHelp &type_bindings) {
  ROSE_ASSERT(func != NULL);
  ROSE_ASSERT(func->get_type() != NULL);
  ROSE_ASSERT(func->get_definition() != NULL);
  SgBasicBlock *func_body = func->get_definition()->get_body();
  ROSE_ASSERT(func_body != NULL);
  ROSE_ASSERT(source_body != nullptr && func_body->get_statements().empty());

  std::vector<SgTypedefDeclaration *> typedefs;
  std::set<SgTypedefDeclaration *> seen;
  collectTypedefsFromType(func->get_type()->get_return_type(), typedefs, seen);
  SgFunctionParameterList *parameters = func->get_parameterList();
  ROSE_ASSERT(parameters != NULL);
  for (SgInitializedName *parameter : parameters->get_args()) {
    if (parameter == NULL || parameter->get_type() == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[local-typedef-source]: function=%s "
              "has an untyped parameter\n",
              func->get_name().str());
      ROSE_ABORT();
    }
    collectTypedefsFromType(parameter->get_type(), typedefs, seen);
  }
  collectExplicitTypeReferences(source_body, typedefs, seen);
  for (const SgVariableSymbol *symbol : symbols) {
    ROSE_ASSERT(symbol != nullptr && symbol->get_declaration() != nullptr);
    collectTypedefsFromType(symbol->get_declaration()->get_type(), typedefs,
                            seen);
  }
  for (const auto &[type, result] : collectDeducedTypes(source_body, symbols))
    collectTypedefsFromType(result, typedefs, seen);

  for (SgTypedefDeclaration *typedef_decl : typedefs) {
    ROSE_ASSERT(typedef_decl != nullptr &&
                typedef_decl->get_base_type() != nullptr);
    if (SageInterface::isAncestor(source_body, typedef_decl)) {
      type_bindings.insertCopiedNodePair(typedef_decl, typedef_decl);
      type_bindings.insertCopiedNodePair(typedef_decl->get_type(),
                                         typedef_decl->get_type());
      continue;
    }
    if (isTypedefVisibleFromScope(typedef_decl, func_body))
      continue;
    // The members of a class template have a dependent name.
    SgScopeStatement *owner = typedef_decl->get_scope();
    while (isSgClassDefinition(owner) &&
           !isSgTemplateClassDeclaration(
               isSgClassDefinition(owner)->get_declaration()))
      owner = isSgClassDefinition(owner)->get_declaration()->get_scope();
    if (isSgClassDefinition(owner))
      continue;

    const bool function_owned = SageInterface::getEnclosingFunctionDeclaration(
                                    typedef_decl, true) != NULL;
    const bool class_owned =
        isSgClassDefinition(typedef_decl->get_scope()) != NULL;

    // Local dependencies need declarations in the destination. Class aliases
    // can be reproduced only when their base is visible there.
    if (!function_owned &&
        (!class_owned ||
         !isCopiedClassTypedefBaseVisibleFromScope(typedef_decl, func_body)))
      continue;

    const std::string original_name = typedef_decl->get_name().getString();
    ROSE_ASSERT(!original_name.empty());
    std::string name = original_name;
    for (size_t suffix = 0; func_body->lookup_symbol(name) != nullptr ||
                            source_body->lookup_symbol(name) != nullptr;
         ++suffix)
      name = original_name + "_rex_" + std::to_string(suffix);
    std::set<SgType *> parts, known;
    collectTypes(typedef_decl->get_base_type(), parts);
    DeducedTypes deduced;
    collectDeducedTypes(parts, source_body, known, deduced);
    bindDeducedTypes(deduced, type_bindings);
    for (SgType *part : parts) {
      copyArrayBounds(part, type_bindings);
      // A name has the same parameter as what it stands for.
      const auto &bound = type_bindings.get_copiedNodeMap();
      if (const auto found = bound.find(namedType(part));
          found != bound.end() && bound.count(part) == 0)
        bindType(part, isSgType(found->second), type_bindings);
    }
    SgTypedefDeclaration *alias = SageBuilder::buildTypedefDeclaration(
        SageBuilder::typedef_declaration_ownership::sourceLexical(),
        typedef_decl->get_typedef_type(), name,
        SageInterface::materializeTypeWithCopyMap(typedef_decl->get_base_type(),
                                                  type_bindings),
        func_body);
    if (alias == NULL || alias->get_file_info() == NULL ||
        !alias->get_file_info()->isOutputInCodeGeneration()) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[local-typedef-owner]: alias=%p name=%s "
              "was not constructed as generated source output\n",
              static_cast<void *>(alias), name.c_str());
      ROSE_ABORT();
    }
    ROSE_ASSERT(alias->get_parent() == func_body);
    type_bindings.insertCopiedNodePair(typedef_decl, alias);
    type_bindings.insertCopiedNodePair(typedef_decl->get_type(),
                                       alias->get_type());
  }
}

// The name of a function or variable with written template arguments gets the
// qualifier from the global scope on. Name qualification finds it by the number
// of scopes.
static void writeQualifier(SgNonrealRefExp *name) {
  SgDeclarationStatement *declaration =
      name->get_resolved_function_declaration();
  if (declaration == nullptr)
    declaration = name->get_resolved_variable_declaration();
  if (declaration == nullptr || name->get_explicit_global_qualification() ||
      dependsOnUnnamedType(declaration))
    return;
  if (auto *function = isSgFunctionDeclaration(declaration))
    if (SageInterface::isHiddenFriend(function))
      return;
  int length = 1;
  for (SgScopeStatement *scope = declaration->get_scope();
       isSgGlobal(scope) == nullptr; scope = scope->get_scope())
    ++length;
  name->set_explicit_name_qualification_tokens(SgStringList());
  name->set_explicit_name_qualification_length(length);
}

static void forgetParameterNames(SgFunctionType *function) {
  for (SgFunctionTypeArgument *argument :
       function->get_argument_list()->get_argument_qualification_use_sites()) {
    argument->set_source_type_qualification_present(false);
    argument->set_source_type_global_qualification(false);
    argument->get_source_type_qualification_tokens().clear();
  }
}

// The function types of a declaration that is built from the types of a
// variable elsewhere
static void nameFunctionTypes(SgVariableDeclaration *declaration) {
  std::set<SgType *> types;
  for (SgNode *node : ASTtools::writtenNodes(declaration)) {
    for (const auto &member : node->returnDataMemberPointers())
      collectTypes(isSgType(member.first), types);
  }
  for (SgType *type : types)
    if (auto *function = isSgFunctionType(type))
      forgetParameterNames(function);
}

//! Returns 'true' if the base type is a primitive type.
static bool isBaseTypePrimitive(const SgType *type) {
  if (!type)
    return false;
  // A pointer to a member names a class, also if the member is an int.  The
  // expression of a deduced type can name anything.  The bound of an array can
  // name template parameters, which have other names in other declarations.
  std::set<SgType *> types;
  collectTypes(const_cast<SgType *>(type), types);
  for (SgType *part : types) {
    auto *array = isSgArrayType(part);
    SgExpression *bound = array != nullptr ? array->get_index() : nullptr;
    if (isSgPointerMemberType(part) != nullptr ||
        isSgDeclType(part) != nullptr || isSgTypeOfType(part) != nullptr ||
        (bound != nullptr &&
         !NodeQuery::querySubTree(bound, V_SgTemplateParameterVal).empty()))
      return false;
  }
  const SgType *base_type = type->findBaseType();
  if (base_type)
    switch (base_type->variantT()) {
    case V_SgTypeBool:
    case V_SgTypeChar:
    case V_SgTypeDouble:
    case V_SgTypeFloat:
    case V_SgTypeInt:
    case V_SgTypeLong:
    case V_SgTypeLongDouble:
    case V_SgTypeLongLong:
    case V_SgTypeShort:
    case V_SgTypeSignedChar:
    case V_SgTypeSignedInt:
    case V_SgTypeSignedLong:
    case V_SgTypeSignedShort:
    case V_SgTypeUnsignedChar:
    case V_SgTypeUnsignedInt:
    case V_SgTypeUnsignedLong:
    case V_SgTypeUnsignedShort:
    case V_SgTypeVoid:
    case V_SgTypeWchar:
      return true;
    default:
      break;
    }
  return false;
}

//! Stores the semantic parameter identity and its optional exact source type.
struct OutlinedFuncParam_t {
  string name;
  SgType *semantic_type = NULL;
  SgType *source_type = NULL;
};

// A parameter that is written as an array or a function is a pointer to the
// element or the function.
static SgType *adjustedParameterType(SgType *written) {
  bool is_const = false, is_volatile = false;
  for (SgType *type = written; type != nullptr;) {
    if (auto *alias = isSgTypedefType(type)) {
      type = alias->get_base_type();
    } else if (auto *modifier = isSgModifierType(type)) {
      const SgConstVolatileModifier &qualifiers =
          modifier->get_typeModifier().get_constVolatileModifier();
      is_const |= qualifiers.isConst();
      is_volatile |= qualifiers.isVolatile();
      type = modifier->get_base_type();
    } else if (auto *array = isSgArrayType(type)) {
      // The qualifiers of an array belong to its elements.
      SgType *element = array->get_base_type();
      if (is_const)
        element = SageBuilder::buildConstType(element);
      if (is_volatile)
        element = SageBuilder::buildVolatileType(element);
      return SageBuilder::buildPointerType(element);
    } else if (isSgFunctionType(type)) {
      return SageBuilder::buildPointerType(type);
    } else {
      break;
    }
  }
  return written;
}

static bool isExactAdjustedParameterTypePair(SgType *semanticType,
                                             SgType *sourceType) {
  if (semanticType == NULL || sourceType == NULL)
    return false;
  return SageInterface::cxxSourceTypeMatchesSemanticType(sourceType,
                                                         semanticType) ||
         SageInterface::cxxSourceTypeMatchesSemanticType(
             adjustedParameterType(sourceType), semanticType);
}

static SgType *writtenType(const SgInitializedName *initializedName) {
  ROSE_ASSERT(initializedName != NULL);
  SgType *semanticType = initializedName->get_type();
  ROSE_ASSERT(semanticType != NULL);
  SgType *sourceType = initializedName->get_cxx_source_type();
  // The type of `int values[] = {1, 2};` is only complete with its initializer.
  if (sourceType != NULL &&
      SageInterface::isCompletedByDeclaration(sourceType, semanticType))
    return NULL;
  if (sourceType != NULL && (sourceType == semanticType ||
                             !SageInterface::cxxSourceTypeMatchesSemanticType(
                                 sourceType, semanticType))) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[parameter-source-type]: parameter=%s "
            "has a non-distinct or inequivalent direct source type\n",
            initializedName->get_name().getString().c_str());
    ROSE_ABORT();
  }

  // The frontend publishes a declaration's exact written parameter type in a
  // separately owned syntax list when Clang adjusted the semantic parameter
  // type.  This is required in both C and C++: typedef identity can carry ABI
  // semantics (for example va_list), not merely preferred spelling.
  SgFunctionParameterList *semanticParameters =
      isSgFunctionParameterList(initializedName->get_parent());
  SgFunctionDeclaration *function =
      semanticParameters != NULL
          ? isSgFunctionDeclaration(semanticParameters->get_parent())
          : NULL;
  SgFunctionParameterList *syntaxParameters =
      function != NULL ? function->get_parameterList_syntax() : NULL;
  if (function == NULL || function->get_parameterList() != semanticParameters ||
      syntaxParameters == NULL || syntaxParameters == semanticParameters) {
    return sourceType;
  }

  const SgInitializedNamePtrList &semanticArgs = semanticParameters->get_args();
  const SgInitializedNamePtrList &syntaxArgs = syntaxParameters->get_args();
  const auto semanticPosition =
      std::find(semanticArgs.begin(), semanticArgs.end(), initializedName);
  const size_t index = semanticPosition != semanticArgs.end()
                           ? static_cast<size_t>(std::distance(
                                 semanticArgs.begin(), semanticPosition))
                           : semanticArgs.size();
  SgInitializedName *syntaxName =
      index < syntaxArgs.size() ? syntaxArgs[index] : NULL;
  SgType *syntaxType = syntaxName != NULL ? syntaxName->get_type() : NULL;
  if (semanticPosition == semanticArgs.end() ||
      semanticArgs.size() != syntaxArgs.size() || syntaxName == NULL ||
      syntaxName->get_parent() != syntaxParameters ||
      syntaxName->get_name() != initializedName->get_name() ||
      syntaxType == NULL ||
      !isExactAdjustedParameterTypePair(semanticType, syntaxType)) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[parameter-source-type]: "
            "function=%p name=%s semantic-list=%p syntax-list=%p "
            "index=%zu semantic-type=%p syntax-type=%p has no exact "
            "source parameter pairing\n",
            static_cast<void *>(function),
            function->get_name().getString().c_str(),
            static_cast<void *>(semanticParameters),
            static_cast<void *>(syntaxParameters), index,
            static_cast<void *>(semanticType), static_cast<void *>(syntaxType));
    ROSE_ABORT();
  }
  SgType *adjustedType = adjustedParameterType(syntaxType);
  // The name of an array or function type isn't the name of the pointer.
  if (adjustedType == semanticType ||
      (adjustedType != syntaxType && isSgArrayType(syntaxType) == nullptr &&
       isSgFunctionType(syntaxType) == nullptr))
    return sourceType;
  syntaxType = adjustedType;
  if (sourceType != NULL && sourceType != syntaxType) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[parameter-source-type]: "
            "parameter=%s has conflicting direct and function source types\n",
            initializedName->get_name().getString().c_str());
    ROSE_ABORT();
  }
  return syntaxType;
}

// Whether a type contains a written name of a class, as `Box` in `int Box::*`,
// that is only right where the source has it
static bool namesClassOfMember(SgType *type) {
  while (type != nullptr) {
    if (isSgPointerMemberType(type))
      return true;
    if (auto *pointer = isSgPointerType(type))
      type = pointer->get_base_type();
    else if (auto *reference = isSgReferenceType(type))
      type = reference->get_base_type();
    else if (auto *reference = isSgRvalueReferenceType(type))
      type = reference->get_base_type();
    else if (auto *modified = isSgModifierType(type))
      type = modified->get_base_type();
    else if (auto *array = isSgArrayType(type))
      type = array->get_base_type();
    else
      return false;
  }
  return false;
}

SgType *
Outliner::exactCapturedVariableSourceType(const SgInitializedName *variable) {
  SgType *type = writtenType(variable);
  return namesClassOfMember(type) ? nullptr : type;
}

// The object a pointer to a variable of this type addresses: a reference
// designates its referred-to object.
static SgType *addressedObjectType(SgType *type) {
  ROSE_ASSERT(type != NULL);
  SgType *probe =
      type->stripType(SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_MODIFIER_TYPE);
  if (SgReferenceType *reference = isSgReferenceType(probe))
    return reference->get_base_type();
  if (SgRvalueReferenceType *reference = isSgRvalueReferenceType(probe))
    return reference->get_base_type();
  return type;
}

// The declaration of the outlined function stands in front of the function
// around the region, where the names in `decltype(x)` aren't known.  Returns
// the types of the variables that are written in another way there.
static std::map<SgType *, SgType *>
typesInSignature(const ASTtools::VarSymSet_t &symbols,
                 const SgBasicBlock *region) {
  std::map<SgType *, SgType *> types;
  for (const SgVariableSymbol *symbol : symbols) {
    SgInitializedName *variable = symbol->get_declaration();
    for (SgType *type : {variable->get_type(),
                         Outliner::exactCapturedVariableSourceType(variable)}) {
      if (type == nullptr || types.count(type) != 0)
        continue;
      std::set<SgType *> parts, known;
      collectTypes(type, parts);
      DeducedTypes deduced;
      collectDeducedTypes(parts, region, known, deduced);
      if (deduced.empty())
        continue;
      SgTreeCopy type_bindings;
      bindDeducedTypes(deduced, type_bindings);
      types[type] =
          SageInterface::materializeTypeWithCopyMap(type, type_bindings);
    }
  }
  return types;
}

static OutlinedFuncParam_t
createParam(SgBasicBlock *region,
            const SgInitializedName
                *i_name, // the variable to be passed into the outlined function
            const std::map<SgType *, SgType *> &types_in_signature,
            bool classic_original_type =
                false) // flag to decide if the variable's adjusted type is used
                       // directly, only applicable when
                       // -rose:outline:enable_classic  is turned on
{
  ROSE_ASSERT(i_name);
  ROSE_ASSERT(i_name->get_type());
  auto typeInSignature = [&](SgType *type) {
    const auto found = types_in_signature.find(type);
    return found == types_in_signature.end() ? type : found->second;
  };
  SgType *init_type = typeInSignature(i_name->get_type());
  SgType *source_init_type =
      typeInSignature(Outliner::exactCapturedVariableSourceType(i_name));
  if (source_init_type == init_type)
    source_init_type = nullptr;
  // The declaration of the outlined function stands in front, also in front of
  // a class whose private names the region uses.
  auto isUnknownType = [region](SgType *type) {
    return ASTtools::namesDeclarationAround(type, region) ||
           ASTtools::namesDeclaration(
               type, [](SgDeclarationStatement *declaration) {
                 return isSgTypedefDeclaration(declaration) != nullptr &&
                        isSgClassDefinition(declaration->get_scope()) !=
                            nullptr;
               });
  };
  auto isUnknown = [&] {
    return isUnknownType(init_type) ||
           (source_init_type != nullptr && isUnknownType(source_init_type));
  };

  // Store the adjusted original types into param_base_type
  // primitive types: --> original type
  // complex types: void
  // C++ reference type: use base type since we want to have uniform way to
  // generate a pointer to the original type
  SgType *param_base_type = 0;
  SgType *source_param_base_type = NULL;
  const bool is_function =
      isSgFunctionType(addressedObjectType(init_type)->stripType(
          SgType::STRIP_TYPEDEF_TYPE)) != nullptr;
  if (is_function || Outliner::enable_classic ||
      (isBaseTypePrimitive(init_type) &&
       !Outliner::namesArrayBound(init_type) && !isUnknown()))
  // for classic translation, there is no additional unpacking statement to
  // convert void* type to non-primitive type of the parameter
  // So we don't convert the type to void* here
  // The address of a function doesn't convert to void* either.
  {
    param_base_type = init_type;

    // For C++ reference type, we use its base type since pointer to a reference
    // type is not allowed Liao, 8/14/2009
    param_base_type = addressedObjectType(param_base_type);

    if (source_init_type != NULL) {
      source_param_base_type = source_init_type;
      source_param_base_type = addressedObjectType(source_param_base_type);
    }

    ROSE_ASSERT(param_base_type);
  } else // for non-primitive types, we use void as its base type
  {
    param_base_type = SgTypeVoid::createType();
    ROSE_ASSERT(param_base_type);
    // Take advantage of the const modifier
    if (ASTtools::isConstObj(init_type)) {
      SgModifierType *mod = SageBuilder::buildConstType(param_base_type);
      param_base_type = mod;
    }
  }

  string init_name = i_name->get_name().str();
  string new_param_name = init_name;
  SgType *new_param_type = NULL;
  SgType *new_source_param_type = NULL;

  if (Outliner::enable_classic) {
    if (classic_original_type) {
      new_param_type = param_base_type;
      new_source_param_type = source_param_base_type;
    } else {
      new_param_name += "p__";
      new_param_type = SageBuilder::buildPointerType(param_base_type);
      if (source_param_base_type != NULL)
        new_source_param_type =
            SageBuilder::buildPointerType(source_param_base_type);
    }
  } else {
    ROSE_ASSERT(Outliner::useParameterWrapper == false &&
                Outliner::useStructureWrapper == false);
    new_param_type = SageBuilder::buildPointerType(param_base_type);
    ROSE_ASSERT(new_param_type);
    new_param_name += "p__";
    if (source_param_base_type != NULL)
      new_source_param_type =
          SageBuilder::buildPointerType(source_param_base_type);
  }

  // C parameter adjustment and the outliner pass-by-reference layer can
  // collapse a distinct source array/function declarator onto the exact same
  // canonical pointer type as the semantic parameter.  At that point there is
  // only one generated declarator surface; publishing the same type through a
  // second "source" channel would falsely claim that distinct syntax remains.
  if (new_source_param_type == new_param_type)
    new_source_param_type = NULL;

  OutlinedFuncParam_t result;
  result.name = new_param_name;
  result.semantic_type = new_param_type != NULL
                             ? SageInterface::typeForNewOwner(new_param_type)
                             : NULL;
  result.source_type =
      new_source_param_type != NULL
          ? SageInterface::typeForNewOwner(new_source_param_type)
          : NULL;
  if (result.semantic_type == NULL ||
      (result.source_type != NULL &&
       (result.source_type == result.semantic_type ||
        !SageInterface::cxxSourceTypeMatchesSemanticType(
            result.source_type, result.semantic_type)))) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[parameter-source-type]: parameter=%s "
            "semantic=%p source=%p is not one distinct equivalent typed "
            "declarator pair\n",
            result.name.c_str(), static_cast<void *>(result.semantic_type),
            static_cast<void *>(result.source_type));
    ROSE_ABORT();
  }
  return result;
}

static OutlinedFunctionParameterPlan buildOutlinedFunctionParameterPlan(
    SgBasicBlock *region, const ASTtools::VarSymSet_t &syms,
    const ASTtools::VarSymSet_t &pointer_dereference_symbols,
    SgFunctionParameterList *leading_parameters) {
  if (leading_parameters != nullptr) {
    ROSE_ASSERT(leading_parameters->get_parent() == nullptr);
    for (auto *parameter : leading_parameters->get_args()) {
      ROSE_ASSERT(parameter != nullptr &&
                  parameter->get_parent() == leading_parameters &&
                  parameter->get_declptr() == nullptr &&
                  parameter->get_type() != nullptr);
    }
  }
  OutlinedFunctionParameterPlan plan;
  plan.definition_parameters = buildFunctionParameterList();
  if (plan.definition_parameters == NULL ||
      plan.definition_parameters->get_parent() != NULL ||
      !plan.definition_parameters->get_args().empty()) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[function-signature-plan]: parameter "
            "planning did not start with one detached empty list\n");
    ROSE_ABORT();
  }

  if (!Outliner::enable_classic && Outliner::useParameterWrapper) {
    SgName wrapper_name = "__out_argv";
    SgType *wrapper_type = NULL;
    if (Outliner::useStructureWrapper) {
      wrapper_type = buildPointerType(buildVoidType());
    } else {
      wrapper_type = buildPointerType(buildPointerType(buildVoidType()));
    }
    plan.wrapper_parameter = buildInitializedName(wrapper_name, wrapper_type);
    appendArg(plan.definition_parameters, plan.wrapper_parameter);
    plan.syntax_parameters = plan.definition_parameters;
  } else {
    struct ParameterSpecification {
      const SgVariableSymbol *symbol;
      OutlinedFuncParam_t parameter;
    };
    std::vector<ParameterSpecification> specifications;
    specifications.reserve(syms.size());
    plan.types_in_signature = typesInSignature(syms, region);
    for (ASTtools::VarSymSet_t::const_reverse_iterator i = syms.rbegin();
         i != syms.rend(); ++i) {
      const SgVariableSymbol *symbol = isSgVariableSymbol(*i);
      const SgInitializedName *declaration =
          symbol != NULL ? symbol->get_declaration() : NULL;
      if (symbol == NULL || declaration == NULL ||
          declaration->get_type() == NULL) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[function-signature-plan]: captured "
                "symbol has no exact typed declaration\n");
        ROSE_ABORT();
      }

      const bool use_original_type = pointer_dereference_symbols.find(symbol) ==
                                     pointer_dereference_symbols.end();
      const OutlinedFuncParam_t parameter = createParam(
          region, declaration, plan.types_in_signature, use_original_type);
      if (parameter.name.empty() || parameter.semantic_type == NULL) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[function-signature-plan]: captured "
                "symbol produced an empty name or null type\n");
        ROSE_ABORT();
      }
      plan.has_distinct_source_parameters |= parameter.source_type != NULL;
      specifications.push_back({symbol, parameter});
    }

    for (const ParameterSpecification &specification : specifications) {
      SgInitializedName *definition_parameter = buildInitializedName(
          specification.parameter.name, specification.parameter.semantic_type);
      prependArg(plan.definition_parameters, definition_parameter);
      if (!plan.direct_parameters
               .emplace(specification.symbol, definition_parameter)
               .second) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[function-signature-plan]: captured "
                "symbol occurs more than once\n");
        ROSE_ABORT();
      }
    }

    if (plan.has_distinct_source_parameters) {
      plan.syntax_parameters = buildFunctionParameterList();
      if (plan.syntax_parameters == NULL ||
          plan.syntax_parameters == plan.definition_parameters ||
          plan.syntax_parameters->get_parent() != NULL ||
          !plan.syntax_parameters->get_args().empty()) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[function-signature-plan]: source "
                "parameter planning did not start with one detached empty "
                "list\n");
        ROSE_ABORT();
      }
      for (const ParameterSpecification &specification : specifications) {
        SgInitializedName *syntax_parameter = buildInitializedName(
            specification.parameter.name,
            specification.parameter.source_type != NULL
                ? specification.parameter.source_type
                : SageInterface::typeForNewOwner(
                      specification.parameter.semantic_type));
        prependArg(plan.syntax_parameters, syntax_parameter);
        if (!plan.direct_syntax_parameters
                 .emplace(specification.symbol, syntax_parameter)
                 .second) {
          ROSE_ABORT();
        }
      }
    } else {
      plan.syntax_parameters = plan.definition_parameters;
      plan.direct_syntax_parameters = plan.direct_parameters;
    }
  }

  const size_t leading_arity =
      leading_parameters != nullptr ? leading_parameters->get_args().size() : 0;
  if (leading_parameters != nullptr) {
    const auto arguments = leading_parameters->get_args();
    leading_parameters->get_args().clear();
    for (auto i = arguments.rbegin(); i != arguments.rend(); ++i) {
      auto *parameter = *i;
      parameter->set_parent(nullptr);
      prependArg(plan.definition_parameters, parameter);
      if (plan.syntax_parameters != plan.definition_parameters) {
        prependArg(plan.syntax_parameters,
                   buildInitializedName(
                       parameter->get_name(),
                       SageInterface::typeForNewOwner(parameter->get_type())));
      }
    }
    delete leading_parameters;
  }
  const size_t expected_arity =
      leading_arity +
      (plan.wrapper_parameter != NULL ? 1 : plan.direct_parameters.size());
  if (plan.syntax_parameters == NULL ||
      plan.definition_parameters->get_args().size() != expected_arity ||
      plan.syntax_parameters->get_args().size() != expected_arity) {
    fprintf(stderr, "REX_OUTLINER_INVARIANT[function-signature-plan]: planned "
                    "parameter arity is inconsistent\n");
    ROSE_ABORT();
  }
  return plan;
}

// Generate element-wise copies; loop_indexes are declared before the outer
// loop.
static SgStatement *
build_array_unpacking_statement(SgExpression *lhs, SgExpression *rhs,
                                SgType *type, SgScopeStatement *scope,
                                SgStatementPtrList &loop_indexes) {
  ROSE_ASSERT(isSgArrayType(type));
  ROSE_ASSERT(scope);

  std::string loop_index_name =
      SageInterface::generateUniqueVariableName(scope, "i");
  SgVariableDeclaration *loop_index = buildVariableDeclaration(
      loop_index_name, buildIntType(), NULL /* initializer */, scope);
  ROSE_ASSERT(loop_index->get_variables().size() == 1);
  SgInitializedName *index_name = loop_index->get_variables().front();
  SgVariableSymbol *index_symbol =
      isSgVariableSymbol(index_name->get_symbol_from_symbol_table());
  ROSE_ASSERT(index_symbol);
  ROSE_ASSERT(index_symbol->get_declaration() == index_name);
  ROSE_ASSERT(index_symbol->get_scope() == scope);
  loop_indexes.push_back(loop_index);
  SgStatement *loop_init =
      buildAssignStatement(buildVarRefExp(index_symbol), buildIntVal(0));

  SgStatement *loop_test = buildExprStatement(buildLessThanOp(
      buildVarRefExp(index_symbol),
      copyExpression(isSgArrayType(type)->get_index()),
      SageInterface::is_C_language() ? static_cast<SgType *>(buildIntType())
                                     : static_cast<SgType *>(buildBoolType())));

  SgExpression *loop_increment = buildPlusPlusOp(
      buildVarRefExp(index_symbol), buildIntType(), SgUnaryOp::postfix);

  SgExpression *assign_lhs =
      buildPntrArrRefExp(lhs, buildVarRefExp(index_symbol),
                         SageInterface::getElementType(lhs->get_type()));
  SgExpression *assign_rhs =
      buildPntrArrRefExp(rhs, buildVarRefExp(index_symbol),
                         SageInterface::getElementType(rhs->get_type()));
  SgStatement *loop_body = NULL;
  SgType *base_type = isSgArrayType(type)->get_base_type()->stripType(
      SgType::STRIP_TYPEDEF_TYPE);
  if (isSgArrayType(base_type)) {
    loop_body = build_array_unpacking_statement(assign_lhs, assign_rhs,
                                                base_type, scope, loop_indexes);
  } else {
    loop_body = buildAssignStatement(assign_lhs, assign_rhs);
  }

  return buildForStatement(loop_init, loop_test, loop_increment, loop_body);
}

static SgName allocateExactUnpackLocalName(const SgName &requestedName,
                                           SgScopeStatement *scope) {
  if (requestedName.getString().empty() || scope == NULL ||
      scope->get_symbol_table() == NULL ||
      scope->get_symbol_table()->get_table() == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[unpack-local-name]: requested=%s "
            "scope=%p has no exact nonempty name/table identity\n",
            requestedName.getString().c_str(), static_cast<void *>(scope));
    ROSE_ABORT();
  }

  const std::string baseName = requestedName.getString();
  for (size_t suffix = 0;; ++suffix) {
    const SgName candidate(suffix == 0 ? baseName
                                       : baseName + "__rex_unpack_" +
                                             std::to_string(suffix));
    SgSymbolTable *table = scope->get_symbol_table();
    if (!table->exists(candidate))
      return candidate;

    size_t exactOccupants = 0;
    const auto range = table->get_table()->equal_range(candidate);
    for (auto current = range.first; current != range.second; ++current) {
      SgSymbol *occupied = current->second;
      if (occupied == NULL || occupied->get_parent() != table ||
          !table->exists(occupied) || occupied->get_scope() != scope) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[unpack-local-name]: candidate=%s "
                "has malformed occupant=%p in scope=%p\n",
                candidate.getString().c_str(), static_cast<void *>(occupied),
                static_cast<void *>(scope));
        ROSE_ABORT();
      }
      ++exactOccupants;
    }
    if (exactOccupants == 0) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[unpack-local-name]: candidate=%s is "
              "reported occupied without an exact table entry in scope=%p\n",
              candidate.getString().c_str(), static_cast<void *>(scope));
      ROSE_ABORT();
    }
  }
}

// A member function that is defined outside of its class can give the template
// parameters of the class other names.
static void bindRenamedParameters(const std::set<SgType *> &types,
                                  SgFunctionDeclaration *user,
                                  SgCopyHelp &type_bindings) {
  for (auto *scope =
           isSgClassDefinition(ASTtools::outermostFunction(user)->get_scope());
       scope != nullptr;
       scope = isSgClassDefinition(scope->get_declaration()->get_scope())) {
    auto *record = isSgTemplateClassDeclaration(scope->get_declaration());
    if (record == nullptr)
      continue;
    const SgTemplateParameterPtrList &own = record->get_templateParameters();
    const SgTemplateParameterPtrList names =
        Outliner::templateParametersIn(user, record);
    for (size_t index = 0; index < own.size(); ++index) {
      SgTemplateParameter *from = own[index], *to = names.at(index);
      if (ASTtools::templateParameterName(from) ==
          ASTtools::templateParameterName(to))
        continue;
      auto *from_type = isSgTemplateType(from->get_type());
      auto *to_type = isSgTemplateType(to->get_type());
      if (from_type == nullptr || to_type == nullptr) {
        type_bindings.insertCopiedNodePair(canonicalParameter(from), to);
        continue;
      }
      for (SgType *type : types) {
        auto *use = isSgTemplateType(type);
        if (use != nullptr && use->get_name() == from_type->get_name() &&
            use->get_template_parameter_depth() ==
                from_type->get_template_parameter_depth() &&
            use->get_template_parameter_position() ==
                from_type->get_template_parameter_position())
          type_bindings.insertCopiedNodePair(
              use, SageBuilder::buildTemplateParameterUse(to_type));
      }
    }
  }
  for (SgType *type : types)
    if (auto *array = isSgArrayType(type);
        array != nullptr && array->get_index() != nullptr &&
        namesBoundParameter(array->get_index(), type_bindings))
      copyArrayBounds(array, type_bindings);
}

static void collectArgumentTypes(const SgTemplateArgument *argument,
                                 std::set<SgType *> &types) {
  for (SgType *type : {argument->get_type(), argument->get_sourceSpelledType()})
    collectTypes(type, types);
  if (SgExpression *value = argument->get_expression())
    for (SgNode *node : ASTtools::writtenNodes(value))
      for (const auto &member : node->returnDataMemberPointers())
        collectTypes(isSgType(member.first), types);
}

// Do the bindings replace a type in this argument?
static bool isReplaced(const SgTemplateArgument *argument,
                       const SgCopyHelp &type_bindings) {
  if (argument->get_expression() != nullptr &&
      namesBoundParameter(argument->get_expression(), type_bindings))
    return true;
  std::set<SgType *> types;
  collectArgumentTypes(argument, types);
  const auto &bound = type_bindings.get_copiedNodeMap();
  return std::any_of(types.begin(), types.end(), [&bound](SgType *type) {
    const auto found = bound.find(type);
    return found != bound.end() && found->second != type;
  });
}

static void forgetQualifier(SgTemplateArgument *argument) {
  argument->set_source_type_qualification_present(false);
  argument->set_source_type_global_qualification(false);
  argument->get_source_type_qualification_tokens().clear();
}

static void bindArgument(SgTemplateArgument *argument,
                         SgCopyHelp &type_bindings) {
  if (!isReplaced(argument, type_bindings))
    return;
  Outliner::projectTypes(argument, type_bindings);
  if (SgExpression *value = argument->get_expression())
    bindParameters(value, type_bindings);
  forgetQualifier(argument);
}

// Binds a name such as `box<item>::row` to one with other template arguments if
// the bindings replace a type in them.  `done` are the names that were looked
// at before.
static SgNonrealDecl *bindArguments(SgNonrealDecl *name,
                                    SgCopyHelp &type_bindings,
                                    std::set<SgNonrealDecl *> &done) {
  const auto &bound = type_bindings.get_copiedNodeMap();
  if (const auto found = bound.find(name->get_type()); found != bound.end()) {
    auto *other = isSgNonrealType(found->second);
    return other != nullptr ? isSgNonrealDecl(other->get_declaration())
                            : nullptr;
  }
  if (!done.insert(name).second)
    return nullptr;
  const SgTemplateArgumentPtrList &written = name->get_tpl_args();
  auto bindNamesIn = [&](SgType *type) {
    std::set<SgType *> types;
    collectTypes(type, types);
    for (SgType *part : types)
      if (auto *use = isSgNonrealType(part))
        bindArguments(isSgNonrealDecl(use->get_declaration()), type_bindings,
                      done);
  };
  for (const SgTemplateArgument *argument : written) {
    bindNamesIn(argument->get_type());
    bindNamesIn(argument->get_sourceSpelledType());
  }
  SgNonrealDecl *qualifier = qualifierOf(name);
  if (qualifier != nullptr)
    qualifier = bindArguments(qualifier, type_bindings, done);
  if (qualifier == nullptr &&
      std::none_of(written.begin(), written.end(),
                   [&](const SgTemplateArgument *argument) {
                     return isReplaced(argument, type_bindings);
                   }))
    return nullptr;
  SgTemplateArgumentPtrList arguments;
  for (const SgTemplateArgument *argument : written) {
    SgTemplateArgument *copy = SageInterface::deepCopy(argument);
    SageInterface::removeSourcePositions(copy);
    bindArgument(copy, type_bindings);
    arguments.push_back(copy);
  }
  // What a use of an alias template means
  SgType *aliased_type = name->get_type()->get_aliased_type();
  if (aliased_type != nullptr) {
    bindNamesIn(aliased_type);
    aliased_type =
        SageInterface::materializeTypeWithCopyMap(aliased_type, type_bindings);
  }
  SgNonrealType *result = SageBuilder::buildSemanticNonrealType(
      name->get_name(),
      qualifier != nullptr ? qualifier->get_nonreal_decl_scope()
                           : name->get_scope(),
      Outliner::isTemplateId(name) ? &arguments : nullptr,
      name->get_templateDeclaration(), aliased_type);
  auto *declaration = isSgNonrealDecl(result->get_declaration());
  declaration->set_has_template_keyword(name->get_has_template_keyword());
  if (qualifier == nullptr)
    declaration->set_source_elaboration_kind(
        name->get_source_elaboration_kind());
  type_bindings.insertCopiedNodePair(name->get_type(), result);
  return declaration;
}

void Outliner::renameParameters(SgTemplateArgumentPtrList &arguments,
                                SgFunctionDeclaration *user) {
  std::set<SgType *> types;
  for (SgTemplateArgument *argument : arguments)
    collectArgumentTypes(argument, types);
  SgTreeCopy type_bindings;
  bindRenamedParameters(types, user, type_bindings);
  std::set<SgNonrealDecl *> done;
  for (SgType *type : types)
    if (auto *use = isSgNonrealType(type))
      bindArguments(isSgNonrealDecl(use->get_declaration()), type_bindings,
                    done);
  for (SgTemplateArgument *argument : arguments)
    bindArgument(argument, type_bindings);
}

// All types that a region uses, with those that `decltype` and `typeof` stand
// for
static std::set<SgType *>
collectUsedTypes(SgBasicBlock *region, const ASTtools::VarSymSet_t &symbols) {
  std::set<SgType *> types = collectWrittenTypes(region, symbols);
  for (const auto &[type, result] : collectDeducedTypes(region, symbols))
    collectTypes(result, types);
  return types;
}

// Inside a class template, a class, enum or typedef that it contains is known
// by its name.  The outlined function is outside, where the type depends on the
// arguments.
void Outliner::bindMemberTypes(SgBasicBlock *source_body,
                               const ASTtools::VarSymSet_t &symbols,
                               SgCopyHelp &type_bindings) {
  SgFunctionDeclaration *user = getEnclosingFunctionDeclaration(source_body);
  const std::set<SgType *> types = collectUsedTypes(source_body, symbols);
  for (SgType *type : types)
    if (auto *named = isSgNamedType(type))
      if (SgNonrealDecl *outside =
              Outliner::buildDependentName(named->get_declaration(), user))
        type_bindings.insertCopiedNodePair(type, outside->get_type());
  bindRenamedParameters(types, user, type_bindings);
  std::set<SgNonrealDecl *> done;
  for (SgType *type : types)
    if (auto *use = isSgNonrealType(type))
      bindArguments(isSgNonrealDecl(use->get_declaration()), type_bindings,
                    done);
}

void Outliner::bindArrayBounds(SgBasicBlock *region,
                               const ASTtools::VarSymSet_t &symbols,
                               SgCopyHelp &type_bindings) {
  for (SgType *type : collectUsedTypes(region, symbols))
    copyArrayBounds(type, type_bindings);
}

void Outliner::bindDeducedTypes(SgBasicBlock *region,
                                const ASTtools::VarSymSet_t &symbols,
                                SgCopyHelp &type_bindings) {
  ::bindDeducedTypes(collectDeducedTypes(region, symbols), type_bindings);
}

void Outliner::resolveDeducedTypes(SgFunctionDeclaration *function) {
  std::set<SgType *> known;
  DeducedTypes types;
  collectDeducedTypes(collectWrittenTypes(function, {}), nullptr, known, types);
  if (types.empty())
    return;
  SgTreeCopy type_bindings;
  ::bindDeducedTypes(types, type_bindings);
  projectTypes(function, type_bindings);
}

void Outliner::addArrayBounds(const SgStatement *region,
                              ASTtools::VarSymSet_t &symbols) {
  if (array_bounds.empty())
    return;
  std::set<SgType *> types;
  for (const SgVariableSymbol *symbol : symbols)
    collectTypes(symbol->get_declaration()->get_type(), types);
  for (SgNode *node : NodeQuery::querySubTree(const_cast<SgStatement *>(region),
                                              V_SgLocatedNode))
    for (const auto &member : node->returnDataMemberPointers())
      if (SgType *type = isSgType(member.first))
        collectTypes(type, types);
  for (SgType *type : types) {
    auto *array = isSgArrayType(type);
    if (array == nullptr || array->get_index() == nullptr)
      continue;
    for (SgNode *node :
         NodeQuery::querySubTree(array->get_index(), V_SgVarRefExp)) {
      SgVariableSymbol *symbol = isSgVarRefExp(node)->get_symbol();
      if (isArrayBound(symbol->get_declaration()) &&
          !SageInterface::isAncestor(const_cast<SgStatement *>(region),
                                     symbol->get_declaration()))
        symbols.insert(symbol);
    }
  }
}

// The values of array bounds come first, since the types of the other variables
// name them:
//   long a__bound1 = *a__bound1p__;
static SgVariableDeclaration *unpackArrayBound(SgInitializedName *parameter,
                                               const SgVariableSymbol *bound,
                                               SgClassDeclaration *wrapper,
                                               SgBasicBlock *body,
                                               SgCopyHelp &type_bindings) {
  const SgInitializedName *name = bound->get_declaration();
  SgExpression *value = buildVarRefExp(parameter, body);
  if (wrapper != nullptr) {
    SgClassDefinition *members =
        isSgClassDeclaration(wrapper->get_definingDeclaration())
            ->get_definition();
    SgVarRefExp *member = buildVarRefExp(name->get_name(), members);
    value = buildArrowExp(
        buildCastExp(value, buildPointerType(Outliner::wrapperType(wrapper))),
        member, member->get_type());
  } else {
    value = buildPointerDerefExp(value, name->get_type());
  }
  SgVariableDeclaration *declaration = buildVariableDeclaration(
      allocateExactUnpackLocalName(name->get_name(), body), name->get_type(),
      buildAssignInitializer(value, name->get_type()), body);
  SgInitializedName *copy = getFirstInitializedName(declaration);
  Outliner::addArrayBound(copy);
  type_bindings.insertCopiedNodePair(bound,
                                     copy->get_symbol_from_symbol_table());
  return declaration;
}

static bool isRvalueReference(SgType *type) {
  return isSgRvalueReferenceType(type->stripType(
             SgType::STRIP_TYPEDEF_TYPE | SgType::STRIP_MODIFIER_TYPE)) !=
         nullptr;
}

// The object at an address as the type `T &&` of a variable refers to it.  T
// can be a reference, so there may be no type `T *`:
//   reinterpret_cast<T &&>(*((char *)xp__))
static SgExpression *buildReferredObject(SgExpression *address, SgType *type,
                                         SgType *source_type) {
  SgType *byte = buildCharType();
  return buildTransformationCastExp(
      buildPointerDerefExp(buildCastExp(address, buildPointerType(byte)), byte),
      type, SgCastExp::e_reinterpret_cast,
      source_type != nullptr ? source_type : type);
}

static SgVariableDeclaration *createUnpackDecl(
    SgInitializedName *param, // the function parameter
    int index,                // the index to the array of pointers type
    bool isPointerDeref,      // must use pointer deference or not
    const SgInitializedName
        *i_name, // original variable to be passed as the function parameter
    SgClassDeclaration
        *struct_decl, // the struct declaration type used to wrap parameters
    SgScopeStatement
        *scope, // the scope into which the statement will be inserted
    SgType *local_type_template_parameter, SgCopyHelp &type_bindings) {
  ROSE_ASSERT(param && scope && i_name);

  // keep the original name
  const string orig_var_name = i_name->get_name().str();

  //---------------step 1 -----------------------------------------------
  // decide on the type : local_type
  // the original data type of the variable passed via parameter
  SgType *orig_var_type = SageInterface::materializeTypeWithCopyMap(
      i_name->get_type(), type_bindings);
  const bool names_array_bound = Outliner::namesArrayBound(orig_var_type);
  SgType *orig_var_source_type =
      names_array_bound ? nullptr
                        : Outliner::exactCapturedVariableSourceType(i_name);
  if (orig_var_source_type != nullptr)
    orig_var_source_type = SageInterface::materializeTypeWithCopyMap(
        orig_var_source_type, type_bindings);
  if (local_type_template_parameter != NULL) {
    if (!SageInterface::is_Cxx_language() ||
        isSgTemplateType(local_type_template_parameter) == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[local-type-unpack]: captured "
              "declaration=%p type=%p cannot bind generated template type=%p\n",
              static_cast<const void *>(i_name),
              static_cast<void *>(orig_var_type),
              static_cast<void *>(local_type_template_parameter));
      ROSE_ABORT();
    }
    orig_var_type = local_type_template_parameter;
    orig_var_source_type = NULL;
  }

  const bool use_cxx_reference_for_pointer_deref =
      SageInterface::is_Cxx_language() &&
      (Outliner::temp_variable || Outliner::useStructureWrapper) &&
      isPointerDeref;
  const bool use_cxx_capture_reference =
      SageInterface::is_Cxx_language() && Outliner::useStructureWrapper &&
      !isPointerDeref && !Outliner::isCapturePointer(i_name) &&
      !names_array_bound;

  SgType *local_type = NULL;
  SgType *local_source_type = NULL;
  auto captureReferenceType = [](SgType *type) -> SgType * {
    if (isRvalueReference(type))
      return type;
    auto *reference = isSgReferenceType(type);
    if (reference != nullptr && reference->has_source_prototype())
      return reference;
    return SageBuilder::buildReferenceType(
        reference != nullptr ? reference->get_base_type() : type);
  };
  if (Outliner::temp_variable || Outliner::useStructureWrapper)
  // unique processing for C/C++ if temp variables are used
  {
    if (use_cxx_capture_reference) {
      local_type =
          buildReferenceType(Outliner::captureValueType(orig_var_type));
      if (orig_var_source_type != NULL)
        local_source_type = buildReferenceType(
            Outliner::captureValueType(orig_var_source_type));
    } else if (use_cxx_reference_for_pointer_deref) {
      local_type = captureReferenceType(orig_var_type);
      if (orig_var_source_type != NULL) {
        local_source_type = captureReferenceType(orig_var_source_type);
      }
    } else if (isPointerDeref) {
      // Liao 3/11/2015. For a parameter of a reference type, we have to
      // specially tweak the unpacking statement It is not allowed to create a
      // pointer to a reference type. So we use a pointer to its raw type
      // (stripped reference type) instead. use pointer dereferencing for some
      if (SgReferenceType *rtype = isSgReferenceType(orig_var_type)) {
        local_type = buildPointerType(rtype->get_base_type());
        if (orig_var_source_type != NULL) {
          SgReferenceType *source_reference =
              isSgReferenceType(orig_var_source_type);
          if (source_reference == NULL) {
            fprintf(stderr,
                    "REX_OUTLINER_INVARIANT[unpack-source-type]: captured "
                    "reference=%s has no exact source reference type\n",
                    i_name->get_name().getString().c_str());
            ROSE_ABORT();
          }
          local_source_type =
              buildPointerType(source_reference->get_base_type());
        }
      } else {
        local_type = buildPointerType(orig_var_type);
        if (orig_var_source_type != NULL)
          local_source_type = buildPointerType(orig_var_source_type);
      }
    } else if (Outliner::isCapturePointer(i_name)) {
      local_type = Outliner::captureValueType(orig_var_type);
    } else { // use variable clone instead for others
      local_type = orig_var_type;
      local_source_type = orig_var_source_type;
    }
  } else // all other cases: not using variable clones
  {
    if (is_C_language()) {
      // we use pointer types for all variables to be passed
      // the classic outlining will not use unpacking statement, but use the
      // parameters directly. So we can safely always use pointer dereferences
      // here
      local_type = buildPointerType(orig_var_type);
      if (orig_var_source_type != NULL)
        local_source_type = buildPointerType(orig_var_source_type);
    } else // C++ language
           // Rich's idea was to leverage C++'s reference type: two cases:
           //  a) for variables of reference type: no additional work
           //  b) for others: make a reference type to them
           //   all variable accesses in the outlined function will have
           //   access the address of the by default, not variable substitution
           //   is needed
    {
      local_type = captureReferenceType(orig_var_type);
      if (orig_var_source_type != NULL) {
        local_source_type = captureReferenceType(orig_var_source_type);
      }
    }
  }
  ROSE_ASSERT(local_type);
  if (local_source_type != NULL &&
      !SageInterface::cxxSourceTypeMatchesSemanticType(local_source_type,
                                                       local_type)) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[unpack-source-type]: captured "
            "variable=%s has an inequivalent generated source type\n",
            i_name->get_name().getString().c_str());
    ROSE_ABORT();
  }
  // The source-type slot represents a distinct lexical spelling.  Type
  // interning may collapse the transformed semantic and source wrappers even
  // when the captured declaration originally needed both; in that case the
  // generated declaration has one exact type surface and must leave the
  // optional source slot empty.
  if (local_source_type == local_type) {
    local_source_type = NULL;
  }

  SgAssignInitializer *local_val = NULL;

  // Declare a local variable to store the dereferenced argument.
  SgName local_name(orig_var_name.c_str());
  // Nested outlining can move a distinct same-spelling local into the new
  // function before captured-variable unpacking.  The remap is identity
  // based, so allocate a distinct lexical name instead of manufacturing a
  // false redeclaration relationship.
  local_name = allocateExactUnpackLocalName(local_name, scope);

  // This is the right hand of the assignment we want to build
  //
  // ----------step  2. Create the right hand
  // expression------------------------------------
  // Create an expression that "unpacks" the parameter.
  //   case 1: default is to use the parameter directly
  //   case 2:  for array of pointer type parameter,  build an array element
  //   reference case 3: for structure type parameter, build a field reference
  //     we use type casting to have generic void * parameter and void* data
  //     structure fields so less types are to exposed during translation
  //   class Hello **this__ptr__ = (class Hello **)(((struct OUT__1__1527___data
  //   *)__out_argv) -> this__ptr___p);
  SgExpression *param_ref = NULL;
  if (Outliner::useParameterWrapper) // using index for a wrapper parameter
  {
    if (Outliner::useStructureWrapper) { // case 3: structure type parameter
      if (struct_decl != NULL) {
        SgClassDefinition *struct_def =
            isSgClassDeclaration(struct_decl->get_definingDeclaration())
                ->get_definition();
        ROSE_ASSERT(struct_def != NULL);
        string field_name = orig_var_name;
        if (isPointerDeref)
          field_name = field_name + "_p";
        // __out_argv->i  or __out_argv->sum_p , depending on if pointer
        // deference is needed param_ref = buildArrowExp(buildVarRefExp(param,
        // scope), buildVarRefExp(field_name, struct_def)); We use void* for all
        // pointer types elements within the data structure. So type casting is
        // needed here e.g.   class Hello **this__ptr__ = (class Hello
        // **)(((struct OUT__1__1527___data *)__out_argv) -> this__ptr___p);

        SgVarRefExp *field_ref = buildVarRefExp(field_name, struct_def);
        param_ref = buildArrowExp(
            buildCastExp(buildVarRefExp(param, scope),
                         buildPointerType(Outliner::wrapperType(struct_decl))),
            field_ref, field_ref->get_type());
        if (SgClassDefinition *copy =
                Outliner::copyStructure(field_ref->get_symbol())) {
          SgVarRefExp *value = buildVarRefExp("value", copy);
          param_ref = buildDotExp(param_ref, value, value->get_type());
        }
        if (use_cxx_reference_for_pointer_deref &&
            isRvalueReference(local_type)) {
          param_ref =
              buildReferredObject(param_ref, local_type, local_source_type);
        } else if (use_cxx_reference_for_pointer_deref) {
          SgType *object_type = isSgReferenceType(local_type)->get_base_type();
          param_ref = buildPointerDerefExp(
              buildCastExp(param_ref, buildPointerType(object_type)),
              local_type);
        } else if (!use_cxx_capture_reference && !isSgArrayType(local_type)) {
          param_ref = buildCastExp(param_ref, local_type);
        }
      } else {
        cerr << "Outliner::createUnpackDecl(): no need to unpack anything "
                "since struct_decl is NULL."
             << endl;
        ROSE_ABORT();
      }
    } else // case 2: array of pointers
    {
      SgVarRefExp *parameter_ref = buildVarRefExp(param, scope);
      param_ref = buildPntrArrRefExp(
          parameter_ref, buildIntVal(index),
          SageInterface::getElementType(parameter_ref->get_type()));
    }
  } else // default case 1:  each variable has a pointer typed parameter ,
         // this is not necessary but we have a classic model for optimizing
         // this
  {
    param_ref = buildVarRefExp(param, scope);
  }

  ROSE_ASSERT(param_ref != NULL);

  const bool unpack_array =
      isSgArrayType(local_type->stripType(SgType::STRIP_TYPEDEF_TYPE)) != NULL;
  if (Outliner::useStructureWrapper) {
    // Or for structure type paramter
    // int (*sum)[100UL] = __out_argv->sum_p; // is PointerDeref type
    // int i = __out_argv->i;
    if (!unpack_array)
      local_val = buildAssignInitializer(param_ref, local_type);
  } else if (isRvalueReference(local_type)) {
    local_val = buildAssignInitializer(
        buildReferredObject(param_ref, local_type, local_source_type),
        local_type);
  } else if (!unpack_array) {
    // TODO: This is only needed for case 2 or C++ case 1,
    //  not for case 1 and case 3 since the source right hand already has the
    //  right type since the array has generic void* elements. We need to cast
    //  from 'void *' to 'LOCAL_VAR_TYPE *' Special handling for C++ reference
    //  type: addressOf (refType) == addressOf(baseType) So unpacking it to
    //  baseType*
    SgReferenceType *ref = isSgReferenceType(orig_var_type);
    SgType *local_var_type_ptr = SageBuilder::buildPointerType(
        ref ? ref->get_base_type() : orig_var_type);
    ROSE_ASSERT(local_var_type_ptr);
    SgType *source_cast_type = local_var_type_ptr;
    if (orig_var_source_type != NULL) {
      SgReferenceType *source_ref = isSgReferenceType(orig_var_source_type);
      source_cast_type = SageBuilder::buildPointerType(
          source_ref ? source_ref->get_base_type() : orig_var_source_type);
      if (source_cast_type == NULL ||
          !SageInterface::cxxSourceTypeMatchesSemanticType(
              source_cast_type, local_var_type_ptr)) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[unpack-cast-source-type]: captured "
                "variable=%s has no exact source cast type\n",
                i_name->get_name().getString().c_str());
        ROSE_ABORT();
      }
    }
    SgCastExp *cast_expr =
        buildTransformationCastExp(param_ref, local_var_type_ptr,
                                   SgCastExp::e_C_style_cast, source_cast_type);
    if (orig_var_source_type != NULL) {
      if (cast_expr->get_type() != local_var_type_ptr ||
          cast_expr->get_source_type() != source_cast_type) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[unpack-cast-source-type]: captured "
                "variable=%s did not preserve semantic and source cast "
                "types\n",
                i_name->get_name().getString().c_str());
        ROSE_ABORT();
      }
    }

    if (Outliner::temp_variable) // variable cloning is enabled
    {
      // int* ip = (int *)(__out_argv[1]); // isPointerDeref == true
      // int i = *(int *)(__out_argv[1]);
      if (isPointerDeref && !use_cxx_reference_for_pointer_deref) {
        local_val = buildAssignInitializer(
            cast_expr, local_type); // casting is enough for pointer types
      } else // temp variable need additional dereferencing from the parameter
             // on the right side
      {
        local_val = buildAssignInitializer(
            buildPointerDerefExp(cast_expr, local_type), local_type);
      }
    } else // conventional pointer dereferencing algorithm
    {
      // int* ip = (int *)(__out_argv[1]);
      if (is_C_language()) // using pointer dereferences
      {
        local_val = buildAssignInitializer(cast_expr, local_type);
      } else if (is_Cxx_language())
      // We use reference type in the outlined function's body for C++
      // need the original value from a dereferenced type
      // using pointer dereferences to get the original type
      //  we use reference type instead of pointer type for C++
      /*
       * extern "C" void OUT__1__8452__(int *ip__,int *jp__,int
       * (*sump__)[100UL]) { int &i =  *((int *)ip__); int &j =  *((int *)jp__);
       *   int (&sum)[100UL] =  *((int (*)[100UL])sump__);
       *   ...
       * };
       */
      {
        local_val = buildAssignInitializer(
            buildPointerDerefExp(cast_expr, local_type), local_type);
      } else {
        printf("No other languages are supported by outlining currently. \n");
        ROSE_ABORT();
      }
    }
  }

  // The declaration owns its types; the captured types it was derived from
  // may already belong to the unpacking cast or the original declaration.
  local_type = SageInterface::typeForNewOwner(local_type);
  if (local_source_type != NULL)
    local_source_type = SageInterface::typeForNewOwner(local_source_type);
  SgVariableDeclaration *decl;
  if (unpack_array) {
    // We need to copy every element of the array
    decl = buildVariableDeclaration(local_name, local_type, NULL, scope,
                                    local_source_type);

    SgStatementPtrList loop_indexes;
    SgStatement *array_init = build_array_unpacking_statement(
        buildVarRefExp(decl), param_ref,
        local_type->stripType(SgType::STRIP_TYPEDEF_TYPE), scope, loop_indexes);
    SageInterface::prependStatement(array_init, scope);
    SageInterface::prependStatementList(loop_indexes, scope);
  } else {
    decl = buildVariableDeclaration(local_name, local_type, local_val, scope,
                                    local_source_type);
    // In C++ two array types with the same variable bound are different types:
    //   auto &a = *((int(*)[a__bound1])ap__);
    if (names_array_bound && isSgReferenceType(local_type) != nullptr)
      getFirstInitializedName(decl)->set_auto_decltype(
          buildReferenceType(buildAutoType()));
  }

  return decl;
}

static SgAssignOp *createPackExpr(SgInitializedName *local_unpack_def) {
  ROSE_ASSERT(local_unpack_def);
  if (!Outliner::temp_variable) {
    if (is_C_language()) // skip for pointer dereferencing used in C language
    {
      if (Outliner::enable_debug) {
        cout << "createPackExpr() in " << __FILE__
             << " skiping creating restoring expresion because of "
                "!temp_variable && is_C "
             << endl;
      }
      return NULL;
    }
  }
  // reference types do not need copy the value back in any cases
  if (isSgReferenceType(local_unpack_def->get_type()) ||
      isRvalueReference(local_unpack_def->get_type())) {
    if (Outliner::enable_debug) {
      cout << "createPackExpr() in " << __FILE__
           << " skiping creating restoring expresion because of reference type "
              "of C++ "
           << endl;
    }
    return NULL;
  }

  // Liao 10/26/2009, Most of time, using data structure of parameters don't
  // need copy a local variable's value back to its original parameter
  if (Outliner::useStructureWrapper) {
    if (is_Cxx_language()) {
      if (Outliner::enable_debug) {
        cout << "createPackExpr() in " << __FILE__
             << " skiping creating restoring expresion because of "
                "useStructureWrapper && is_Cxx "
             << endl;
      }
      return NULL;
    }
  }

  SgAssignInitializer *local_var_init =
      isSgAssignInitializer(local_unpack_def->get_initializer());
  ROSE_ASSERT(local_var_init);

  // Create the LHS, which derefs the function argument, by
  // copying the original dereference expression.
  //
  SgPointerDerefExp *param_deref_unpack =
      isSgPointerDerefExp(local_var_init->get_operand_i());
  if (param_deref_unpack == NULL) {
    cout << "packing statement is:"
         << local_unpack_def->get_declaration()->unparseToString() << endl;
    cout << "local unpacking stmt's initializer's operand has non-pointer "
            "dereferencing type:"
         << local_var_init->get_operand_i()->class_name() << endl;
    ROSE_ASSERT(param_deref_unpack);
  }

  // Create the RHS, which references the local variable.
  SgScopeStatement *scope = local_unpack_def->get_scope();
  ROSE_ASSERT(scope);
  SgVariableSymbol *local_var_sym =
      isSgVariableSymbol(local_unpack_def->get_symbol_from_symbol_table());
  ROSE_ASSERT(local_var_sym);
  ROSE_ASSERT(local_var_sym->get_declaration() == local_unpack_def);
  ROSE_ASSERT(local_var_sym->get_scope() == scope);

  SgPointerDerefExp *param_deref_pack =
      isSgPointerDerefExp(ASTtools::deepCopy(param_deref_unpack));
  ROSE_ASSERT(param_deref_pack);

  SgVarRefExp *local_var_ref = SageBuilder::buildVarRefExp(local_var_sym);
  ROSE_ASSERT(local_var_ref);

  // Assemble the final assignment expression.
  return SageBuilder::buildAssignOp(param_deref_pack, local_var_ref,
                                    param_deref_pack->get_type());
}

static SgExprStatement *createPackStmt(SgInitializedName *local_unpack_def) {
  if (local_unpack_def == NULL)
    return NULL;

  SgAssignOp *pack_expr = createPackExpr(local_unpack_def);

  if (pack_expr)
    return SageBuilder::buildExprStatement(pack_expr);
  else
    return 0;
}

// Record a binding that the declaration builder has already published. Capture
// analysis must not create a second symbol or move the declaration's scope.
static void recordSymRemap(const SgVariableSymbol *orig_sym,
                           SgInitializedName *name_new, SgScopeStatement *scope,
                           VarSymRemap_t &sym_remap) {
  ROSE_ASSERT(orig_sym != nullptr && name_new != nullptr && scope != nullptr);
  auto *symbol =
      isSgVariableSymbol(scope->find_symbol_from_declaration(name_new));
  SgSymbolTable *table = scope->get_symbol_table();
  if (symbol == nullptr || table == nullptr || symbol == orig_sym ||
      symbol->get_declaration() != name_new || name_new->get_scope() != scope ||
      symbol->get_parent() != table || !table->exists(symbol) ||
      !sym_remap.emplace(orig_sym, symbol).second) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[symbol-remap-publication]: "
            "source=%p generated-name=%p scope=%p symbol=%p table=%p has "
            "no unique exact generated identity\n",
            static_cast<const void *>(orig_sym), static_cast<void *>(name_new),
            static_cast<void *>(scope), static_cast<void *>(symbol),
            static_cast<void *>(table));
    ROSE_ABORT();
  }
}

static void recordSymRemap(const SgVariableSymbol *orig_sym,
                           SgVariableDeclaration *new_decl,
                           SgScopeStatement *scope, VarSymRemap_t &sym_remap) {
  if (orig_sym && new_decl) {
    SgInitializedNamePtrList &vars = new_decl->get_variables();
    ROSE_ASSERT(vars.size() == 1);
    for (SgInitializedNamePtrList::iterator i = vars.begin(); i != vars.end();
         ++i)
      recordSymRemap(orig_sym, *i, scope, sym_remap);
  }
}

struct CheckedCastSnapshot {
  SgCastExp *cast;
  SgCastExp::cast_type_enum source_surface;
  SgCastExp::semantic_conversion_kind_enum semantic_conversion;
  SgCastExp::value_category_enum value_category;
  SgType *result_type;
  SgTypePtrList base_path;
};

static SgType *removeExactReferenceLayer(SgType *type) {
  if (SgReferenceType *reference = isSgReferenceType(type))
    return reference->get_base_type();
  if (SgRvalueReferenceType *reference = isSgRvalueReferenceType(type))
    return reference->get_base_type();
  return type;
}

static void validateCheckedCasts(SgNode *root, const char *phase) {
  ROSE_ASSERT(root != NULL);
  RoseAst ast(root);
  for (RoseAst::iterator current = ast.begin(); current != ast.end();
       ++current) {
    if (SgCastExp *cast = isSgCastExp(*current)) {
      cast->validate_semantic_conversion();
      if (cast->get_operand() == NULL ||
          cast->get_operand()->get_parent() != cast) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[checked-cast-owner]: %s cast=%p has "
                "no exclusively owned operand\n",
                phase, static_cast<void *>(cast));
        ROSE_ABORT();
      }
    }
  }
}

static std::vector<CheckedCastSnapshot>
captureEnclosingCheckedCasts(SgExpression *expression) {
  ROSE_ASSERT(expression != NULL);
  std::vector<CheckedCastSnapshot> snapshots;
  std::set<SgNode *> visited;
  for (SgNode *current = expression->get_parent(); current != NULL;
       current = current->get_parent()) {
    if (!visited.insert(current).second) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[checked-cast-owner]: expression=%p has "
              "a cycle in its enclosing owner chain\n",
              static_cast<void *>(expression));
      ROSE_ABORT();
    }
    if (SgCastExp *cast = isSgCastExp(current)) {
      cast->validate_semantic_conversion();
      snapshots.push_back({cast, cast->get_cast_type(),
                           cast->get_semantic_conversion_kind(),
                           cast->get_value_category(), cast->get_type(),
                           cast->get_conversion_base_path()});
    }
    if (isSgStatement(current) != NULL)
      break;
  }
  return snapshots;
}

static void validateEnclosingCheckedCasts(
    const std::vector<CheckedCastSnapshot> &snapshots) {
  for (const CheckedCastSnapshot &snapshot : snapshots) {
    SgCastExp *cast = snapshot.cast;
    if (cast == NULL || cast->get_cast_type() != snapshot.source_surface ||
        cast->get_semantic_conversion_kind() != snapshot.semantic_conversion ||
        cast->get_value_category() != snapshot.value_category ||
        cast->get_type() != snapshot.result_type ||
        cast->get_conversion_base_path() != snapshot.base_path) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[checked-cast-remap]: cast=%p changed "
              "source surface, semantic conversion, value category, result "
              "type, or checked base path during variable remapping\n",
              static_cast<void *>(cast));
      ROSE_ABORT();
    }
    cast->validate_semantic_conversion();
  }
}

static void requireExactVarRefRetargetTypes(
    SgVarRefExp *reference, SgVariableSymbol *replacement,
    const Outliner::OutlinedLocalTypeTemplatePlan &local_type_plan,
    SgCopyHelp &type_bindings) {
  SgVariableSymbol *original =
      reference != NULL ? reference->get_symbol() : NULL;
  SgInitializedName *original_declaration =
      original != NULL ? original->get_declaration() : NULL;
  SgInitializedName *replacement_declaration =
      replacement != NULL ? replacement->get_declaration() : NULL;
  SgType *original_declared_type =
      original_declaration != NULL ? original_declaration->get_type() : NULL;
  SgType *replacement_declared_type = replacement_declaration != NULL
                                          ? replacement_declaration->get_type()
                                          : NULL;
  SgType *original_reference_type =
      reference != NULL ? reference->get_type() : NULL;
  const bool exact_c_array_parameter_decay = isExactCArrayParameterDecay(
      removeExactReferenceLayer(original_reference_type),
      removeExactReferenceLayer(replacement_declared_type));
  const Outliner::OutlinedLocalTypeTemplateEntry *local_type_entry =
      findLocalTypeTemplateEntry(local_type_plan, original_declaration);
  const bool exact_local_type_template_retarget =
      local_type_entry != NULL &&
      removeExactReferenceLayer(replacement_declared_type) ==
          local_type_entry->defining_parameter_type;
  if (reference == NULL || original == NULL || replacement == NULL ||
      original_declaration == NULL || replacement_declaration == NULL ||
      original_declared_type == NULL || replacement_declared_type == NULL ||
      original_reference_type != original_declared_type ||
      replacement->get_type() != replacement_declared_type ||
      (!exact_c_array_parameter_decay && !exact_local_type_template_retarget &&
       !SageInterface::isTypeOrCopy(
           removeExactReferenceLayer(original_reference_type),
           removeExactReferenceLayer(replacement_declared_type)) &&
       removeExactReferenceLayer(SageInterface::materializeTypeWithCopyMap(
           original_reference_type, type_bindings)) !=
           removeExactReferenceLayer(replacement_declared_type))) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[var-ref-remap-type]: reference=%p "
            "original-symbol=%p replacement-symbol=%p does not preserve one "
            "exact declared/referenced type (apart from an explicit C++ "
            "reference alias layer)\n",
            static_cast<void *>(reference), static_cast<void *>(original),
            static_cast<void *>(replacement));
    ROSE_ABORT();
  }
}

// The handler list of a try block, the hidden variables of a range-based for
// loop and auxiliary declarations, such as the variable that holds a compound
// literal, are never written themselves. The body of a lambda is written.
static bool hasNoText(SgLocatedNode *node) {
  if (isSgCatchStatementSeq(node) ||
      (isSgRangeBasedForStatement(node->get_parent()) &&
       SageInterface::hasSemanticOnlyFrontendSourcePosition(node)))
    return true;
  return SageInterface::getEnclosingNode<SgAuxiliaryDeclarationList>(node) &&
         !SageInterface::getStatementHoldingLambda(node);
}

// ===========================================================
//! Fixes up references in a block to point to alternative symbols.
// based on an existing symbol-to-symbol map
// Also called variable substitution or variable replacement
static void remapVarSyms(
    const VarSymRemap_t &vsym_remap,    // regular shared variables
    const VarSymRemap_t &private_remap, // variables using private copies
    SgBasicBlock *b,
    const Outliner::OutlinedLocalTypeTemplatePlan &local_type_plan,
    SgCopyHelp &type_bindings) {
  validateCheckedCasts(b, "before variable remapping");

  std::map<const SgInitializedName *, SgVariableSymbol *> remap_by_decl;
  for (VarSymRemap_t::const_iterator i = vsym_remap.begin();
       i != vsym_remap.end(); ++i) {
    const SgVariableSymbol *orig_sym = i->first;
    SgVariableSymbol *new_sym = i->second;
    ASSERT_not_null(orig_sym);
    ASSERT_not_null(new_sym);

    const SgInitializedName *orig_decl = orig_sym->get_declaration();
    ASSERT_not_null(orig_decl);

    const std::pair<
        std::map<const SgInitializedName *, SgVariableSymbol *>::iterator, bool>
        declaration_remap = remap_by_decl.emplace(orig_decl, new_sym);
    if (!declaration_remap.second &&
        declaration_remap.first->second != new_sym) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[var-ref-remap-identity]: declaration=%p "
              "maps to more than one replacement symbol\n",
              static_cast<const void *>(orig_decl));
      ROSE_ABORT();
    }
  }

  auto findRegularRemap = [&](SgVarRefExp *ref_orig) -> SgVariableSymbol * {
    ROSE_ASSERT(ref_orig != NULL);
    SgVariableSymbol *ref_sym = ref_orig->get_symbol();
    ASSERT_not_null(ref_sym);

    VarSymRemap_t::const_iterator ref_new = vsym_remap.find(ref_sym);
    if (ref_new != vsym_remap.end())
      return ref_new->second;

    SgInitializedName *ref_decl = ref_sym->get_declaration();
    ASSERT_not_null(ref_decl);

    std::map<const SgInitializedName *, SgVariableSymbol *>::const_iterator
        decl_match = remap_by_decl.find(ref_decl);
    if (decl_match != remap_by_decl.end())
      return decl_match->second;

    return NULL;
  };

  auto clearQualification = [](SgVarRefExp *var_ref) {
    ROSE_ASSERT(var_ref != NULL);
    var_ref->set_name_qualification_length(0);
    var_ref->set_global_qualification_required(false);
    var_ref->set_explicit_name_qualification_length(-1);
    var_ref->set_explicit_global_qualification(false);
    var_ref->set_explicit_name_qualification_tokens(SgStringList());
  };

  auto markLocatedRewrite = [b](SgLocatedNode *node) {
    ROSE_ASSERT(node != NULL);
    node->markAsModified();
    // The variable that holds a compound literal is not a part of the source.
    if (isSgVariableDeclaration(node) &&
        isSgAuxiliaryDeclarationList(node->get_parent()))
      return;
    // Rewriting semantic-only frontend structure turns that exact node into a
    // lexical part of the outlined function. Promote it at this producer
    // boundary against the destination body; untouched semantic descendants
    // retain their non-lexical provenance.
    if (SageInterface::hasSemanticOnlyFrontendSourcePosition(node)) {
      if (!hasNoText(node))
        SageInterface::promoteSemanticOnlyNodeToGeneratedOutput(node, b);
    } else {
      node->setTransformation();
    }
  };

  auto propagateTransformationToStatementAncestors = [&markLocatedRewrite](
                                                         SgStatement *stmt) {
    // The source of a lambda is its expression and its body, and not the class
    // and the function in between.
    bool in_closure = false;
    for (SgNode *node = stmt; node != NULL; node = node->get_parent()) {
      if (auto *definition = isSgFunctionDefinition(node))
        in_closure =
            SageInterface::isLambdaFunction(definition->get_declaration());
      if (isSgLambdaExp(node))
        in_closure = false;
      SgStatement *ancestor = isSgStatement(node);
      if (ancestor == NULL || in_closure)
        continue;

      AttachedPreprocessingInfoType *records =
          ancestor->getAttachedPreprocessingInfo();
      if (records != NULL) {
        for (PreprocessingInfo *record : *records) {
          if (record == NULL || !record->has_file_info()) {
            fprintf(stderr,
                    "REX_OUTLINER_INVARIANT[rewritten-preprocessing-owner]: "
                    "statement=%p owns an incomplete preprocessing record\n",
                    static_cast<void *>(ancestor));
            ROSE_ABORT();
          }
          if (record->getOutputPlacement() ==
              PreprocessingInfo::source_position) {
            SageInterface::publishPreprocessingInfoPhysicalOutputOwner(
                record, ancestor);
          }
        }
      }

      ancestor->set_containsTransformation(true);
      ancestor->set_containsTransformationToSurroundingWhitespace(true);
      markLocatedRewrite(ancestor);

      if (isSgFunctionDeclaration(ancestor) != NULL)
        break;
    }
  };

  std::set<SgVarRefExp *> intentionally_retired_references;
  std::vector<SgExpression *> retired_original_expression_trees;
  std::vector<SgVarRefExp *> retired_replaced_references;

  auto detachReplacedReference = [&](SgVarRefExp *original,
                                     SgExpression *replacement,
                                     SgNode *exactOwner) {
    if (original == NULL || replacement == NULL || exactOwner == NULL ||
        original->get_parent() != NULL ||
        replacement->get_parent() != exactOwner) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[var-ref-remap-retirement]: "
              "original=%p replacement=%p owner=%p did not complete one "
              "exact replacement transaction\n",
              static_cast<void *>(original), static_cast<void *>(replacement),
              static_cast<void *>(exactOwner));
      ROSE_ABORT();
    }
    size_t originalEdges = 0;
    size_t replacementEdges = 0;
    for (const auto &edge : exactOwner->returnDataMemberPointers()) {
      originalEdges += edge.first == original ? 1 : 0;
      replacementEdges += edge.first == replacement ? 1 : 0;
    }
    if (originalEdges != 0 || replacementEdges != 1) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[var-ref-remap-retirement]: "
              "original=%p has %zu owner edges and replacement=%p has %zu "
              "instead of zero and one\n",
              static_cast<void *>(original), originalEdges,
              static_cast<void *>(replacement), replacementEdges);
      ROSE_ABORT();
    }
    retired_replaced_references.push_back(original);
  };

  auto dropOriginalExpressionTreesInAncestors = [&](SgNode *node) {
    for (SgNode *ancestor = node; ancestor != NULL;
         ancestor = ancestor->get_parent()) {
      if (SgExpression *expr = isSgExpression(ancestor)) {
        if (SgExpression *source = expr->get_originalExpressionTree()) {
          if (source->get_parent() != expr) {
            fprintf(stderr,
                    "REX_AST_INVARIANT[original-expression-provenance]: "
                    "outliner found a source expression without its exact "
                    "owner\n");
            ROSE_ABORT();
          }
          for (SgNode *source_node :
               NodeQuery::querySubTree(source, V_SgVarRefExp)) {
            SgVarRefExp *retired_reference = isSgVarRefExp(source_node);
            ROSE_ASSERT(retired_reference != NULL);
            intentionally_retired_references.insert(retired_reference);
          }
          expr->set_originalExpressionTree(NULL);
          source->set_parent(nullptr);
          retired_original_expression_trees.push_back(source);
          markLocatedRewrite(expr);
        }
      }

      if (isSgStatement(ancestor) != NULL)
        break;
    }
  };

  auto markVarRefRewrite = [&](SgVarRefExp *ref) {
    ROSE_ASSERT(ref != NULL);
    dropOriginalExpressionTreesInAncestors(ref);
    markLocatedRewrite(ref);
    if (SgStatement *stmt = SageInterface::getEnclosingStatement(ref)) {
      markLocatedRewrite(stmt);
      stmt->set_containsTransformationToSurroundingWhitespace(true);
      propagateTransformationToStatementAncestors(stmt);
    }
  };

  auto clearLocalVarRefQualification = [&](SgVarRefExp *ref) {
    ROSE_ASSERT(ref != NULL);

    SgVariableSymbol *symbol = ref->get_symbol();
    if (symbol == NULL || symbol->get_declaration() == NULL)
      return;

    SgInitializedName *decl = symbol->get_declaration();
    if (!SageInterface::isAncestor(b, decl))
      return;
    // The value of a structured binding isn't written in the program.
    if (getEnclosingNode<SgDeclarationScope>(ref) != NULL)
      return;

    SgVariableDeclaration *var_decl =
        isSgVariableDeclaration(decl->get_parent());
    if (var_decl == NULL)
      return;

    SgScopeStatement *scope = var_decl->get_scope();
    if (scope == NULL || isSgGlobal(scope) != NULL ||
        isSgNamespaceDefinitionStatement(scope) != NULL ||
        isSgClassDefinition(scope) != NULL)
      return;

    clearQualification(ref);
    markVarRefRewrite(ref);
  };

  // The variable of a reference stands for the captured one from here on, also
  // in the data environments of the tasks around the reference.
  auto replaceCapturedVariable = [&](SgVarRefExp *ref, SgVariableSymbol *symbol,
                                     size_t dereferences) {
    SgInitializedName *original = ref->get_symbol()->get_declaration();
    SgInitializedName *replacement = symbol->get_declaration();
    dereferences += Outliner::capturedValueDepth(original);
    if (dereferences > 0)
      captured_value_depths[replacement] = dereferences;
    if (this_pointers.count(original) != 0)
      this_pointers.insert(replacement);
    for (SgNode *owner = ref->get_parent(); owner != NULL;
         owner = owner->get_parent()) {
      if (auto *task = isSgOmpTaskStatement(owner)) {
        task->validate_semantic_data_environment();
        for (auto *variables : {&task->get_semantic_firstprivate_variables(),
                                &task->get_semantic_private_variables()})
          std::replace(variables->begin(), variables->end(), original,
                       replacement);
        task->validate_semantic_data_environment();
      }
      if (owner == b)
        break;
    }
  };

  auto retargetVarRefToSymbol = [&](SgVarRefExp *ref,
                                    SgVariableSymbol *symbol) {
    ROSE_ASSERT(ref != NULL);
    ROSE_ASSERT(symbol != NULL);
    requireExactVarRefRetargetTypes(ref, symbol, local_type_plan,
                                    type_bindings);
    replaceCapturedVariable(ref, symbol, 0);
    const std::vector<CheckedCastSnapshot> enclosing_casts =
        captureEnclosingCheckedCasts(ref);

    SgStatement *stmt = SageInterface::getEnclosingStatement(ref);
    SgNode *exact_owner = ref->get_parent();
    const bool can_replace_expression =
        exact_owner != NULL &&
        getEnclosingNode<SgOmpClause>(ref, true) == NULL &&
        getEnclosingNode<SgOmpFlushStatement>(ref, true) == NULL;

    if (can_replace_expression) {
      SgVarRefExp *replacement = SageBuilder::buildVarRefExp(symbol);
      if (replacement == NULL ||
          replacement->get_type() != symbol->get_declaration()->get_type()) {
        fprintf(
            stderr,
            "REX_OUTLINER_INVARIANT[var-ref-remap-type]: replacement "
            "reference does not publish its symbol's exact declared type\n");
        ROSE_ABORT();
      }
      replacement->set_need_paren(ref->get_need_paren());
      dropOriginalExpressionTreesInAncestors(ref);
      clearQualification(ref);
      clearQualification(replacement);
      markLocatedRewrite(replacement);
      if (stmt != NULL) {
        markLocatedRewrite(stmt);
        stmt->set_containsTransformationToSurroundingWhitespace(true);
        propagateTransformationToStatementAncestors(stmt);
      }
      SageInterface::replaceExpression(isSgExpression(ref),
                                       isSgExpression(replacement), true);
      detachReplacedReference(ref, replacement, exact_owner);
      validateEnclosingCheckedCasts(enclosing_casts);
      return;
    }

    ref->set_symbol(symbol);
    clearQualification(ref);
    markVarRefRewrite(ref);
    validateEnclosingCheckedCasts(enclosing_casts);
  };

  auto replaceReference = [&](SgVarRefExp *ref_orig,
                              SgExpression *replacement) {
    const std::vector<CheckedCastSnapshot> enclosing_casts =
        captureEnclosingCheckedCasts(ref_orig);
    SgNode *exact_owner = ref_orig->get_parent();
    // Replacing a reference inside a macro-expanded expression invalidates
    // both legacy original-expression trees and the typed macro invocation
    // surface.  Publish the expanded semantic expression before inserting the
    // dereference so unparsing cannot replay the pre-remap invocation spelling.
    dropOriginalExpressionTreesInAncestors(ref_orig);
    ASTtools::expandMacrosAround(ref_orig);
    if (SgStatement *statement =
            SageInterface::getEnclosingStatement(ref_orig)) {
      markLocatedRewrite(statement);
      statement->set_containsTransformationToSurroundingWhitespace(true);
      propagateTransformationToStatementAncestors(statement);
    }

    // Keep the old node detached (instead of deep-deleting) while iterating
    // over a pre-collected reference list to avoid stale pointer reuse.
    SageInterface::replaceExpression(ref_orig, replacement, true);
    detachReplacedReference(ref_orig, replacement, exact_owner);
    validateEnclosingCheckedCasts(enclosing_casts);
  };

  auto remapToPointerDeref = [&](SgVarRefExp *ref_orig,
                                 SgVariableSymbol *sym_new) {
    ROSE_ASSERT(ref_orig != NULL);
    ROSE_ASSERT(sym_new != NULL);
    if (ref_orig->get_parent() == NULL || sym_new->get_declaration() == NULL ||
        sym_new->get_declaration()->get_type() == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[var-ref-remap-owner]: active reference "
              "or replacement symbol lost its exact structural/type owner\n");
      ROSE_ABORT();
    }

    SgType *replacement_declared_type = sym_new->get_declaration()->get_type();
    SgPointerType *replacement_pointer_type =
        isSgPointerType(replacement_declared_type);
    SgType *replacement_pointee_type =
        replacement_pointer_type != NULL
            ? replacement_pointer_type->get_base_type()
            : NULL;
    SgType *original_value_type =
        removeExactReferenceLayer(ref_orig->get_type());
    if (replacement_pointer_type == NULL || replacement_pointee_type == NULL ||
        (!SageInterface::isTypeOrCopy(original_value_type,
                                      replacement_pointee_type) &&
         removeExactReferenceLayer(SageInterface::materializeTypeWithCopyMap(
             ref_orig->get_type(), type_bindings, false)) !=
             replacement_pointee_type)) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[pointer-deref-remap-type]: reference=%p "
              "replacement-symbol=%p does not preserve one exact pointee/value "
              "type\n",
              static_cast<void *>(ref_orig), static_cast<void *>(sym_new));
      ROSE_ABORT();
    }
    replaceCapturedVariable(ref_orig, sym_new, 1);
    if (Outliner::isClauseVariableName(ref_orig)) {
      ref_orig->set_symbol(sym_new);
      clearQualification(ref_orig);
      return;
    }
    SgVarRefExp *replacement_reference = buildVarRefExp(sym_new);
    if (replacement_reference == NULL ||
        replacement_reference->get_type() != replacement_declared_type) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[pointer-deref-remap-type]: replacement "
              "pointer reference has no exact declared type\n");
      ROSE_ABORT();
    }
    SgPointerDerefExp *deref_exp = SageBuilder::buildPointerDerefExp(
        replacement_reference, replacement_pointee_type);
    if (deref_exp == NULL ||
        deref_exp->get_type() != replacement_pointee_type) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[pointer-deref-remap-type]: generated "
              "dereference has no exact original value type\n");
      ROSE_ABORT();
    }
    deref_exp->set_need_paren(true);

    replaceReference(ref_orig, deref_exp);
  };

  // Find all variable references
  typedef Rose_STL_Container<SgNode *> NodeList_t;
  NodeList_t refs = NodeQuery::querySubTree(b, V_SgVarRefExp);
  // For each of the references ,
  for (NodeList_t::iterator i = refs.begin(); i != refs.end(); ++i) {
    // Reference possibly in need of fix-up.
    SgVarRefExp *ref_orig = isSgVarRefExp(*i);
    ROSE_ASSERT(ref_orig);
    if (intentionally_retired_references.count(ref_orig) != 0) {
      if (SageInterface::isAncestor(b, ref_orig)) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[var-ref-remap-owner]: intentionally "
                "retired reference=%p is still owned by the active body\n",
                static_cast<void *>(ref_orig));
        ROSE_ABORT();
      }
      continue;
    }
    if (ref_orig->get_parent() == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[var-ref-remap-owner]: untracked "
              "reference=%p became detached during variable remapping\n",
              static_cast<void *>(ref_orig));
      ROSE_ABORT();
    }
    // The outlined function has a name of its own.  The region keeps the name
    // of the function that it was written in.
    SgInitializedName *name = ref_orig->get_symbol()->get_declaration();
    if (name->get_is_predefined_identifier() &&
        !SageInterface::isAncestor(b, name)) {
      if (auto *value = isSgAssignInitializer(name->get_initptr()))
        replaceReference(ref_orig,
                         SageInterface::copyExpression(value->get_operand()));
      continue;
    }
    if (!ASTtools::requiresVariableCapture(ref_orig))
      continue;
    clearLocalVarRefQualification(ref_orig);

    // Search for a symbol which need to be replaced.
    SgVariableSymbol *regular_remap = findRegularRemap(ref_orig);
    VarSymRemap_t::const_iterator ref_private =
        private_remap.find(ref_orig->get_symbol());

    // a variable could be both a variable needing passing original value and
    // private variable such as OpenMP firstprivate, lastprivate and reduction
    // variable For variable substitution, private remap has higher priority
    // remapping private variables
    if (ref_private != private_remap.end()) {
      // get the replacement variable
      SgVariableSymbol *sym_new = ref_private->second;
      // Do the replacement
      retargetVarRefToSymbol(ref_orig, sym_new);
    } else if (regular_remap !=
               NULL) // Needs replacement, regular shared variables
    {
      SgVariableSymbol *sym_new = regular_remap;
      SgInitializedName *replacement_declaration =
          sym_new != NULL ? sym_new->get_declaration() : NULL;
      SgType *replacement_type = replacement_declaration != NULL
                                     ? replacement_declaration->get_type()
                                     : NULL;
      SgType *original_value_type =
          removeExactReferenceLayer(ref_orig->get_type());
      SgType *replacement_value_type =
          removeExactReferenceLayer(replacement_type);
      SgPointerType *replacement_pointer = isSgPointerType(replacement_type);
      const bool exact_c_array_parameter_decay = isExactCArrayParameterDecay(
          original_value_type, replacement_value_type);
      const Outliner::OutlinedLocalTypeTemplateEntry *local_type_entry =
          findLocalTypeTemplateEntry(local_type_plan,
                                     ref_orig->get_symbol()->get_declaration());
      const bool exact_local_type_template_retarget =
          local_type_entry != NULL &&
          replacement_value_type == local_type_entry->defining_parameter_type;

      // The replacement declaration's type is the complete remapping policy.
      // A same-value declaration (including one explicit C++ reference alias
      // layer) is retargeted directly.  A pointer parameter whose pointee is
      // the original value is dereferenced.  Language and command-line modes
      // cannot override either typed relationship.
      // The outlined body names a typedef it cannot otherwise reach, such as
      // a private member typedef, through a local alias
      // (prepareLocalTypedefAliases).  The replacement then has the original
      // type as bound to those aliases.
      SgType *bound_value_type =
          original_value_type != NULL
              ? removeExactReferenceLayer(
                    SageInterface::materializeTypeWithCopyMap(
                        ref_orig->get_type(), type_bindings, false))
              : NULL;
      if (exact_local_type_template_retarget) {
        retargetVarRefToSymbol(ref_orig, sym_new);
      } else if (SageInterface::isTypeOrCopy(original_value_type,
                                             replacement_value_type) ||
                 (bound_value_type != NULL &&
                  bound_value_type == replacement_value_type)) {
        retargetVarRefToSymbol(ref_orig, sym_new);
      } else if (exact_c_array_parameter_decay) {
        // C and C++ adjust an array parameter to a pointer to its element type.
        // The outlined declaration publishes that exact adjusted type, so the
        // body reference must bind directly to the parameter; adding another
        // dereference would change the original array expression semantics.
        retargetVarRefToSymbol(ref_orig, sym_new);
      } else if (replacement_pointer != NULL &&
                 (SageInterface::isTypeOrCopy(
                      original_value_type,
                      replacement_pointer->get_base_type()) ||
                  bound_value_type == replacement_pointer->get_base_type())) {
        remapToPointerDeref(ref_orig, sym_new);
      } else {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[var-ref-remap-type]: reference=%p "
                "original-symbol=%p name=%s original-type=%p/%s "
                "replacement-symbol=%p name=%s replacement-type=%p/%s "
                "replacement-base=%p/%s equivalent-value=%d "
                "equivalent-base=%d has neither the original exact value "
                "type nor a pointer to that type\n",
                static_cast<void *>(ref_orig),
                static_cast<void *>(ref_orig->get_symbol()),
                ref_orig->get_symbol()->get_name().str(),
                static_cast<void *>(original_value_type),
                original_value_type != NULL
                    ? original_value_type->class_name().c_str()
                    : "<null>",
                static_cast<void *>(sym_new), sym_new->get_name().str(),
                static_cast<void *>(replacement_value_type),
                replacement_value_type != NULL
                    ? replacement_value_type->class_name().c_str()
                    : "<null>",
                static_cast<void *>(replacement_pointer != NULL
                                        ? replacement_pointer->get_base_type()
                                        : NULL),
                replacement_pointer != NULL &&
                        replacement_pointer->get_base_type() != NULL
                    ? replacement_pointer->get_base_type()->class_name().c_str()
                    : "<null>",
                original_value_type != NULL && replacement_value_type != NULL &&
                        SageInterface::isEquivalentType(original_value_type,
                                                        replacement_value_type)
                    ? 1
                    : 0,
                original_value_type != NULL && replacement_pointer != NULL &&
                        replacement_pointer->get_base_type() != NULL &&
                        SageInterface::isEquivalentType(
                            original_value_type,
                            replacement_pointer->get_base_type())
                    ? 1
                    : 0);
        ROSE_ABORT();
      }
    } // find an entry
  } // for every refs

  for (SgExpression *retired_tree : retired_original_expression_trees)
    SageInterface::discardAST(retired_tree);
  for (SgVarRefExp *retired_reference : retired_replaced_references) {
    SageInterface::deleteAST(
        retired_reference,
        SageInterface::DeleteAstMode::kSkipExternalReferences);
  }
  validateCheckedCasts(b, "after variable remapping");
}

static void variableHandling(
    SgBasicBlock *region, // the block to be outlined
    const ASTtools::VarSymSet_t
        &syms, // all variables passed to the outlined function: //regular
               // (shared) parameters?
    const ASTtools::VarSymSet_t
        &pdSyms, // those must use pointer dereference: use pass-by-reference
    const std::set<SgInitializedName *>
        &restoreVars, // variables to be restored after variable cloning
    SgClassDeclaration
        *struct_decl, // an optional struct wrapper for all variables
    const OutlinedFunctionParameterPlan &parameter_plan,
    const Outliner::OutlinedLocalTypeTemplatePlan &local_type_template_plan,
    SgCopyHelp &type_bindings, SgStatement *type_dependency_tail,
    SgFunctionDeclaration *func) // the outlined function
{
  VarSymRemap_t sym_remap; // variable remapping for regular(shared) variables:
                           // all passed by reference using pointer types?
  VarSymRemap_t private_remap; // variable remapping for
                               // private/firstprivate/reduction variables
  ROSE_ASSERT(func);
  SgFunctionParameterList *params = func->get_parameterList();
  if (params == NULL || params != parameter_plan.definition_parameters) {
    fprintf(stderr, "REX_OUTLINER_INVARIANT[function-signature-use]: variable "
                    "handling did not receive the published parameter plan\n");
    ROSE_ABORT();
  }
  SgFunctionDefinition *def = func->get_definition();
  ROSE_ASSERT(def);
  SgBasicBlock *body = def->get_body();
  ROSE_ASSERT(body);

  // Place in which to put new outlined variable symbols.
  SgScopeStatement *args_scope = isSgScopeStatement(body);
  ROSE_ASSERT(args_scope);

  int counter = 0;
  SgInitializedName *parameter1 = NULL; // the wrapper parameter
  SgVariableDeclaration *local_var_decl = NULL;

  if (!Outliner::enable_classic && Outliner::useParameterWrapper) {
    parameter1 = parameter_plan.wrapper_parameter;
    ROSE_ASSERT(parameter1 != nullptr && parameter1->get_parent() == params);
  }
  const std::set<const SgInitializedName *> captured_variables =
      ASTtools::capturedVariables(body);

  for (ASTtools::VarSymSet_t::const_reverse_iterator i = syms.rbegin();
       i != syms.rend(); ++i) {
    const SgInitializedName *i_name = (*i)->get_declaration();
    ROSE_ASSERT(i_name);
    const SgVariableSymbol *sym = isSgVariableSymbol(*i);

    bool use_orig_type = false;
    if (pdSyms.find(sym) ==
        pdSyms.end()) // not a variable to use AddressOf, then it should be a
                      // variable using its original type
      use_orig_type = true;
    SgInitializedName *p_init_name = NULL;
    // Case 1: using a wrapper for all variables
    //   two choices: array of pointers (default)  vs. structure
    if (!Outliner::enable_classic &&
        Outliner::useParameterWrapper) // Liao 3/26/2013. enable_classic
                                       // overrules useParameterWrapper
                                       //   if (Outliner::useParameterWrapper)
    {
      p_init_name = parameter1; // set the source parameter to the wrapper
    } else { // case 3: use a parameter for each variable, the default case and
             // the classic case
      const auto planned_parameter = parameter_plan.direct_parameters.find(sym);
      if (planned_parameter == parameter_plan.direct_parameters.end()) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[function-signature-use]: captured "
                "symbol is absent from the published parameter plan\n");
        ROSE_ABORT();
      }
      p_init_name = planned_parameter->second;
      const auto planned_syntax_parameter =
          parameter_plan.direct_syntax_parameters.find(sym);
      const OutlinedFuncParam_t expected_parameter = createParam(
          region, i_name, parameter_plan.types_in_signature, use_orig_type);
      if (p_init_name == NULL || p_init_name->get_parent() != params ||
          planned_syntax_parameter ==
              parameter_plan.direct_syntax_parameters.end() ||
          planned_syntax_parameter->second == NULL ||
          planned_syntax_parameter->second->get_parent() !=
              parameter_plan.syntax_parameters ||
          p_init_name->get_name() != SgName(expected_parameter.name) ||
          !SageInterface::isTypeOrCopy(expected_parameter.semantic_type,
                                       p_init_name->get_type()) ||
          planned_syntax_parameter->second->get_name() !=
              SgName(expected_parameter.name) ||
          !SageInterface::isTypeOrCopy(
              expected_parameter.source_type != NULL
                  ? expected_parameter.source_type
                  : expected_parameter.semantic_type,
              planned_syntax_parameter->second->get_type())) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[function-signature-use]: captured "
                "symbol does not match its published exact parameter\n");
        ROSE_ABORT();
      }
    }

    // step 2. Create unpacking/unwrapping statements, also record variables to
    // be replaced
    // ----------------------------------------
    // The parameter plan, not the selected wrapper/unpack layout, defines
    // whether a capture denotes an address-backed value.  Gating this identity
    // on temp-variable or structure-wrapper modes produced pointer locals whose
    // body references were retargeted directly instead of dereferenced.
    const SgVariableSymbol *i_sym =
        isSgVariableSymbol(i_name->get_symbol_from_symbol_table());
    if (i_sym == NULL || i_sym != sym) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[pointer-deref-plan]: captured "
              "declaration=%p has no exact source symbol=%p\n",
              static_cast<const void *>(i_name),
              static_cast<const void *>(sym));
      ROSE_ABORT();
    }
    const bool isPointerDeref = pdSyms.find(i_sym) != pdSyms.end();

    if (Outliner::isArrayBound(i_name)) {
      auto *copy = isSgVariableSymbol(type_bindings.get_copiedNodeMap().at(
          const_cast<SgVariableSymbol *>(i_sym)));
      recordSymRemap(*i, copy->get_declaration(), args_scope, sym_remap);
      continue;
    }
    if (Outliner::enable_classic &&
        (!isPointerDeref || captured_variables.count(i_name) == 0))
    // classic methods use parameters directly, no unpacking is needed
    {
      // Parameter spelling is not declaration identity. Even a same-type,
      // same-name direct parameter must explicitly replace the captured source
      // symbol; relying on later name lookup leaves references bound to a
      // detached source declaration. Pointer parameters use the same exact map
      // and are rewritten through the typed dereference path below.
      recordSymRemap(*i, p_init_name, func->get_definition(), sym_remap);
    } else { // create unwrapping statements from parameters/ or the array
             // parameter for pointers
      const Outliner::OutlinedLocalTypeTemplateEntry *local_type_entry =
          findLocalTypeTemplateEntry(local_type_template_plan, i_name);
      local_var_decl = createUnpackDecl(
          p_init_name, counter, isPointerDeref, i_name, struct_decl, body,
          local_type_entry != NULL ? local_type_entry->defining_parameter_type
                                   : NULL,
          type_bindings);
      ROSE_ASSERT(local_var_decl);

      if (type_dependency_tail != nullptr)
        insertStatementAfter(type_dependency_tail, local_var_decl);
      else
        prependStatement(local_var_decl, body);
      nameFunctionTypes(local_var_decl);

      // regular and shared variables used the first local declaration
      recordSymRemap(*i, local_var_decl, args_scope, sym_remap);
    }

    // step 3. Create and insert companion re-pack statement in the end of the
    // function body
    // ----------------------------------------
    SgInitializedName *local_var_init = NULL;
    if (local_var_decl != NULL) {
      SgInitializedNamePtrList &local_vars = local_var_decl->get_variables();
      ROSE_ASSERT(local_vars.size() == 1);
      local_var_init = local_vars.front();
    }

    if (!Outliner::enable_classic)
      ROSE_ASSERT(local_var_init != NULL);

    // Only generate restoring statement for non-pointer dereferencing cases
    // if temp variable mode is enabled
    if (Outliner::temp_variable) {
      if (!isPointerDeref) {
        if (restoreVars.find(const_cast<SgInitializedName *>(i_name)) !=
            restoreVars.end()) {
          if (Outliner::enable_debug && local_var_init != NULL)
            cout << "Generating restoring statement for non-read-only variable:"
                 << local_var_init->unparseToString() << endl;

          SgExprStatement *pack_stmt = createPackStmt(local_var_init);
          if (pack_stmt)
            appendStatement(pack_stmt, body);
        } else {
          if (Outliner::enable_debug && local_var_init != NULL)
            cout << "skipping a read-only variable for restoring its value:"
                 << local_var_init->unparseToString() << endl;
        }
      } else {
        if (Outliner::enable_debug && local_var_init != NULL)
          cout << "skipping a variable using pointer-dereferencing for "
                  "restoring its value:"
               << local_var_init->unparseToString() << endl;
      }
    } else {
      // TODO: why do we have this packing statement at all if no variable
      // cloning is used??
      SgExprStatement *pack_stmt = createPackStmt(local_var_init);
      if (pack_stmt) {
        appendStatement(pack_stmt, body);
        cerr << "Error: createPackStmt() is called while "
                "Outliner::temp_variable is false!"
             << endl;
        ROSE_ABORT();
      }
    }
    counter++;
  } // end for

  // variable substitution
  remapVarSyms(sym_remap, private_remap, body, local_type_template_plan,
               type_bindings);
}

// Does a template parameter replace a type that the declarator writes?
static bool replacesDeclarator(SgType *type, const SgCopyHelp &bindings) {
  const auto &types = bindings.get_copiedNodeMap();
  while (type != nullptr) {
    SgType *part = nullptr;
    if (auto *modified = isSgModifierType(type)) {
      type = modified->get_base_type();
      continue;
    }
    if (auto *pointer = isSgPointerType(type))
      part = pointer->get_base_type();
    else if (auto *reference = isSgReferenceType(type))
      part = reference->get_base_type();
    else if (auto *reference = isSgRvalueReferenceType(type))
      part = reference->get_base_type();
    else if (auto *array = isSgArrayType(type))
      part = array->get_base_type();
    else if (auto *function = isSgFunctionType(type))
      part = function->get_return_type();
    if (part == nullptr)
      return false;
    const auto found = types.find(type);
    if (found != types.end() && isSgTemplateType(found->second) != nullptr)
      return true;
    type = part;
  }
  return false;
}

class OutliningTypeEdgeProjector : public SimpleReferenceToPointerHandler {
public:
  explicit OutliningTypeEdgeProjector(SgCopyHelp &type_bindings)
      : bindings(type_bindings) {}

  void operator()(SgNode *&node, const SgName &, bool) override {
    if (SgType *type = isSgType(node))
      node = SageInterface::materializeTypeWithCopyMap(type, bindings, false);
  }

private:
  SgCopyHelp &bindings;
};

// What a function returns has a new name in the outlined code.
static void renameReturnType(SgFunctionDeclaration *function) {
  auto *name = isSgNonrealType(function->get_orig_return_type()->stripType(
      SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_REFERENCE_TYPE |
      SgType::STRIP_RVALUE_REFERENCE_TYPE | SgType::STRIP_POINTER_TYPE));
  if (name == nullptr)
    return;
  Outliner::forgetWrittenSignature(function);
  // The member of a dependent class needs a keyword.
  if (qualifierOf(isSgNonrealDecl(name->get_declaration())) != nullptr) {
    function->set_source_return_type_elaboration_kind(
        SgFunctionDeclaration::e_source_return_type_elaboration_typename);
    function->set_type_elaboration_required_for_return_type(true);
  }
}

void Outliner::projectTypes(SgNode *root, SgCopyHelp &bindings) {
  OutliningTypeEdgeProjector project(bindings);
  const auto &types = bindings.get_copiedNodeMap();
  auto is_replaced = [&types](SgType *type) {
    const auto found = types.find(type);
    return found != types.end() && found->second != found->first;
  };
  auto stays = [&](SgNode *node) {
    // The declaration of a type that is replaced
    if (auto *alias = isSgTypedefDeclaration(node))
      return is_replaced(alias->get_type());
    if (auto *name = isSgNonrealDecl(node))
      return is_replaced(name->get_type());
    // A pointer to a function that the source selects
    auto *conversion = isSgCastExp(node);
    return conversion != nullptr &&
           conversion->get_semantic_conversion_kind() ==
               SgCastExp::e_semantic_conversion_FunctionToPointerDecay &&
           (isSgFunctionRefExp(conversion->get_operand()) != nullptr ||
            isSgTemplateFunctionRefExp(conversion->get_operand()) != nullptr);
  };
  for (SgNode *node : RoseAst(root)) {
    if (isSgType(node) == nullptr && !stays(node)) {
      auto *variable = isSgInitializedName(node);
      SgType *type = variable != nullptr ? variable->get_type() : nullptr;
      // Only what the source writes has the name of a type in an array's bound.
      const bool is_bound_written =
          variable != nullptr && !replacesDeclarator(type, bindings) &&
          replacesDeclarator(variable->get_cxx_source_type(), bindings);
      node->processDataMemberReferenceToPointers(&project);
      if (is_bound_written) {
        variable->set_type(variable->get_cxx_source_type());
        variable->set_cxx_source_type(nullptr);
      }
      if (type != nullptr && variable->get_type() != type) {
        type = SageInterface::typeForNewOwner(variable->get_type());
        variable->set_type(type);
        if (type->has_source_prototype())
          type->set_parent(variable);
      }
      // Which class a template parameter stands for isn't known.
      if (auto *constructor = isSgConstructorInitializer(node);
          constructor != nullptr && constructor->get_declaration() == nullptr &&
          constructor->get_class_decl() == nullptr)
        constructor->set_associated_class_unknown(true);
      if (auto *function = isSgFunctionDeclaration(node))
        renameReturnType(function);
    }
    if (SgFunctionParameterList *parameters = ASTtools::writtenParameters(node))
      projectTypes(parameters, bindings);
  }
}

// Such a declaration doesn't share its type with others any more.
//   int values[sizeof(Local)], size;  ->  T values; int size;
static void separateReplacedTypes(SgBasicBlock *region,
                                  const SgCopyHelp &bindings) {
  std::vector<SgDeclarationStatement *> declarations;
  for (SgNode *node : RoseAst(region)) {
    auto *group = isSgDeclarationGroupStatement(node);
    if (group == nullptr)
      continue;
    for (SgDeclarationStatement *member : group->get_declarations()) {
      auto *declaration = isSgVariableDeclaration(member);
      auto *alias = isSgTypedefDeclaration(member);
      SgInitializedName *variable = declaration != nullptr
                                        ? declaration->get_variables().front()
                                        : nullptr;
      if (variable != nullptr
              ? replacesDeclarator(variable->get_type(), bindings) ||
                    replacesDeclarator(variable->get_cxx_source_type(),
                                       bindings)
              : alias != nullptr &&
                    replacesDeclarator(alias->get_base_type(), bindings)) {
        declarations.push_back(member);
        break;
      }
    }
  }
  for (SgDeclarationStatement *declaration : declarations)
    ASTtools::separateDeclaration(declaration);
}

// A type can stand for the way in which the source names a declaration.
// Replaces it with the type of the declaration.
class WrittenTypeResolver : public SimpleReferenceToPointerHandler {
public:
  void operator()(SgNode *&node, const SgName &edge, bool) override {
    // The parent of an array's bound is the array type.
    if (SgType *type = isSgType(node); type != nullptr && edge != "parent")
      node = resolve(type);
  }

  static SgType *resolve(SgType *type) {
    if (auto *use = isSgNonrealType(type)) {
      SgDeclarationStatement *target =
          isSgNonrealDecl(use->get_declaration())->get_templateDeclaration();
      if (auto *introduction = isSgUsingDeclarationStatement(target))
        target = introduction->get_declaration();
      // The arguments of a template belong to its name.
      if (isSgTemplateClassDeclaration(target) != nullptr ||
          isSgTemplateTypedefDeclaration(target) != nullptr ||
          dependsOnUnnamedType(target) ||
          Outliner::isCompleteName(isSgNonrealDecl(use->get_declaration())))
        return type;
      if (auto *alias = isSgTypedefDeclaration(target))
        return alias->get_type();
      if (auto *record = isSgClassDeclaration(target))
        return record->get_type();
      if (auto *enumeration = isSgEnumDeclaration(target))
        return enumeration->get_type();
      return type;
    }
    if (auto *function = isSgFunctionType(type)) {
      forgetParameterNames(function);
      return type;
    }
    if (auto *written = isSgPointerMemberType(type)) {
      SgType *pointee = resolve(written->get_base_type());
      SgType *owner = resolve(written->get_class_type());
      auto *member = pointee == written->get_base_type() &&
                             owner == written->get_class_type()
                         ? written
                         : SgPointerMemberType::createType(pointee, owner);
      member->set_source_base_type_qualification_present(false);
      member->set_source_base_type_global_qualification(false);
      member->get_source_base_type_qualification_tokens().clear();
      member->set_source_class_type_qualification_present(false);
      member->set_source_class_type_global_qualification(false);
      member->get_source_class_type_qualification_tokens().clear();
      member->set_source_class_type_is_unqualified_injected_name(false);
      return member;
    }
    SgType *base = nullptr;
    if (auto *pointer = isSgPointerType(type))
      base = pointer->get_base_type();
    else if (auto *reference = isSgReferenceType(type))
      base = reference->get_base_type();
    else if (auto *reference = isSgRvalueReferenceType(type))
      base = reference->get_base_type();
    else if (auto *modified = isSgModifierType(type))
      base = modified->get_base_type();
    else if (auto *array = isSgArrayType(type))
      base = array->get_base_type();
    if (base == nullptr)
      return type;
    SgType *resolved = resolve(base);
    if (resolved == base)
      return type;
    if (isSgPointerType(type))
      return SageBuilder::buildPointerType(resolved);
    if (isSgReferenceType(type))
      return SageBuilder::buildReferenceType(resolved);
    if (isSgRvalueReferenceType(type))
      return SageBuilder::buildRvalueReferenceType(resolved);
    if (auto *array = isSgArrayType(type)) {
      SgExpression *bound = array->get_index();
      return SageBuilder::buildArrayType(
          resolved,
          bound != nullptr ? SageInterface::deepCopy(bound) : nullptr);
    }
    return SageBuilder::buildModifierType(
        resolved, isSgModifierType(type)->get_typeModifier());
  }
};

static SgNonrealDecl *memberOf(SgNonrealDecl *owner, const SgName &name,
                               SgDeclarationStatement *target = nullptr) {
  return isSgNonrealDecl(
      SageBuilder::buildSemanticNonrealType(
          name, owner->get_nonreal_decl_scope(), nullptr, target)
          ->get_declaration());
}

// Names an instance for local types of both the region and the function around
// it, such as `std::pair<Inner, Outer>`, or a member of it. Only the region
// knows `Inner`, and only a parameter stands for `Outer` there.
static SgType *nameMixedType(SgType *type, SgBasicBlock *region,
                             SgCopyHelp &type_bindings) {
  const auto &bound = type_bindings.get_copiedNodeMap();
  if (const auto found = bound.find(type); found != bound.end())
    return isSgType(found->second);
  auto *named = isSgNamedType(type);
  if (named == nullptr || !Outliner::canBeWritten(type) ||
      !namesTypeAround(type, region) || !namesTypeInside(type, region))
    return nullptr;
  SgDeclarationStatement *declaration = named->get_declaration();
  SgNonrealDecl *result = nullptr;
  if (auto *instance = isSgTemplateInstantiationDecl(declaration)) {
    SgTemplateArgumentPtrList arguments;
    for (const SgTemplateArgument *argument :
         instance->get_semanticTemplateArguments()) {
      if (argument->get_type() != nullptr)
        for (SgType *part : argument->get_type()->getInternalTypes())
          nameMixedType(part, region, type_bindings);
      SgTemplateArgument *copy = SageInterface::deepCopy(argument);
      SageInterface::removeSourcePositions(copy);
      copy->set_explicitlySpecified(true);
      Outliner::projectTypes(copy, type_bindings);
      arguments.push_back(copy);
    }
    SgTemplateClassDeclaration *source = instance->get_templateDeclaration();
    result = isSgNonrealDecl(
        SageBuilder::buildSemanticNonrealType(
            source->get_templateName(), source->get_scope(), &arguments, source)
            ->get_declaration());
  } else if (auto *record = isSgClassDefinition(declaration->get_scope())) {
    SgType *owner = nameMixedType(record->get_declaration()->get_type(), region,
                                  type_bindings);
    if (auto *name = isSgNonrealType(owner))
      result = memberOf(isSgNonrealDecl(name->get_declaration()),
                        named->get_name(), declaration);
  }
  if (result == nullptr)
    return nullptr;
  bindType(type, result->get_type(), type_bindings);
  return result->get_type();
}

// Replaces the use of a member or an enumerator by a dependent name.
static void replaceByName(SgExpression *use, SgNonrealDecl *member) {
  ASTtools::expandMacrosAround(use);
  auto *symbol = isSgNonrealSymbol(member->get_symbol_from_symbol_table());
  auto *name = isSgNonrealRefExp(use);
  if (name != nullptr) {
    name->set_symbol(symbol);
  } else {
    const bool is_function = isSgFunctionRefExp(use) != nullptr ||
                             isSgMemberFunctionRefExp(use) != nullptr ||
                             isSgTemplateMemberFunctionRefExp(use) != nullptr;
    name = SageBuilder::buildNonrealRefExp_nfi(symbol);
    name->set_semantic_role(is_function ? SgNonrealRefExp::e_dependent_callable
                                        : SgNonrealRefExp::e_nonreal_reference);
    // The arguments of dependent names have no place in the source.
    if (SageInterface::getEnclosingNode<SgDeclarationScope>(use) != nullptr)
      SageBuilder::initializeSemanticExpressionSourceProvenance(name);
    else
      SageInterface::setOneSourcePositionForTransformation(name);
    // The conversion of a dependent function to a pointer isn't known.
    auto *conversion = isSgCastExp(use->get_parent());
    const bool is_converted =
        conversion != nullptr &&
        conversion->get_semantic_conversion_kind() ==
            SgCastExp::e_semantic_conversion_FunctionToPointerDecay;
    SageInterface::replaceExpression(is_converted ? conversion : use, name);
  }
  // A template argument has the type of its expression.
  if (auto *argument = isSgTemplateArgument(name->get_parent()))
    argument->set_type(name->get_type());
  ASTtools::writeWholeQualifier(name);
}

// Names a template with its written arguments, but not the instance that the
// source uses.
static void forgetInstance(SgNonrealRefExp *name, SgScopeStatement *scope,
                           bool with_keyword) {
  const SgNonrealDecl *known = name->get_symbol()->get_declaration();
  SgTemplateArgumentPtrList arguments;
  for (SgTemplateArgument *argument : name->get_templateArguments()) {
    SgTemplateArgument *copy = SageInterface::deepCopy(argument);
    SageInterface::removeSourcePositions(copy);
    arguments.push_back(copy);
  }
  // Which function template is meant depends on the arguments.
  SgTemplateVariableDeclaration *variable =
      name->get_resolved_variable_declaration();
  SgDeclarationStatement *target =
      variable != nullptr
          ? static_cast<SgDeclarationStatement *>(
                SageInterface::requireCanonicalVariableTemplatePrimary(
                    variable, "outlined template reference"))
          : SageBuilder::buildSemanticNonrealType(known->get_name(), scope,
                                                  nullptr)
                ->get_declaration();
  auto *use = isSgNonrealDecl(SageBuilder::buildSemanticNonrealType(
                                  known->get_name(), scope, &arguments, target)
                                  ->get_declaration());
  use->set_has_template_keyword(with_keyword);
  name->set_symbol(isSgNonrealSymbol(use->get_symbol_from_symbol_table()));
  if (name->get_resolved_function_declaration() != nullptr)
    name->set_semantic_role(SgNonrealRefExp::e_dependent_callable);
  name->set_resolved_function_declaration(nullptr);
  name->set_resolved_variable_declaration(nullptr);
  name->set_is_non_odr_use(false);
}

// With the parameters of the outlined function among its arguments or in the
// type of its object, a name stands for another instance in each instance of
// the function.
static void forgetDependentInstances(SgBasicBlock *region) {
  for (SgNode *node : ASTtools::writtenNodes(region)) {
    auto *name = isSgNonrealRefExp(node);
    if (name == nullptr ||
        (name->get_resolved_function_declaration() == nullptr &&
         name->get_resolved_variable_declaration() == nullptr))
      continue;
    auto *access = isSgBinaryOp(name->get_parent());
    const bool has_object =
        (isSgDotExp(access) != nullptr || isSgArrowExp(access) != nullptr) &&
        access->get_rhs_operand() == name;
    const bool has_dependent_object =
        has_object &&
        Rose::AST::isDependentType(access->get_lhs_operand()->get_type());
    // `std::get<0>(tuple)`
    auto *conversion = isSgCastExp(name->get_parent());
    const SgTemplateArgumentPtrList &arguments = name->get_templateArguments();
    if (has_dependent_object ||
        (conversion != nullptr &&
         Rose::AST::isDependentType(conversion->get_type())) ||
        std::any_of(arguments.begin(), arguments.end(),
                    Rose::AST::isDependentArgument))
      forgetInstance(name, name->get_symbol()->get_declaration()->get_scope(),
                     has_dependent_object);
  }
}

// Is this the conversion of a function to a pointer whose function isn't known?
static bool isUnknownDecay(SgNode *node) {
  auto *conversion = isSgCastExp(node);
  if (conversion == nullptr ||
      conversion->get_semantic_conversion_kind() !=
          SgCastExp::e_semantic_conversion_FunctionToPointerDecay)
    return false;
  auto *name = isSgNonrealRefExp(conversion->get_operand());
  return name != nullptr &&
         name->get_resolved_function_declaration() == nullptr;
}

// Does a constructor convert a value to a type that depends on a parameter?
static bool isUnknownConstruction(SgNode *node) {
  auto *constructor = isSgConstructorInitializer(node);
  if (constructor == nullptr || constructor->get_need_name() ||
      !Rose::AST::isDependentType(constructor->get_expression_type()))
    return false;
  // Here, the type is written in front of the arguments or is deduced.
  SgNode *user = constructor->get_parent();
  auto *cast = isSgCastExp(user);
  return isSgInitializedName(user) == nullptr && isSgNewExp(user) == nullptr &&
         isSgLambdaCapture(user) == nullptr &&
         (cast == nullptr ||
          cast->get_cast_type() != SgCastExp::e_functional_cast);
}

// The source doesn't write the default constructor of a variable, and it isn't
// known if the type depends on a parameter.
static bool hasUnknownDefault(SgNode *node) {
  auto *variable = isSgInitializedName(node);
  auto *constructor = isSgConstructorInitializer(
      variable != nullptr ? variable->get_initializer() : nullptr);
  return constructor != nullptr &&
         constructor->get_args()->get_expressions().empty() &&
         !constructor->get_need_name() &&
         !constructor->get_is_braced_initialized() &&
         !constructor->get_need_parenthesis_after_name() &&
         Rose::AST::isDependentType(variable->get_type());
}

// Which classes are between a class and its base depends on the parameter, too.
static bool isUnknownBaseConversion(SgNode *node) {
  auto *cast = isSgCastExp(node);
  return cast != nullptr && !cast->get_conversion_base_path().empty() &&
         (Rose::AST::isDependentType(cast->get_type()) ||
          Rose::AST::isDependentType(cast->get_operand()->get_type()));
}

static void replaceByOperand(SgCastExp *cast) {
  SgExpression *operand = cast->get_operand();
  SgExpression *placeholder = SageBuilder::buildNullExpression(
      SgNullExpression::e_null_expression_syntactic_absence);
  cast->set_operand(placeholder);
  placeholder->set_parent(cast);
  operand->set_parent(nullptr);
  SageInterface::replaceExpression(cast, operand);
}

static void replaceByArguments(SgConstructorInitializer *constructor) {
  SgExprListExp *arguments = constructor->get_args();
  SgExpression *result = nullptr;
  if (constructor->get_is_braced_initialized()) {
    SgExprListExp *placeholder = SageBuilder::buildExprListExp();
    constructor->set_args(placeholder);
    placeholder->set_parent(constructor);
    arguments->set_parent(nullptr);
    result = SageBuilder::buildAggregateInitializer(
        arguments, constructor->get_expression_type(),
        SgAggregateInitializer::e_aggregate_initializer_source_braced);
  } else {
    SgExpressionPtrList &values = arguments->get_expressions();
    ROSE_ASSERT(!values.empty());
    result = values.front();
    values.erase(values.begin());
    result->set_parent(nullptr);
  }
  SageInterface::replaceExpression(constructor, result);
}

// Like in the source of a template, what converts a value or a function isn't
// known if it depends on a parameter.
static void forgetConversions(SgBasicBlock *region) {
  std::vector<SgNode *> conversions;
  for (SgNode *node : ASTtools::writtenNodes(region))
    if (isUnknownDecay(node) || isUnknownBaseConversion(node) ||
        hasUnknownDefault(node) || isUnknownConstruction(node))
      conversions.push_back(node);
  // Those inside of others come first.
  for (auto next = conversions.rbegin(); next != conversions.rend(); ++next) {
    if (auto *variable = isSgInitializedName(*next)) {
      SgInitializer *constructor = variable->get_initializer();
      variable->set_initializer(nullptr);
      constructor->set_parent(nullptr);
      SageInterface::discardAST(constructor);
    } else if (auto *constructor = isSgConstructorInitializer(*next)) {
      replaceByArguments(constructor);
    } else if (auto *cast = isSgCastExp(*next);
               cast->get_cast_type() == SgCastExp::e_implicit_cast) {
      replaceByOperand(cast);
    } else {
      cast->set_conversion_base_path({});
      cast->set_semantic_conversion_kind(
          SgCastExp::e_semantic_conversion_Dependent);
    }
  }
}

// Is this the value in the declaration of an enumerator, which the tree keeps
// under the name of the enumerator?
static bool isOwnValue(SgValueExp *value) {
  auto *enumerator = isSgInitializedName(value->get_parent()->get_parent());
  return isSgEnumVal(value) != nullptr && enumerator != nullptr &&
         isSgEnumDeclaration(enumerator->get_parent()) != nullptr;
}

// Writes a constant by its value if its source has one of these names, which
// the outlined function doesn't know.
static void writeValues(SgBasicBlock *region,
                        const std::function<bool(SgNode *)> &is_unknown) {
  std::set<SgValueExp *> values;
  for (SgNode *node : ASTtools::writtenNodes(region))
    if (SgValueExp *value = ASTtools::evaluatedConstant(node);
        value != nullptr && !isOwnValue(value) && is_unknown(node))
      values.insert(value);
  SageInterface::DeletionBatch replaced;
  for (SgValueExp *value : values) {
    SgExpression *written = value->get_originalExpressionTree();
    value->set_originalExpressionTree(nullptr);
    written->set_parent(nullptr);
    SageInterface::discardAST(written);
  }
}

static SgNonrealDecl *nameOf(SgNonrealRefExp *use) {
  return use->get_symbol()->get_declaration();
}

static bool isMemberOfObject(SgNonrealRefExp *name) {
  auto *access = isSgBinaryOp(name->get_parent());
  return (isSgDotExp(access) != nullptr || isSgArrowExp(access) != nullptr) &&
         access->get_rhs_operand() == name;
}

static SgNonrealDecl *nameOutsideOfClass(SgNonrealDecl *name,
                                         SgFunctionDeclaration *user) {
  SgNonrealDecl *outside = Outliner::buildDependentName(name, user);
  return outside != nullptr ? outside
                            : Outliner::buildMemberOfEnclosingClass(name, user);
}

// Outside of a class template, its static members and its enumerators are
// dependent names, such as `Outer<T>::function`.
static SgNonrealDecl *nameOutsideOfTemplate(SgNode *node,
                                            SgFunctionDeclaration *user) {
  if (auto *name = isSgNonrealRefExp(node))
    return isMemberOfObject(name) ? nullptr
                                  : nameOutsideOfClass(nameOf(name), user);
  const auto [name, owner] = findMemberName(node);
  SgNonrealDecl *outer =
      owner != nullptr ? Outliner::buildDependentName(owner, user) : nullptr;
  return outer != nullptr ? memberOf(outer, name) : nullptr;
}

// Does an object belong to a class that depends on a template's parameter, or
// is it a member of such an object?
static bool isPartOfDependentObject(SgExpression *object) {
  const std::vector<SgNode *> nodes = ASTtools::writtenNodes(object);
  return std::any_of(nodes.begin(), nodes.end(), [](SgNode *node) {
    auto *expression = isSgExpression(node);
    return expression != nullptr && isSgExprListExp(node) == nullptr &&
           Rose::AST::isDependentType(expression->get_type());
  });
}

// Inside of a class template, the compiler knows which members of its objects
// are templates.
static bool needsTemplateKeyword(SgNonrealRefExp *name) {
  const SgNonrealDecl *declaration = nameOf(name);
  return Outliner::isTemplateId(declaration) &&
         !declaration->get_has_template_keyword() &&
         isPartOfDependentObject(
             isSgBinaryOp(name->get_parent())->get_lhs_operand());
}

static bool isResolved(const SgNonrealRefExp *name) {
  return name->get_resolved_function_declaration() != nullptr ||
         name->get_resolved_variable_declaration() != nullptr;
}

// Names a member of an object outside of the class template.  Clang doesn't
// find the template in a qualifier without all its namespaces if the type of
// the object is dependent.
static void nameMemberOfObject(SgNonrealRefExp *name,
                               SgFunctionDeclaration *user) {
  auto setName = [name](SgNonrealDecl *declaration) {
    ASTtools::expandMacrosAround(name);
    name->set_symbol(
        isSgNonrealSymbol(declaration->get_symbol_from_symbol_table()));
  };
  SgNonrealDecl *known = nameOf(name);
  const bool is_qualified =
      isSgNonrealDecl(Outliner::scopeOwner(known)) != nullptr;
  SgNonrealDecl *outside = nullptr;
  // A name keeps the function that the source selects.
  if (is_qualified && !isResolved(name)) {
    outside = nameOutsideOfClass(known, user);
    if (SgNonrealDecl *from_namespace = Outliner::buildNameFromNamespace(
            outside != nullptr ? outside : known, user)) {
      setName(from_namespace);
      ASTtools::writeWholeQualifier(name, true);
      return;
    }
  }
  if (outside != nullptr) {
    setName(outside);
    ASTtools::writeWholeQualifier(name);
    return;
  }
  if (needsTemplateKeyword(name))
    setName(Outliner::addTemplateKeyword(known));
  if (is_qualified &&
      isPartOfDependentObject(
          isSgBinaryOp(name->get_parent())->get_lhs_operand()) &&
      Outliner::buildNameFromNamespace(known, user) != nullptr)
    ASTtools::writeWholeQualifier(name, true);
}

static void nameTemplateMembers(SgBasicBlock *region) {
  SgFunctionDeclaration *user = getEnclosingFunctionDeclaration(region);
  writeValues(region, [user](SgNode *node) {
    return nameOutsideOfTemplate(node, user) != nullptr;
  });
  for (SgNode *node : ASTtools::writtenNodes(region)) {
    auto *name = isSgNonrealRefExp(node);
    if (SgNonrealDecl *outside = nameOutsideOfTemplate(node, user))
      replaceByName(isSgExpression(node), outside);
    else if (name != nullptr && isMemberOfObject(name))
      nameMemberOfObject(name, user);
  }
}

// The members and enumerators of a type that became a template parameter are
// dependent names, `parameter::name`.
static void
nameMembersOfParameters(SgBasicBlock *region, SgFunctionDeclaration *function,
                        const Outliner::OutlinedLocalTypeTemplatePlan &plan) {
  std::map<SgType *, SgNonrealDecl *> qualifiers;
  for (const Outliner::OutlinedLocalTypeTemplateEntry &entry : plan.entries)
    for (SgType *type : entry.types)
      if (isSgClassType(type) != nullptr || isSgEnumType(type) != nullptr) {
        auto *qualifier = isSgNonrealDecl(
            SageBuilder::buildSemanticNonrealType(
                ASTtools::templateParameterName(entry.parameter),
                function->get_nonreal_decl_scope(), nullptr)
                ->get_declaration());
        qualifier->set_is_template_param(true);
        qualifier->set_template_parameter_depth(0);
        qualifier->set_template_parameter_position(
            static_cast<int>(entry.template_parameter_index));
        qualifier->set_suppress_typename(true);
        qualifiers[type] = qualifier;
      }
  // Types that have such names are template parameters themselves.
  auto find = [&](SgNode *node) {
    return isPartOfType(node) ? qualifiers.end()
                              : qualifiers.find(typeOfOwner(node));
  };
  writeValues(region,
              [&](SgNode *node) { return find(node) != qualifiers.end(); });
  for (SgNode *node : ASTtools::writtenNodes(region)) {
    const auto found = find(node);
    if (found == qualifiers.end())
      continue;
    auto *dependent = isSgNonrealRefExp(node);
    if (dependent != nullptr &&
        dependent->get_explicit_template_argument_list()) {
      forgetInstance(dependent, found->second->get_nonreal_decl_scope(), true);
      ASTtools::writeWholeQualifier(dependent);
      continue;
    }
    const SgName name =
        dependent != nullptr
            ? dependent->get_symbol()->get_declaration()->get_name()
            : findMemberName(node).name;
    replaceByName(isSgExpression(node), memberOf(found->second, name));
  }
}

// Without written qualifiers, name qualification finds those that the new scope
// needs.  A qualifier that begins with the global scope fits everywhere.  Only
// the one in the source leads to members of types without a name, as in
// `decltype(variable)::type`.
void Outliner::forgetWrittenNames(SgNode *root) {
  auto forgetReference = [](auto *use) {
    if (use == nullptr || use->get_explicit_global_qualification() ||
        dependsOnUnnamedType(findMemberName(use).owner))
      return;
    use->set_explicit_name_qualification_length(-1);
    use->set_explicit_name_qualification_tokens(SgStringList());
  };
  auto forgetTypeName = [](auto *use, SgType *type) {
    if (use->get_explicit_global_qualification() || !canBeWritten(type))
      return;
    use->set_explicit_name_qualification_present(false);
    use->set_explicit_name_qualification_tokens(SgStringList());
    use->set_source_type_elaboration_kind(
        SgNonrealDecl::e_source_elaboration_unspecified);
  };
  auto forgetKeyword = [](auto *use) {
    if (use != nullptr && use->get_operand_type() != nullptr &&
        canBeWritten(use->get_operand_type()))
      use->set_source_type_elaboration_kind(
          SgNonrealDecl::e_source_elaboration_unspecified);
  };
  WrittenTypeResolver resolve_types;
  auto forgetArguments =
      [&resolve_types](const SgTemplateArgumentPtrList &arguments) {
        for (SgTemplateArgument *argument : arguments)
          if (!argument->get_source_type_global_qualification()) {
            argument->processDataMemberReferenceToPointers(&resolve_types);
            if (argument->get_type() == nullptr ||
                canBeWritten(argument->get_type()))
              forgetQualifier(argument);
          }
      };
  std::set<SgType *> types;
  for (SgNode *node : ASTtools::writtenNodes(root)) {
    for (const auto &member : node->returnDataMemberPointers())
      collectTypes(isSgType(member.first), types);
    if (isSgNonrealDecl(node))
      continue;
    node->processDataMemberReferenceToPointers(&resolve_types);
    if (auto *name = isSgNonrealRefExp(node))
      forgetArguments(name->get_templateArguments());
    // In a call through an object, the qualifier selects the function.
    if (!isSgDotExp(node->get_parent()) && !isSgArrowExp(node->get_parent())) {
      forgetReference(isSgMemberFunctionRefExp(node));
      forgetReference(isSgVarRefExp(node));
      if (auto *function = isSgTemplateMemberFunctionRefExp(node)) {
        forgetReference(function);
        // The new function can be outside of the class.
        function->set_need_qualifier(true);
      }
      if (auto *name = isSgNonrealRefExp(node))
        writeQualifier(name);
    }
    forgetReference(isSgEnumVal(node));
    forgetReference(isSgFunctionRefExp(node));
    forgetReference(isSgTemplateFunctionRefExp(node));
    if (auto *cast = isSgCastExp(node))
      forgetTypeName(cast, cast->get_source_type());
    if (auto *constructor = isSgConstructorInitializer(node))
      forgetTypeName(constructor, constructor->get_expression_type());
    if (auto *allocation = isSgNewExp(node))
      forgetTypeName(allocation, allocation->get_specified_type());
    forgetKeyword(isSgSizeOfOp(node));
    forgetKeyword(isSgAlignOfOp(node));
    if (auto *variable = isSgInitializedName(node)) {
      if (canBeWritten(variable->get_type())) {
        variable->set_source_type_qualification_present(false);
        variable->set_source_type_global_qualification(false);
        variable->get_source_type_qualification_tokens().clear();
      }
      // Only what a constructor's initializer names and compound literals keep
      // a written type that is the actual one.
      auto *aggregate = isSgAggregateInitializer(variable->get_initializer());
      if (variable->get_cxx_source_type() == variable->get_type() &&
          !isSgCtorInitializerList(variable->get_parent()) &&
          (aggregate == nullptr ||
           aggregate->get_source_form() !=
               SgAggregateInitializer::
                   e_aggregate_initializer_source_compound_literal))
        variable->set_cxx_source_type(nullptr);
    }
    if (auto *alias = isSgTypedefDeclaration(node)) {
      if (canBeWritten(alias->get_base_type())) {
        alias->set_source_base_type_qualification_present(false);
        alias->set_source_base_type_global_qualification(false);
        alias->get_source_base_type_qualification_tokens().clear();
      }
      // A type that the declaration itself defines stays its own.
      auto *named = isSgNamedType(alias->get_base_type());
      if (named != nullptr &&
          !alias->get_typedefBaseTypeContainsDefiningDeclaration())
        alias->set_declaration(named->get_declaration());
    }
    if (auto *function = isSgFunctionDeclaration(node);
        function != nullptr && canBeWritten(function->get_orig_return_type())) {
      function->set_source_return_type_qualification_present(false);
      function->set_source_return_type_global_qualification(false);
      function->get_source_return_type_qualification_tokens().clear();
    }
    if (auto *record = isSgClassDefinition(node))
      for (SgBaseClass *base : record->get_inheritances()) {
        if (!canBeWritten(base->get_source_type()))
          continue;
        base->set_source_type_qualification_present(false);
        base->set_source_type_global_qualification(false);
        base->get_source_type_qualification_tokens().clear();
        base->set_source_type(
            WrittenTypeResolver::resolve(base->get_source_type()));
      }
  }
  // The names inside the arguments of a dependent template-id
  for (SgType *type : types) {
    auto *named = isSgNamedType(type);
    auto *use =
        isSgNonrealDecl(named != nullptr ? named->get_declaration() : nullptr);
    if (use != nullptr)
      forgetArguments(use->get_tpl_args());
    if (auto *function = isSgFunctionType(type))
      forgetParameterNames(function);
  }
}

// =====================================================================

static void moveToFile(Sg_File_Info *position, const Sg_File_Info *file) {
  // Generated nodes have no file yet, or get none.
  if (position == nullptr || position->get_physical_file_id() < 0)
    return;
  position->set_physical_file_id(file->get_physical_file_id());
  position->set_physical_file_occurrence_id(
      file->get_physical_file_occurrence_id());
}

void Outliner::moveToFile(SgNode *tree, const Sg_File_Info *file) {
  for (SgNode *node : NodeQuery::querySubTree(tree, V_SgNode)) {
    ::moveToFile(node->get_startOfConstruct(), file);
    ::moveToFile(node->get_endOfConstruct(), file);
    if (auto *expression = isSgExpression(node))
      ::moveToFile(expression->get_operatorPosition(), file);
    auto *located = isSgLocatedNode(node);
    AttachedPreprocessingInfoType *directives =
        located != nullptr ? located->getAttachedPreprocessingInfo() : nullptr;
    if (directives != nullptr)
      for (PreprocessingInfo *directive : *directives)
        ::moveToFile(directive->get_file_info(), file);
  }
}

// extern int count;  A block of a namespace declares what belongs to the
// namespace.  The same declaration elsewhere names something else.
static void requireDeclarationsOfScope(SgStatement *block,
                                       SgScopeStatement *scope) {
  for (SgNode *node :
       NodeQuery::querySubTree(block, V_SgDeclarationStatement)) {
    auto *declaration = isSgDeclarationStatement(node);
    SgScopeStatement *owner = getLocalExternScope(declaration);
    if (owner == nullptr || SgScopeStatement::isEquivalentScope(owner, scope))
      continue;
    auto *variable = isSgVariableDeclaration(declaration);
    if (variable != nullptr && ASTtools::repeatsDeclarationOfFile(variable))
      continue;
    const Sg_File_Info *position = declaration->get_file_info();
    std::cerr
        << "REX_OUTLINER_UNSUPPORTED[namespace-declaration]: "
        << position->get_physical_filename() << ":"
        << position->get_physical_line() << ": '"
        << (variable != nullptr
                ? getFirstInitializedName(variable)->get_name().getString()
                : SageInterface::get_name(declaration))
        << "' is declared in a block but belongs to a namespace, and the "
           "outlined function doesn't"
        << std::endl;
    ROSE_ABORT();
  }
}

//! Create a function named 'func_name_str', with a parameter list from 'syms'
SgFunctionDeclaration *Outliner::generateFunction(
    SgBasicBlock *s,             // block to be outlined
    const string &func_name_str, // function name provided
    const ASTtools::VarSymSet_t
        &syms, // variables to be passed in/out the outlined function
    const ASTtools::VarSymSet_t
        &pdSyms, // variables to be passed using its address. using pointer
                 // dereferencing (AddressOf() for pass-by-reference), most use
                 // for struct wrapper
    const std::set<SgInitializedName *>
        &restoreVars, // optional information about variables to be restored
                      // after variable clones finish computation
    SgClassDeclaration
        *struct_decl, // an optional wrapper structure for parameters
    SgScopeStatement *scope,
    OutlinedLocalTypeTemplatePlan &local_type_template_plan,
    OutlinedFunctionParameterBindings &parameter_bindings,
    SgFunctionParameterList *leading_parameters) {
  ROSE_ASSERT(parameter_bindings.empty());
  ROSE_ASSERT(s && scope);
  ROSE_ASSERT(isValidOutliningScope(scope));
  requireDeclarationsOfScope(s, scope);

  nameTemplateMembers(s);

  SgName func_name(func_name_str);
  OutlinedFunctionParameterPlan parameter_plan =
      buildOutlinedFunctionParameterPlan(s, syms, pdSyms, leading_parameters);
  SgFunctionParameterList *parameterList = parameter_plan.definition_parameters;

  SgFunctionDeclaration *enclosing_func = getEnclosingFunctionDeclaration(s);
  ROSE_ASSERT(enclosing_func != NULL);

  const SgTemplateParameterPtrList template_params =
      ::outlinedTemplateParameters(enclosing_func, local_type_template_plan);
  // A direct parameter has the type of its variable.
  if (!local_type_template_plan.entries.empty() && Outliner::enable_classic) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[local-type-call-abi]: captured "
            "function-local types require the explicit wrapper ABI so their "
            "exact types are carried only as template arguments\n");
    ROSE_ABORT();
  }
  SgFunctionDeclaration *func = NULL;
  if (!template_params.empty()) {
    func = createTemplateFuncSkeleton(func_name, SgTypeVoid::createType(),
                                      parameter_plan, scope, template_params);
  } else {
    func = createFuncSkeleton(func_name, SgTypeVoid::createType(),
                              parameter_plan, scope);
  }
  ROSE_ASSERT(func);
  bindLocalTypeTemplatePlanToDefinition(func, local_type_template_plan);
  nameMembersOfParameters(s, func, local_type_template_plan);
  if (parameter_plan.has_distinct_source_parameters) {
    ROSE_ASSERT(func->get_parameterList_syntax() ==
                parameter_plan.syntax_parameters);
  }
  validateOutlinedFunctionSignature(func, parameterList);

  // Inherit enclosing function's inline property: avoid linking error when
  // linking multiple .lib files with the outlined functions
  if (OmpSupport::isInlineFunction(enclosing_func)) {
    func->get_functionModifier().setInline();
  }

  bool is_template_func = (isSgTemplateFunctionDeclaration(func) != NULL ||
                           isSgTemplateMemberFunctionDeclaration(func) != NULL);
  if (!is_template_func &&
      (SageInterface::is_Cxx_language() || is_mixed_C_and_Cxx_language())) {
    func->get_declarationModifier().get_storageModifier().setExtern();
    func->set_linkage("C");
  }

  SgBasicBlock *func_body = func->get_definition()->get_body();
  ROSE_ASSERT(func_body != NULL);

  ROSE_ASSERT(func_body->get_statements().empty() == true);
  SgTreeCopy type_bindings;
  for (const OutlinedLocalTypeTemplateEntry &entry :
       local_type_template_plan.entries)
    for (SgType *type : entry.types)
      bindType(type, entry.defining_parameter_type, type_bindings);
  for (SgType *type : collectUsedTypes(s, syms))
    nameMixedType(type, s, type_bindings);
  bindMemberTypes(s, syms, type_bindings);
  prepareLocalTypedefAliases(func, s, syms, type_bindings);
  for (const auto &[type, written] : parameter_plan.types_in_signature)
    if (type_bindings.get_copiedNodeMap().count(type) == 0)
      bindType(type, written, type_bindings);
  bindDeducedTypes(s, syms, type_bindings);
  bindArrayBounds(s, syms, type_bindings);
  for (const SgVariableSymbol *symbol : syms) {
    if (!Outliner::isArrayBound(symbol->get_declaration()))
      continue;
    SgInitializedName *parameter =
        parameter_plan.wrapper_parameter != nullptr
            ? parameter_plan.wrapper_parameter
            : parameter_plan.direct_parameters.at(symbol);
    appendStatement(unpackArrayBound(parameter, symbol, struct_decl, func_body,
                                     type_bindings),
                    func_body);
  }
  SgStatement *type_dependency_tail = func_body->get_statements().empty()
                                          ? nullptr
                                          : func_body->get_statements().back();
  separateReplacedTypes(s, type_bindings);
  Outliner::projectTypes(s, type_bindings);
  forgetDependentInstances(s);
  forgetConversions(s);
  const SgStatementPtrList moved_statements = s->get_statements();
  AttachedPreprocessingInfoType moved_inside_preprocessing;
  SageInterface::cutPreprocessingInfo(s, PreprocessingInfo::inside,
                                      moved_inside_preprocessing);
  SageInterface::moveStatementsBetweenBlocks(s, func_body);

  Sg_File_Info *source_owner_info = s->get_file_info();
  Sg_File_Info *target_owner_info = func_body->get_file_info();
  const bool source_semantic_transfer =
      SageInterface::hasSemanticOnlyFrontendSourcePosition(s);
  const bool source_pending_transformation =
      SageInterface::hasDetachedTransformationSourcePosition(s);
  const bool target_semantic_owner =
      SageInterface::hasSemanticOnlyFrontendSourcePosition(func_body);
  const bool exact_semantic_transfer =
      (source_semantic_transfer || source_pending_transformation) &&
      (target_semantic_owner ||
       (target_owner_info != NULL && !target_owner_info->isShared() &&
        target_owner_info->get_physical_file_id() >= 0));
  if (source_owner_info == NULL || target_owner_info == NULL ||
      source_owner_info->isShared() || target_owner_info->isShared() ||
      (!exact_semantic_transfer &&
       (source_owner_info->get_physical_file_id() < 0 ||
        target_owner_info->get_physical_file_id() < 0))) {
    fprintf(
        stderr,
        "REX_OUTLINER_INVARIANT[moved-body-owner]: source=%p target=%p "
        "does not identify two exact physical owners or one exact "
        "semantic-only transfer (source-info=%p bits=%u file=%d "
        "physical=%d semantic=%d target-info=%p bits=%u file=%d "
        "physical=%d semantic=%d)\n",
        static_cast<void *>(s), static_cast<void *>(func_body),
        static_cast<void *>(source_owner_info),
        source_owner_info != NULL
            ? source_owner_info->get_classificationBitField()
            : 0,
        source_owner_info != NULL ? source_owner_info->get_file_id()
                                  : Sg_File_Info::BAD_FILE_ID,
        source_owner_info != NULL ? source_owner_info->get_physical_file_id()
                                  : Sg_File_Info::BAD_FILE_ID,
        SageInterface::hasSemanticOnlyFrontendSourcePosition(s),
        static_cast<void *>(target_owner_info),
        target_owner_info != NULL
            ? target_owner_info->get_classificationBitField()
            : 0,
        target_owner_info != NULL ? target_owner_info->get_file_id()
                                  : Sg_File_Info::BAD_FILE_ID,
        target_owner_info != NULL ? target_owner_info->get_physical_file_id()
                                  : Sg_File_Info::BAD_FILE_ID,
        SageInterface::hasSemanticOnlyFrontendSourcePosition(func_body));
    ROSE_ABORT();
  }
  for (SgStatement *statement : moved_statements)
    ROSE_ASSERT(statement != nullptr && statement->get_parent() == func_body);
  if (source_pending_transformation && !target_semantic_owner) {
    for (SgStatement *statement : moved_statements)
      SageInterface::publishGeneratedSubtreeOutputOwner(statement, func_body);
  } else if (!source_semantic_transfer && !source_pending_transformation &&
             source_owner_info->get_physical_file_id() !=
                 target_owner_info->get_physical_file_id()) {
    for (SgStatement *statement : moved_statements)
      moveToFile(statement, target_owner_info);
    for (PreprocessingInfo *directive : moved_inside_preprocessing)
      ::moveToFile(directive->get_file_info(), target_owner_info);
  }
  SageInterface::pastePreprocessingInfo(func_body, PreprocessingInfo::inside,
                                        moved_inside_preprocessing);
  preserveMovedNamespaceFunctionBindings(func_body);

  variableHandling(s, syms, pdSyms, restoreVars, struct_decl, parameter_plan,
                   local_type_template_plan, type_bindings,
                   type_dependency_tail, func);
  ROSE_ASSERT(func != NULL);
  validateOutlinedFunctionSignature(func, parameterList);

  ROSE_ASSERT(func->get_definition()->get_body()->get_parent() ==
              func->get_definition());
  validateOutlinedFunctionSignature(func, parameterList);

  parameter_bindings = parameter_plan.direct_parameters;
  return func;
}
