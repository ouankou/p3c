// Files for outlined functions
//
// Everything is outlined in the source file.  At the end, a copy of it keeps
// the outlined functions, and what they need of the source file is declared or
// defined there, too.  The source file only declares the functions.

#include "Outliner.hh"

#include "sage3basic.h"

#include "IncludeDirective.h"
#include "RoseAst.h"
#include "astPostProcessing.h"
#include "fixupCopy.h"
#include "omp_lowering.h"
#include "sageBuilder.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace Rose;
using namespace SageBuilder;
using namespace SageInterface;

namespace {
// The headers of the program itself.  Only their declarations that the source
// file uses are complete in the AST unless p3c writes headers, too.
std::set<std::string> programHeaders(SgSourceFile *file) {
  const SgStringList &all = file->get_frontendIncludeOwnershipPathList();
  std::set<std::string> headers(all.begin(), all.end());
  for (const std::string &header :
       file->get_frontendSystemIncludeOwnershipPathList())
    headers.erase(header);
  if (!headers.empty() && !file->get_unparseHeaderFiles()) {
    std::cerr << "REX_OUTLINER_UNSUPPORTED[excluded-headers]: a separate file "
                 "without the program's headers needs -rose:unparseHeaderFiles"
              << std::endl;
    ROSE_ABORT();
  }
  return headers;
}

// The declarations of the headers are a part of the file now.
void removeIncludes(SgSourceFile *file, const std::set<std::string> &headers) {
  auto resolved = file->get_frontendResolvedIncludeDirectivesMap();
  std::set<PreprocessingInfo *> includes;
  for (const std::string &header : headers) {
    const auto directives = resolved.find(header);
    if (directives == resolved.end())
      continue;
    includes.insert(directives->second.begin(), directives->second.end());
    resolved.erase(directives);
  }
  file->set_frontendResolvedIncludeDirectivesMap(resolved);
  for (SgNode *node : RoseAst(file)) {
    auto *located = isSgLocatedNode(node);
    AttachedPreprocessingInfoType *attached =
        located != nullptr ? located->getAttachedPreprocessingInfo() : nullptr;
    if (attached == nullptr)
      continue;
    const auto first = std::stable_partition(
        attached->begin(), attached->end(), [&](PreprocessingInfo *directive) {
          return includes.count(directive) == 0;
        });
    for (auto directive = first; directive != attached->end(); ++directive)
      delete *directive;
    attached->erase(first, attached->end());
  }
}

// Only its definition tells what such a function returns, so every file needs
// it.  If all are inline, the program has one function and one object for each
// of its static variables.
void defineInline(SgFunctionDeclaration *function) {
  function->get_functionModifier().setInline();
  // Files that only declare it need the definition.
  SageInterface::addGnuAttribute(function, "used");
  function->set_isModified(true);
}

bool needsInlineDefinition(SgFunctionDeclaration *function) {
  return Outliner::hasDeducedReturnType(function) && !isStatic(function) &&
         !function->get_functionModifier().isInline() &&
         !function->get_is_constexpr() &&
         isSgClassDefinition(function->get_parent()) == nullptr &&
         isSgTemplateFunctionDeclaration(function) == nullptr &&
         isSgTemplateMemberFunctionDeclaration(function) == nullptr &&
         !OmpSupport::isInUnnamedNamespace(function);
}

// The classes and functions that a tree uses, by their first declarations
std::set<SgDeclarationStatement *> declarationsUsedIn(SgNode *tree) {
  std::set<SgDeclarationStatement *> used;
  const auto add_type = [&used](SgType *type) {
    if (auto *class_type = isSgClassType(type->stripType()))
      used.insert(
          class_type->get_declaration()->get_firstNondefiningDeclaration());
  };
  const auto add_function = [&used](SgFunctionDeclaration *function) {
    if (function != nullptr)
      used.insert(function->get_firstNondefiningDeclaration());
  };
  for (SgNode *node : NodeQuery::querySubTree(tree, V_SgNode)) {
    if (auto *variable = isSgInitializedName(node))
      add_type(variable->get_type());
    else if (auto *cast = isSgCastExp(node))
      add_type(cast->get_type());
    else if (auto *function = isSgFunctionRefExp(node))
      add_function(function->get_symbol()->get_declaration());
    else if (auto *function = isSgTemplateFunctionRefExp(node))
      add_function(function->get_symbol()->get_declaration());
    else if (auto *name = isSgNonrealRefExp(node))
      add_function(name->get_resolved_function_declaration());
    else if (auto *name = isSgNonrealDecl(node))
      add_function(isSgFunctionDeclaration(name->get_templateDeclaration()));
  }
  return used;
}

// Other files call these functions, so they can't be static or inline.
void makeExternal(SgSourceFile *source,
                  const std::vector<SgFunctionDeclaration *> &functions,
                  bool is_device) {
  std::set<SgDeclarationStatement *> families;
  for (SgFunctionDeclaration *function : functions) {
    families.insert(function->get_firstNondefiningDeclaration());
    // Several source files can have the regions of a header.
    if (!is_device && function->get_functionModifier().isInline())
      SageInterface::addGnuAttribute(function, "weak");
  }
  for (SgNode *node : NodeQuery::querySubTree(source->get_globalScope(),
                                              V_SgFunctionDeclaration)) {
    auto *function = isSgFunctionDeclaration(node);
    if (families.count(function->get_firstNondefiningDeclaration()) == 0)
      continue;
    SgStorageModifier &storage =
        function->get_declarationModifier().get_storageModifier();
    if (storage.isStatic())
      storage.setUnspecified();
    if (!is_device)
      function->get_functionModifier().unsetInline();
  }
}

// Only the file that defines a function needs what makeExternal() adds.
void forgetGeneratedAttributes(SgFunctionDeclaration *function) {
  SgAttributeSpecifierPtrList &attributes =
      function->get_attribute_specifiers();
  const auto first = std::stable_partition(
      attributes.begin(), attributes.end(), [](SgAttributeSpecifier *added) {
        return !added->get_file_info()->isTransformation();
      });
  const std::vector<SgAttributeSpecifier *> forgotten(first, attributes.end());
  attributes.erase(first, attributes.end());
  for (SgAttributeSpecifier *attribute : forgotten) {
    attribute->set_parent(nullptr);
    discardAST(attribute);
  }
}

// Only one file can define an inline function of C that is visible to others.
void declareExternalInlineFunctions(SgSourceFile *file) {
  if (file->get_Cxx_only())
    return;
  const bool is_c89 = file->get_C89_only() || file->get_C90_only();
  std::vector<SgFunctionDeclaration *> inline_functions;
  std::set<SgDeclarationStatement *> external;
  for (SgNode *node : NodeQuery::querySubTree(file->get_globalScope(),
                                              V_SgFunctionDeclaration)) {
    auto *function = isSgFunctionDeclaration(node);
    const bool is_inline = function->get_functionModifier().isInline();
    const bool is_extern =
        function->get_declarationModifier().get_storageModifier().isExtern();
    if (is_inline)
      inline_functions.push_back(function);
    // In C89, extern inline keeps the definition in this file.  Later, one
    // declaration with extern or without inline makes it visible to others.
    if (is_c89 ? is_inline && !is_extern : !is_inline || is_extern)
      external.insert(function->get_firstNondefiningDeclaration());
  }
  for (SgFunctionDeclaration *function : inline_functions)
    if (external.count(function->get_firstNondefiningDeclaration()) != 0 &&
        !SageInterface::isStatic(function))
      function->get_functionModifier().unsetInline();
}

// Remove all declarations of a function or class that nothing uses.
void removeDeclarations(
    const std::vector<SgDeclarationStatement *> &declarations) {
  SgDeclarationStatement *first =
      declarations.front()->get_firstNondefiningDeclaration();
  auto *variable = isSgVariableDeclaration(first);
  SgSymbol *symbol =
      variable != nullptr
          ? SageInterface::getFirstVarSym(variable)
          : first->get_scope()->find_symbol_from_declaration(first);
  ROSE_ASSERT(symbol != nullptr && symbol->get_parent() != nullptr);
  // The symbol can belong to another part of the same namespace.
  isSgScopeStatement(symbol->get_parent()->get_parent())->remove_symbol(symbol);
  SageInterface::discardAST(symbol);
  for (SgDeclarationStatement *declaration : declarations) {
    auto *list = isSgAuxiliaryDeclarationList(declaration->get_parent());
    if (auto *names = isSgDeclarationScope(declaration->get_parent())) {
      auto &names_list = names->getDeclarationList();
      names_list.erase(
          std::find(names_list.begin(), names_list.end(), declaration));
      declaration->set_parent(nullptr);
    } else if (list == nullptr ||
               !SageBuilder::detachAuxiliaryDeclaration(
                   isSgScopeStatement(list->get_parent()), declaration)) {
      SageInterface::removeStatement(declaration);
    }
    Outliner::forgetCaptures(declaration);
    SageInterface::discardAST(declaration);
  }
}

// Templates have instances for the local classes and lambdas of functions, as
// in `std::sort(first, last, [](int x, int y) { return x > y; })`.
void removeInstancesFor(
    SgGlobal *scope,
    const std::vector<SgFunctionDeclaration *> &removed_functions) {
  std::set<SgNode *> removed(removed_functions.begin(),
                             removed_functions.end());
  const auto is_in_removed = [&removed](SgNode *node) {
    while (node != nullptr && removed.count(node) == 0)
      node = node->get_parent();
    return node != nullptr;
  };
  const auto is_removed = [&](SgDeclarationStatement *declaration) {
    return is_in_removed(declaration) ||
           is_in_removed(declaration->get_definingDeclaration());
  };
  const auto is_instance = [&](SgDeclarationStatement *declaration) {
    const auto &arguments = ASTtools::allTemplateArguments(declaration);
    if (std::any_of(arguments.begin(), arguments.end(),
                    [&](const SgTemplateArgument *argument) {
                      return ASTtools::dependsOnDeclaration(argument,
                                                            is_removed);
                    }))
      return true;
    // Friends of an instance aren't instances themselves.
    auto *function = isSgFunctionDeclaration(declaration);
    if (function != nullptr &&
        ASTtools::namesDeclaration(function->get_type(), is_removed))
      return true;
    auto *member = isSgMemberFunctionDeclaration(declaration);
    return member != nullptr &&
           ASTtools::namesDeclaration(
               isSgClassDeclaration(member->get_associatedClassDeclaration())
                   ->get_type(),
               is_removed);
  };
  std::vector<SgDeclarationStatement *> others;
  for (SgNode *node : NodeQuery::querySubTree(scope, V_SgDeclarationStatement))
    if (isSgAuxiliaryDeclarationList(node->get_parent()) != nullptr ||
        isSgNonrealDecl(node) != nullptr)
      others.push_back(isSgDeclarationStatement(node));
  std::map<SgDeclarationStatement *, std::vector<SgDeclarationStatement *>>
      instances;
  // The members of an instance can be templates, and other names depend on
  // their parameters.
  for (bool found = true; found;) {
    found = false;
    std::vector<SgDeclarationStatement *> rest;
    for (SgDeclarationStatement *declaration : others) {
      // An instance of a class owns those of its members.
      if (is_in_removed(declaration))
        continue;
      if (!is_instance(declaration)) {
        rest.push_back(declaration);
        continue;
      }
      removed.insert(declaration);
      instances[declaration->get_firstNondefiningDeclaration()].push_back(
          declaration);
      found = true;
    }
    others.swap(rest);
  }
  for (const auto &[first, declarations] : instances)
    removeDeclarations(declarations);
}

// What the source file doesn't write.  Nothing generates templates: those
// without a position belong to headers, and have instances.
bool isGenerated(const SgDeclarationStatement *declaration) {
  const Sg_File_Info *position = declaration->get_file_info();
  return (position->isTransformation() || position->isCompilerGenerated()) &&
         isSgTemplateFunctionDeclaration(declaration) == nullptr &&
         isSgTemplateClassDeclaration(declaration) == nullptr;
}

// The statement with the next written declaration of a function outside of
// another one.  A friend declaration doesn't make the name visible.
SgStatement *findDeclarationOutside(SgFunctionDeclaration *other,
                                    SgFunctionDeclaration *function,
                                    bool with_friends) {

  for (SgNode *node : NodeQuery::querySubTree(
           SageInterface::getGlobalScope(other), V_SgFunctionDeclaration)) {
    auto *declaration = isSgFunctionDeclaration(node);
    if (declaration == function ||
        declaration->get_firstNondefiningDeclaration() != function ||
        (!with_friends && declaration->get_declarationModifier().isFriend()) ||
        SageInterface::isAncestor(other, declaration) ||

        SageInterface::getEnclosingNode<SgAuxiliaryDeclarationList>(
            declaration) != nullptr)
      continue;
    SgStatement *statement = declaration;
    while (isSgScopeStatement(statement->get_parent()) == nullptr ||
           isSgClassDefinition(statement->get_parent()) != nullptr)
      statement = isSgStatement(statement->get_parent());
    return statement;
  }
  return nullptr;
}

// Does the file or a namespace declare a function outside of other functions?
bool isDeclaredOutside(SgFunctionDeclaration *function) {
  const auto declarations = NodeQuery::querySubTree(
      SageInterface::getGlobalScope(function), V_SgFunctionDeclaration);
  return std::any_of(
      declarations.begin(), declarations.end(), [function](SgNode *node) {
        SgNode *owner = node->get_parent();
        if (isSgDeclarationGroupStatement(owner) != nullptr)
          owner = owner->get_parent();
        return isSgFunctionDeclaration(node)
                       ->get_firstNondefiningDeclaration() == function &&
               (isSgGlobal(owner) != nullptr ||
                isSgNamespaceDefinitionStatement(owner) != nullptr);
      });
}

// They only count in the block that has the declaration, and can name what it
// declares.
void removeDefaultArguments(SgFunctionDeclaration *function) {
  for (SgInitializedName *parameter : function->get_parameterList()->get_args())
    if (SgInitializer *value = parameter->get_initializer()) {
      parameter->set_initializer(nullptr);
      SageInterface::deleteAST(value);
    }
}

// Blocks of a function that the file no longer writes can declare variables and
// functions of the file.  Later declarations refer to these.  The AST can keep
// the function: then only functions that nothing else declares have to move.
void keepDeclarationsOfFile(SgFunctionDeclaration *function, bool is_removed) {
  const bool is_extern_c = isInExternC(function);
  std::vector<SgDeclarationStatement *> declarations;
  // The file doesn't know the typedefs of the function.
  SgTreeCopy types;
  for (SgNode *node :
       NodeQuery::querySubTree(function, V_SgDeclarationStatement)) {
    auto *declaration = isSgDeclarationStatement(node);
    if (auto *alias = isSgTypedefDeclaration(declaration))
      Outliner::bindType(
          alias->get_type(),
          SageInterface::materializeTypeWithCopyMap(
              SageBuilder::typeWithoutPrototype(alias->get_base_type()), types,
              false),
          types);
    if (getLocalExternScope(declaration) == nullptr)
      continue;
    auto *called = isSgFunctionDeclaration(declaration);
    if (called == nullptr
            ? is_removed && isSgVariableDeclaration(declaration) != nullptr
            : called->get_firstNondefiningDeclaration() == called &&
                  (is_removed || is_extern_c || !isDeclaredOutside(called)))
      declarations.push_back(declaration);
  }
  for (SgDeclarationStatement *declaration : declarations) {
    SgScopeStatement *scope = getLocalExternScope(declaration);
    if (isSgDeclarationGroupStatement(declaration->get_parent()) != nullptr)
      ASTtools::separateDeclaration(declaration);
    auto *called = isSgFunctionDeclaration(declaration);
    // Every call is in the scope of a written declaration.  In front of that,
    // this one doesn't change which function of this name other calls mean:
    //   int get(int);  int kept() { int n = get(1.5);  int get(double);
    // A friend can have its linkage from this one, too.
    SgStatement *next =
        called != nullptr
            ? findDeclarationOutside(function, called, is_extern_c)
            : nullptr;

    // extern int (*get)(int n);  The type belongs to the block, and other
    // types are copies of it.
    SageInterface::movePrototypeScopes(
        isSgScopeStatement(declaration->get_parent()),
        next != nullptr ? isSgScopeStatement(next->get_parent()) : scope);
    SageInterface::detachStatement(declaration);
    if (called != nullptr) {
      removeDefaultArguments(called);
      // It can name local variables and typedefs.
      Outliner::forgetWrittenSignature(called);
    }
    if (!types.get_copiedNodeMap().empty())
      Outliner::projectTypes(declaration, types);
    if (next != nullptr) {
      // int get(int);  in a block also names a static function.
      if (auto *other = isSgFunctionDeclaration(next);
          other != nullptr && isStatic(other))
        declaration->get_declarationModifier()
            .get_storageModifier()
            .setStatic();
      // The next declaration can have its linkage from this one.
      else if (is_extern_c && isSgBasicBlock(next->get_parent()) == nullptr)
        setExternC(declaration);
      else if (is_extern_c && !isInExternC(next))
        Outliner::refuseCLinkage(called);
      SageInterface::insertStatement(next, declaration, true);
    } else
      SageBuilder::attachAuxiliaryDeclaration(scope, declaration);
  }
}

} // namespace

void Outliner::forgetWrittenSignature(SgFunctionDeclaration *function) {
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
            "REX_OUTLINER_INVARIANT[function-syntax-retire]: function=%p "
            "syntax=%p arguments=%p parameters=%p has no exact "
            "declaration-local syntax transaction\n",
            static_cast<void *>(function), static_cast<void *>(syntax_type),
            static_cast<void *>(arguments),
            static_cast<void *>(syntax_parameters));
    ROSE_ABORT();
  }
  function->set_type_syntax(NULL);
  function->set_type_syntax_is_available(false);
  function->set_source_declarator_uses_wrapped_function_type(false);
  function->set_parameterList_syntax(NULL);
  syntax_type->set_argument_list(NULL);
  syntax_type->set_parent(NULL);
  arguments->set_parent(NULL);
  if (syntax_parameters != NULL)
    syntax_parameters->set_parent(NULL);
  // The type can have the condition of a noexcept.
  std::vector<SgNode *> syntax = {arguments, syntax_type};
  if (syntax_parameters != NULL)
    syntax.push_back(syntax_parameters);
  SageInterface::deleteAST(
      syntax, SageInterface::DeleteAstMode::kSkipExternalReferences);
  if (function->get_type_syntax() != NULL ||
      function->get_type_syntax_is_available() ||
      function->get_parameterList_syntax() != NULL) {
    ROSE_ABORT();
  }
}

bool Outliner::hasDeducedReturnType(SgFunctionDeclaration *function) {
  SgFunctionType *written = function->get_type_syntax();
  if (written == nullptr)
    return false;
  SgType *type = written->get_return_type()->stripType(
      SgType::STRIP_MODIFIER_TYPE | SgType::STRIP_REFERENCE_TYPE |
      SgType::STRIP_RVALUE_REFERENCE_TYPE | SgType::STRIP_POINTER_TYPE);
  return isSgAutoType(type) != nullptr;
}

SgSourceFile *
Outliner::copySourceFile(SgSourceFile *source, const std::string &file_name,
                         std::vector<SgFunctionDeclaration *> &functions,
                         bool is_device) {
  SgProject *project = SageInterface::getProject(source);
  ROSE_ASSERT(project != nullptr);
  for (SgFunctionDeclaration *function : functions) {
    ROSE_ASSERT(function->get_definition() != nullptr &&
                SageInterface::getEnclosingSourceFile(function, true) ==
                    source);
    resolveDeducedTypes(function);
  }
  makeExternal(source, functions, is_device);

  // Only the source file can write headers: their outlined code belongs to it.
  const bool contains_headers =
      exclude_headers || source->get_unparseHeaderFiles();
  const std::set<std::string> headers =
      contains_headers ? programHeaders(source) : std::set<std::string>();
  if (!is_device) {
    OmpSupport::nameUnnamedNamespaces(source);
    OmpSupport::defineConstantsInline(source);
    for (SgFunctionDeclaration *function :
         SageInterface::generateFunctionDefinitionsList(source)) {
      const Sg_File_Info *position = function->get_file_info();
      const bool can_write =
          position->get_physical_file_id() ==
              source->get_file_info()->get_physical_file_id() ||
          (position->get_physical_file_id() >= 0 &&
           headers.count(position->get_physical_filename()) != 0);
      if (can_write && needsInlineDefinition(function))
        defineInline(function);
    }
  }

  SgCopyHelp::copiedNodeMapType identities;
  auto *new_file = isSgSourceFile(
      SageInterface::deepCopySemanticSubtree(source, identities));
  ROSE_ASSERT(new_file != nullptr && new_file != source &&
              new_file->get_parent() == nullptr);
  copyCaptures(identities, false);
  for (SgFunctionDeclaration *&declaration : functions) {
    auto *copy = isSgFunctionDeclaration(identities.at(declaration));
    ROSE_ASSERT(copy != nullptr && copy != declaration &&
                copy->get_definition() != nullptr);
    declaration = copy;
  }
  std::map<SgNode *, SgNode *> originals;
  for (const auto &[original, copy] : identities)
    if (isSgFunctionDeclaration(original) || isSgInitializedName(original) ||
        isSgTemplateFunctionRefExp(original) ||
        isSgMemberFunctionRefExp(original) ||
        isSgTemplateMemberFunctionRefExp(original) ||
        isSgNonrealRefExp(original))
      originals.emplace(copy, const_cast<SgNode *>(original));
  identities.clear();
  SageBuilder::rebindCopiedSourceFilePhysicalIdentity(new_file, file_name,
                                                      headers);
  new_file->set_unparse_output_filename(file_name);
  // Its command is that of the source, but the object is another one.
  new_file->set_objectFileNameWithoutPath(
      StringUtility::stripFileSuffixFromFileName(
          StringUtility::stripPathFromFileName(file_name)) +
      ".o");
  new_file->set_isCommandLineInputSource(false);
  SgFileList *files = project->get_fileList_ptr();
  ROSE_ASSERT(files != nullptr && files->get_parent() == project);
  new_file->set_parent(files);
  files->get_listOfFiles().push_back(new_file);

  if (contains_headers) {
    removeIncludes(new_file, headers);
    new_file->set_unparseHeaderFiles(false);
  }

  declareExternalInlineFunctions(new_file);

  // Retain static/inline definitions and the requested ones.
  // Other source definitions become prototypes at their lexical owner.
  std::vector<SgFunctionDeclaration *> functionList =
      generateFunctionDefinitionsList(new_file);
  if (new_file->get_file_info() == NULL ||
      new_file->get_file_info()->get_physical_file_id() < 0) {
    fprintf(stderr, "REX_OUTLINER_INVARIANT[generated-declaration-ownership]: "
                    "copied output has no exact physical-file ownership\n");
    ROSE_ABORT();
  }
  const int output_physical_file_id =
      new_file->get_file_info()->get_physical_file_id();

  std::vector<SgFunctionDeclaration *>::iterator i = functionList.begin();
  while (i != functionList.end()) {
    SgFunctionDeclaration *functionDeclaration = *i;
    ROSE_ASSERT(functionDeclaration != NULL);
    SgMemberFunctionDeclaration *member_function =
        isSgMemberFunctionDeclaration(functionDeclaration);
    SgClassDefinition *lexical_class =
        isSgClassDefinition(functionDeclaration->get_parent());
    if (member_function != NULL && lexical_class != NULL &&
        functionDeclaration->get_scope() != lexical_class) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[copied-definition-owner]: in-class "
              "member=%s does not have its lexical class as semantic scope\n",
              functionDeclaration->get_name().str());
      ROSE_ABORT();
    }
    if (is_device && hasDeducedReturnType(functionDeclaration))
      functionDeclaration->get_functionModifier().setInline();
    const bool is_inline_definition =
        functionDeclaration->get_functionModifier().isInline() ||
        functionDeclaration->get_is_constexpr() || lexical_class != NULL;

    // Nothing in this file instantiates the templates of the source file.
    const bool is_template =
        isSgTemplateFunctionDeclaration(functionDeclaration) != nullptr ||
        isSgTemplateMemberFunctionDeclaration(functionDeclaration) != nullptr;

    const bool retain_definition =
        isStatic(functionDeclaration) || is_inline_definition || is_template ||
        OmpSupport::isInUnnamedNamespace(functionDeclaration) ||
        std::find(functions.begin(), functions.end(), functionDeclaration) !=
            functions.end();
    Sg_File_Info *function_start = functionDeclaration->get_startOfConstruct();
    Sg_File_Info *function_end = functionDeclaration->get_endOfConstruct();
    const bool exact_function_range =
        function_start != NULL && function_end != NULL &&
        function_start->get_parent() == functionDeclaration &&
        function_end->get_parent() == functionDeclaration &&
        !function_start->isShared() && !function_end->isShared() &&
        function_start->get_physical_file_id() >= 0 &&
        function_start->get_physical_file_id() ==
            function_end->get_physical_file_id();
    const bool retained_header_source =
        exact_function_range &&
        function_start->get_physical_file_id() != output_physical_file_id &&
        !function_start->isTransformation() &&
        !function_start->isCompilerGenerated() &&
        (lexical_class == NULL ||
         (lexical_class->get_file_info() != NULL &&
          lexical_class->get_file_info()->get_physical_file_id() ==
              function_start->get_physical_file_id()));
    if (retain_definition &&
        (functionDeclaration->get_definition() == NULL ||
         functionDeclaration->get_parent() == NULL ||
         functionDeclaration->get_scope() == NULL || !exact_function_range ||
         (function_start->get_physical_file_id() != output_physical_file_id &&
          !retained_header_source) ||
         SageInterface::getEnclosingSourceFile(functionDeclaration, true) !=
             new_file)) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[copied-definition-owner]: "
              "retained function=%s has no exact definition, structural "
              "owner, semantic scope, source file, or physical file: "
              "definition=%p parent=%p/%s scope=%p/%s info=%p physical=%d "
              "expected-physical=%d source=%p expected-source=%p\n",
              functionDeclaration->get_name().str(),
              static_cast<void *>(functionDeclaration->get_definition()),
              static_cast<void *>(functionDeclaration->get_parent()),
              functionDeclaration->get_parent() != NULL
                  ? functionDeclaration->get_parent()->class_name().c_str()
                  : "<null>",
              static_cast<void *>(functionDeclaration->get_scope()),
              functionDeclaration->get_scope() != NULL
                  ? functionDeclaration->get_scope()->class_name().c_str()
                  : "<null>",
              static_cast<void *>(function_start),
              function_start != NULL ? function_start->get_physical_file_id()
                                     : -999,
              output_physical_file_id,
              static_cast<void *>(SageInterface::getEnclosingSourceFile(
                  functionDeclaration, true)),
              static_cast<void *>(new_file));
      ROSE_ABORT();
    }
    // Transform into prototype.
    if (!retain_definition) {
      if (isSgTemplateInstantiationFunctionDecl(functionDeclaration) != NULL &&
          !functionDeclaration->isSpecialization()) {
        // Implicit free-function instantiations are semantic artifacts, not
        // definitions spelled in the copied translation unit.
        Sg_File_Info *function_file_info = functionDeclaration->get_file_info();
        if (function_file_info == NULL ||
            (!function_file_info->isCompilerGenerated() &&
             !function_file_info->isFrontendSpecific())) {
          fprintf(stderr,
                  "REX_OUTLINER_INVARIANT[template-instantiation]: "
                  "function=%s is source-visible but cannot be converted "
                  "to a prototype\n",
                  functionDeclaration->get_name().str());
          ROSE_ABORT();
        }
      } else {
        forgetCaptures(functionDeclaration);
        forgetGeneratedAttributes(functionDeclaration);
        keepDeclarationsOfFile(functionDeclaration, false);
        SgDeclarationStatement *source_replacement =
            replaceFunctionDefinitionWithDeclaration(functionDeclaration);
        if (source_replacement->get_parent() == NULL ||
            source_replacement->get_file_info() == NULL ||
            source_replacement->get_file_info()->get_physical_file_id() !=
                output_physical_file_id) {
          fprintf(stderr,
                  "REX_OUTLINER_INVARIANT[generated-declaration-ownership]: "
                  "function=%s replacement lost structural or physical "
                  "ownership\n",
                  functionDeclaration->get_name().str());
          ROSE_ABORT();
        }
      }
    }
    i++;
  }

  SgIncludeFile *generated_include_root =
      new_file->get_associated_include_file();
  ROSE_ASSERT(!new_file->get_unparseHeaderFiles() ||
              generated_include_root != nullptr);
  if (generated_include_root != nullptr) {
    generated_include_root->validateIncludeOwnership();
    ROSE_ASSERT(generated_include_root->get_isRootSourceFile() &&
                generated_include_root->get_parent() == new_file &&
                generated_include_root->get_filename() == file_name);
  }

  // The tokens of the source file don't belong to this file.
  new_file->set_unparse_tokens(false);
  OmpSupport::declareFunctionsExternally(new_file, is_device);
  OmpSupport::declareVariablesExternally(new_file, is_device);
  OmpSupport::declareInstancesExternally(new_file);
  // A library that the program loads finds only visible symbols.
  if (!is_device)
    OmpSupport::shareStatics(source, new_file, functions, originals,
                             !use_dlopen);
  return new_file;
}

// Remove functions that have a file of their own now, and what was generated
// for them.  The rest of the file still declares those that it uses.
void Outliner::removeOutlinedFunctions(
    SgGlobal *scope, const std::vector<SgFunctionDeclaration *> &functions) {
  // They refer to each other.
  SageInterface::DeletionBatch removed;
  std::set<SgDeclarationStatement *> affected;
  for (SgFunctionDeclaration *function : functions) {
    affected.merge(declarationsUsedIn(function));
    affected.insert(function->get_firstNondefiningDeclaration());
    keepDeclarationsOfFile(function, true);
    SageInterface::detachStatement(function);
  }
  std::map<SgDeclarationStatement *, std::vector<SgDeclarationStatement *>>
      families;
  for (SgNode *node :
       NodeQuery::querySubTree(scope, V_SgDeclarationStatement)) {
    auto *declaration = isSgDeclarationStatement(node);
    SgDeclarationStatement *first =
        declaration->get_firstNondefiningDeclaration();
    if (affected.count(first) != 0)
      families[first].push_back(declaration);
  }
  for (SgFunctionDeclaration *function : functions)
    for (SgDeclarationStatement *declaration :
         families.at(function->get_firstNondefiningDeclaration())) {
      declaration->set_definingDeclaration(nullptr);
      if (!declaration->get_declarationModifier().isFriend())
        declaration->get_declarationModifier()
            .get_storageModifier()
            .setExtern();
    }

  // A declaration can be the only one that uses another.
  for (bool found = true; found;) {
    found = false;
    const std::set<SgDeclarationStatement *> used = declarationsUsedIn(scope);
    for (auto &[first, family] : families) {
      if (family.empty() || used.count(first) != 0 ||
          first->get_scope() != scope ||
          !std::all_of(family.begin(), family.end(), isGenerated))
        continue;
      removeDeclarations(family);
      family.clear();
      found = true;
    }
  }
  removeInstancesFor(scope, functions);
  for (SgFunctionDeclaration *function : functions) {
    Outliner::forgetCaptures(function);
    forgetWrittenSignature(function);
    SageInterface::discardAST(function);
  }
}

bool Outliner::isSeparate(const SgFunctionDeclaration *function) {
  return useNewFile && isSgTemplateFunctionDeclaration(function) == nullptr;
}

std::string Outliner::separateFileName(const SgSourceFile *source,
                                       const std::string &function_name) {
  const std::string source_name = source->get_file_info()->get_filenameString();
  const std::string suffix = "." + StringUtility::fileNameSuffix(source_name);
  if (copy_origFile)
    return "rose_" +
           StringUtility::stripFileSuffixFromFileName(
               StringUtility::stripPathFromFileName(source_name)) +
           "_lib" + suffix;
  return (output_path.empty() ? "" : output_path + "/") + function_name +
         suffix;
}

namespace {

// Outlined functions that wait for a file of their own
struct SeparateFile {
  SgSourceFile *source;
  std::string name;
  std::vector<SgFunctionDeclaration *> functions;
};
std::vector<SeparateFile> separate_files;

} // namespace

void Outliner::moveToSeparateFile(SgFunctionDeclaration *function,
                                  const std::string &file_name) {
  SgSourceFile *source = SageInterface::getEnclosingSourceFile(function, true);
  auto file =
      std::find_if(separate_files.begin(), separate_files.end(),
                   [&](const SeparateFile &other) {
                     return other.source == source && other.name == file_name;
                   });
  if (file == separate_files.end())
    file = separate_files.insert(file, {source, file_name, {}});
  file->functions.push_back(function);
}

void Outliner::separateOutlinedFunctions() {
  if (separate_files.empty())
    return;
  // Each deletion searches the whole AST for references.
  SageInterface::DeletionBatch discarded;
  std::vector<SgSourceFile *> sources, copies;
  // The copies declare the functions of the other files, too.
  for (const SeparateFile &file : separate_files)
    makeExternal(file.source, file.functions, false);
  for (const SeparateFile &file : separate_files) {
    OmpSupport::nameVariableTypes(file.source, true);
    std::vector<SgFunctionDeclaration *> functions = file.functions;
    copies.push_back(copySourceFile(file.source, file.name, functions, false));
    // The program loads these files itself.
    if (use_dlopen)
      copies.back()->set_skipfinalCompileStep(true);
    if (std::find(sources.begin(), sources.end(), file.source) == sources.end())
      sources.push_back(file.source);
  }
  for (SgSourceFile *source : sources) {
    std::vector<SgFunctionDeclaration *> functions;
    for (const SeparateFile &file : separate_files)
      if (file.source == source)
        functions.insert(functions.end(), file.functions.begin(),
                         file.functions.end());
    removeOutlinedFunctions(source->get_globalScope(), functions);
  }
  separate_files.clear();
  for (SgSourceFile *file : copies)
    AstPostProcessing(file);
  for (SgSourceFile *file : sources)
    AstPostProcessing(file);
}
