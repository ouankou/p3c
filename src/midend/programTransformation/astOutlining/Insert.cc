/**
 *  \file Transform/Insert.cc
 *
 *  \brief Inserts the outlined function declarations (i.e., including
 *  prototypes) and function calls.
 */
// tps (01/14/2010) : Switching from rose.h to sage3.
#include "sage3basic.h"

#include "sageBuilder.h"

#include <algorithm>

#include <iostream>

#include <list>

#include <set>

#include <sstream>

#include <string>

#include "ASTtools.hh"
#include "AstNodes/Expression/ExpressionTypeClassification.h"

#include "Copy.hh"

#include "Outliner.hh"
#include "Preprocess.hh"

#include "PreprocessingInfo.hh"

#include "RoseAst.h"

// =====================================================================

typedef std::vector<SgFunctionDeclaration *> FuncDeclList_t;

// =====================================================================

using namespace std;
using namespace SageBuilder;
using namespace SageInterface;
using namespace Outliner;

// =====================================================================

static void
collectTemplateParameterNames(const SgTemplateParameterPtrList &params,
                              std::set<std::string> &names) {
  for (SgTemplateParameter *param : params) {
    std::string name = ASTtools::templateParameterName(param);
    if (!name.empty())
      names.insert(name);
  }
}

static void
collectTemplateParameterNamesFromClassDecl(SgClassDeclaration *class_decl,
                                           std::set<std::string> &names) {
  if (class_decl == NULL)
    return;

  if (SgTemplateClassDeclaration *template_decl =
          isSgTemplateClassDeclaration(class_decl)) {
    collectTemplateParameterNames(template_decl->get_templateParameters(),
                                  names);
    return;
  }

  if (SgTemplateInstantiationDecl *inst_decl =
          isSgTemplateInstantiationDecl(class_decl)) {
    if (SgTemplateClassDeclaration *template_decl =
            inst_decl->get_templateDeclaration()) {
      collectTemplateParameterNames(template_decl->get_templateParameters(),
                                    names);
    }
  }
}

static std::set<std::string>
collectEnclosingTemplateParameterNames(SgScopeStatement *scope) {
  std::set<std::string> names;
  std::set<SgScopeStatement *> visited;
  for (SgScopeStatement *current = scope;
       current != NULL && visited.insert(current).second;
       current = current->get_scope()) {
    if (SgClassDefinition *class_def = isSgClassDefinition(current)) {
      collectTemplateParameterNamesFromClassDecl(class_def->get_declaration(),
                                                 names);
      continue;
    }
    if (SgTemplateClassDefinition *template_def =
            isSgTemplateClassDefinition(current)) {
      collectTemplateParameterNamesFromClassDecl(
          template_def->get_declaration(), names);
      continue;
    }
    if (SgTemplateInstantiationDefn *inst_def =
            isSgTemplateInstantiationDefn(current)) {
      collectTemplateParameterNamesFromClassDecl(inst_def->get_declaration(),
                                                 names);
    }
  }

  return names;
}

static bool isClassLikeScope(SgScopeStatement *scope) {
  return isSgClassDefinition(scope) != NULL ||
         isSgTemplateClassDefinition(scope) != NULL ||
         isSgTemplateInstantiationDefn(scope) != NULL;
}

static std::string
makeAvailableTemplateParameterName(size_t index,
                                   std::set<std::string> &unavailable) {
  std::string candidate = "rose_out_tparam_" + std::to_string(index);
  for (size_t suffix = 0; unavailable.count(candidate) != 0; ++suffix) {
    candidate = "rose_out_tparam_" + std::to_string(index) + "_" +
                std::to_string(suffix);
  }
  unavailable.insert(candidate);
  return candidate;
}

static SgTemplateParameter *
cloneRenamedTemplateParameter(const SgTemplateParameter *source,
                              const std::string &name) {
  ROSE_ASSERT(source != NULL);
  ROSE_ASSERT(!name.empty());

  if (source->get_parameterType() == SgTemplateParameter::nontype_parameter) {
    SgType *parameter_type = source->get_type();
    const SgInitializedName *source_name = source->get_initializedName();
    if (SageInterface::containsUnknownType(parameter_type) ||
        source_name == nullptr || source_name->get_parent() != source ||
        source_name->get_type() != parameter_type) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[template-parameter-source]: source "
              "requires one exact typed declarator before cloning\n");
      ROSE_ABORT();
    }
  }

  SgTemplateParameter *copy =
      SageInterface::cloneDetachedGeneratedTemplateParameter(
          source, "outliner-prototype-template-parameter-rename");
  const SgName replacement(name);
  switch (copy->get_parameterType()) {
  case SgTemplateParameter::type_parameter:
  case SgTemplateParameter::template_parameter: {
    SgTemplateType *type = isSgTemplateType(copy->get_type());
    if (type == nullptr || type->get_template_parameter() != copy) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[template-parameter-rename]: copied "
              "type has no exact parameter owner\n");
      ROSE_ABORT();
    }
    type->set_name(replacement);
    if (copy->get_parameterType() == SgTemplateParameter::template_parameter) {
      SgTemplateDeclaration *declaration =
          isSgTemplateDeclaration(copy->get_templateDeclaration());
      if (declaration == nullptr ||
          declaration == source->get_templateDeclaration()) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[template-parameter-rename]: copied "
                "template has no independent declaration\n");
        ROSE_ABORT();
      }
      declaration->set_name(replacement);
    }
    break;
  }
  case SgTemplateParameter::nontype_parameter: {
    SgInitializedName *declarator = copy->get_initializedName();
    if (declarator == nullptr || declarator == source->get_initializedName() ||
        declarator->get_parent() != copy ||
        declarator->get_type() != copy->get_type()) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[template-parameter-rename]: copied "
              "non-type parameter has no independent typed declarator\n");
      ROSE_ABORT();
    }
    declarator->set_name(replacement);
    break;
  }
  default:
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[template-parameter-rename]: kind=%d "
            "has no exact independent rename construction\n",
            static_cast<int>(copy->get_parameterType()));
    ROSE_ABORT();
  }

  return copy;
}

static SgTemplateParameter *
copyTemplateParameterForPrototype(SgTemplateParameter *source,
                                  std::set<std::string> *unavailable,
                                  size_t index) {
  ROSE_ASSERT(source != NULL);

  std::string source_name = ASTtools::templateParameterName(source);
  if (unavailable != NULL && !source_name.empty() &&
      unavailable->count(source_name) != 0) {
    std::string replacement_name =
        makeAvailableTemplateParameterName(index, *unavailable);
    return cloneRenamedTemplateParameter(source, replacement_name);
  } else if (unavailable != NULL && !source_name.empty()) {
    unavailable->insert(source_name);
  }

  return SageInterface::cloneDetachedGeneratedTemplateParameter(
      source, "outliner-prototype-template-parameter");
}

enum class PrototypeFamilyPolicy {
  canonicalReplacement,
  friendMember,
};

static SgFunctionDeclaration *
generatePrototype(const SgFunctionDeclaration *full_decl,
                  const SageBuilder::function_declaration_ownership &ownership,
                  SgScopeStatement *scope, bool forceFreeFunctionScope,
                  PrototypeFamilyPolicy familyPolicy) {
  if (full_decl == NULL || scope == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[prototype-input]: declaration=%p "
            "scope=%p must name one exact prototype construction\n",
            static_cast<const void *>(full_decl), static_cast<void *>(scope));
    ROSE_ABORT();
  }

  SgFunctionDeclaration *definition =
      isSgFunctionDeclaration(full_decl->get_definingDeclaration());
  SgFunctionDeclaration *priorCanonical =
      isSgFunctionDeclaration(full_decl->get_firstNondefiningDeclaration());
  SgSourceFile *definitionFile =
      SageInterface::getEnclosingSourceFile(full_decl);
  SgSourceFile *prototypeFile = SageInterface::getEnclosingSourceFile(scope);
  if (definition == NULL || definition != full_decl || priorCanonical == NULL ||
      definitionFile == NULL || prototypeFile == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
            "definition=%p canonical=%p definition-file=%p "
            "prototype-file=%p has no exact construction-time family\n",
            static_cast<void *>(definition),
            static_cast<void *>(priorCanonical),
            static_cast<void *>(definitionFile),
            static_cast<void *>(prototypeFile));
    ROSE_ABORT();
  }

  std::vector<SgFunctionDeclaration *> sameOutputFamily;
    if (definitionFile != prototypeFile) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
              "definition=%p and prototype scope=%p belong to distinct "
              "physical output files\n",
              static_cast<const void *>(full_decl), static_cast<void *>(scope));
      ROSE_ABORT();
    }
    for (SgNode *node :
         NodeQuery::querySubTree(prototypeFile, V_SgFunctionDeclaration)) {
      SgFunctionDeclaration *familyMember = isSgFunctionDeclaration(node);
      if (familyMember != NULL && familyMember->get_scope() == scope &&
          familyMember->get_firstNondefiningDeclaration() == priorCanonical) {
        if (familyMember->get_name() != full_decl->get_name() ||
            familyMember->get_type() != full_decl->get_type()) {
          fprintf(stderr,
                  "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
                  "family member=%p differs from definition=%p\n",
                  static_cast<void *>(familyMember),
                  static_cast<const void *>(full_decl));
          ROSE_ABORT();
        }
        sameOutputFamily.push_back(familyMember);
      }
    }
    if (std::find(sameOutputFamily.begin(), sameOutputFamily.end(),
                  full_decl) == sameOutputFamily.end() ||
        std::find(sameOutputFamily.begin(), sameOutputFamily.end(),
                  priorCanonical) == sameOutputFamily.end()) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
              "destination family omits definition=%p or canonical=%p\n",
              static_cast<const void *>(full_decl),
              static_cast<void *>(priorCanonical));
      ROSE_ABORT();
    }

  auto enforce_definition_edge_contract =
      [&](SgFunctionDeclaration *prototype) -> SgFunctionDeclaration * {
    ROSE_ASSERT(prototype != NULL);
      if (prototype->get_scope() != scope ||
          prototype->get_type() != full_decl->get_type()) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
                "prototype=%p does not match the exact destination family\n",
                static_cast<void *>(prototype));
        ROSE_ABORT();
      }

      if (familyPolicy == PrototypeFamilyPolicy::friendMember) {
        if (prototype->get_firstNondefiningDeclaration() == prototype) {
          // A source-surface friend may be the first emitted declaration for
          // a family whose previous canonical declaration was semantic-only.
          // The builder deliberately replaces that hidden canonical identity;
          // complete the same construction-time transaction for every prior
          // destination member.
          for (SgFunctionDeclaration *familyMember : sameOutputFamily) {
            familyMember->set_firstNondefiningDeclaration(prototype);
            if (familyMember != definition)
              familyMember->set_definingDeclaration(definition);
          }
          prototype->set_definingDeclaration(definition);
          definition->set_firstNondefiningDeclaration(prototype);
          for (SgFunctionDeclaration *familyMember : sameOutputFamily) {
            if (familyMember->get_firstNondefiningDeclaration() != prototype ||
                familyMember->get_definingDeclaration() != definition) {
              fprintf(stderr,
                      "REX_OUTLINER_INVARIANT"
                      "[prototype-definition-policy]: destination friend=%p "
                      "did not replace semantic canonical=%p for "
                      "definition=%p\n",
                      static_cast<void *>(prototype),
                      static_cast<void *>(priorCanonical),
                      static_cast<void *>(definition));
              ROSE_ABORT();
            }
          }
          return prototype;
        }
        if (prototype == priorCanonical ||
            prototype->get_firstNondefiningDeclaration() != priorCanonical ||
            prototype->get_definingDeclaration() != definition ||
            definition->get_firstNondefiningDeclaration() != priorCanonical ||
            priorCanonical->get_definingDeclaration() != definition) {
          fprintf(
              stderr,
              "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
              "friend=%p first=%p defining=%p canonical=%p "
              "canonical-defining=%p definition=%p definition-first=%p "
              "in the same output family\n",
              static_cast<void *>(prototype),
              static_cast<void *>(prototype->get_firstNondefiningDeclaration()),
              static_cast<void *>(prototype->get_definingDeclaration()),
              static_cast<void *>(priorCanonical),
              static_cast<void *>(priorCanonical->get_definingDeclaration()),
              static_cast<void *>(definition),
              static_cast<void *>(
                  definition->get_firstNondefiningDeclaration()));
          ROSE_ABORT();
        }
        return prototype;
      }

      if (prototype->get_firstNondefiningDeclaration() != prototype) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
                "prototype=%p did not become the exact destination "
                "canonical declaration\n",
                static_cast<void *>(prototype));
        ROSE_ABORT();
      }
      for (SgFunctionDeclaration *familyMember : sameOutputFamily) {
        familyMember->set_firstNondefiningDeclaration(prototype);
        if (familyMember != definition)
          familyMember->set_definingDeclaration(definition);
      }
      prototype->set_definingDeclaration(definition);
      definition->set_firstNondefiningDeclaration(prototype);

      for (SgFunctionDeclaration *familyMember : sameOutputFamily) {
        if (familyMember->get_firstNondefiningDeclaration() != prototype ||
            familyMember->get_definingDeclaration() != definition) {
          fprintf(stderr,
                  "REX_OUTLINER_INVARIANT[prototype-definition-policy]: "
                  "family member=%p did not join prototype=%p definition=%p\n",
                  static_cast<void *>(familyMember),
                  static_cast<void *>(prototype),
                  static_cast<void *>(definition));
          ROSE_ABORT();
        }
      }
      return prototype;
  };

  if (SgTemplateFunctionDeclaration *template_decl =
          isSgTemplateFunctionDeclaration(
              const_cast<SgFunctionDeclaration *>(full_decl))) {
    SgFunctionType *funcType = template_decl->get_type();
    SgType *return_type = funcType->get_return_type();
    SgFunctionParameterList *paralist =
        SageBuilder::buildGeneratedFunctionParameterList(
            template_decl->get_parameterList());
    SgTemplateParameterPtrList *template_params =
        new SgTemplateParameterPtrList();
    std::set<std::string> unavailable_template_names;
    std::set<std::string> *unavailable_template_name_ptr = NULL;
    SgScopeStatement *templateContext =
        ownership.getSourceLexicalOwner() != nullptr
            ? ownership.getSourceLexicalOwner()
            : scope;
    if (isClassLikeScope(templateContext)) {
      unavailable_template_names =
          collectEnclosingTemplateParameterNames(templateContext);
      unavailable_template_name_ptr = &unavailable_template_names;
    }
    size_t template_param_index = 0;
    for (SgTemplateParameterPtrList::const_iterator it =
             template_decl->get_templateParameters().begin();
         it != template_decl->get_templateParameters().end();
         ++it, ++template_param_index) {
      if (*it == NULL)
        continue;
      SgTemplateParameter *param_copy = copyTemplateParameterForPrototype(
          *it, unavailable_template_name_ptr, template_param_index);
      template_params->push_back(param_copy);
    }

    SgTemplateFunctionDeclaration *proto =
        SageBuilder::buildNondefiningTemplateFunctionDeclaration(
            ownership, template_decl->get_name(), return_type, paralist, scope,
            template_params);
    delete template_params;
    ROSE_ASSERT(proto != NULL);
    for (SgTemplateParameterPtrList::iterator it =
             proto->get_templateParameters().begin();
         it != proto->get_templateParameters().end(); ++it) {
      if (*it != NULL)
        (*it)->set_parent(proto);
    }

    if (full_decl->get_functionModifier().isInline())
      proto->get_functionModifier().setInline();

    proto->set_linkage(full_decl->get_linkage());
    if (full_decl->get_declarationModifier().get_storageModifier().isExtern() ==
        true) {
      proto->get_declarationModifier().get_storageModifier().setExtern();
    }

    ROSE_ASSERT(proto->get_firstNondefiningDeclaration() != NULL);
    return enforce_definition_edge_contract(proto);
  }

  // DQ (2/23/2009): Use this code instead.
  SgFunctionType *funcType = full_decl->get_type();
  SgType *return_type = funcType->get_return_type();
  SgFunctionParameterList *paralist =
      SageBuilder::buildGeneratedFunctionParameterList(
          full_decl->get_parameterList());
  SgFunctionDeclaration *proto =
      SageBuilder::buildNondefiningFunctionDeclaration(
          ownership, full_decl->get_name(), return_type, paralist, scope, false,
          NULL, SgStorageModifier::e_default, forceFreeFunctionScope);
  ROSE_ASSERT(proto != NULL);

  // Inherit defining function's inline property: avoid linking error when
  // linking multiple .lib files with the outlined functions
  if (full_decl->get_functionModifier().isInline())
    proto->get_functionModifier().setInline();

  // Keep language linkage consistent with the defining declaration (e.g.,
  // outlined functions may be forced to `extern "C"`).
  proto->set_linkage(full_decl->get_linkage());
  if (full_decl->get_declarationModifier().get_storageModifier().isExtern() ==
      true) {
    proto->get_declarationModifier().get_storageModifier().setExtern();
  }

  ROSE_ASSERT(full_decl->get_definition() != NULL);
  ROSE_ASSERT(full_decl->get_definingDeclaration() == full_decl);

  ROSE_ASSERT(proto != NULL);
  ROSE_ASSERT(proto->get_firstNondefiningDeclaration() != NULL);
  ROSE_ASSERT(SageInterface::getEnclosingSourceFile(proto) != NULL);
  ROSE_ASSERT(SageInterface::getEnclosingSourceFile(scope) != NULL);

  ROSE_ASSERT(SageInterface::getEnclosingSourceFile(
                  proto->get_firstNondefiningDeclaration()) != NULL);

  return enforce_definition_edge_contract(proto);
}

//! Generates a 'friend' declaration from a given function declaration.
// For a friend declaration, two scopes are involved.
//'scope' is the class definition within which the friend declaration is
// inserted. 'class_scope' is the class definition's SgClassDeclaration's scope
// in which the function symbol should be created, if not exist.
static SgFunctionDeclaration *
generateFriendPrototype(const SgFunctionDeclaration *full_decl,
                        SgScopeStatement *scope,
                        SgScopeStatement *class_scope) {
  ROSE_ASSERT(class_scope != NULL);

  SgGlobal *definitionGlobal = SageInterface::getGlobalScope(full_decl);
  SgGlobal *friendGlobal = SageInterface::getGlobalScope(class_scope);
  if (definitionGlobal == NULL || friendGlobal != definitionGlobal ||
      friendGlobal != class_scope) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[friend-family-policy]: definition=%p "
            "definition-global=%p friend-scope=%p friend-global=%p has no "
            "exact global family\n",
            static_cast<const void *>(full_decl),
            static_cast<void *>(definitionGlobal),
            static_cast<void *>(class_scope),
            static_cast<void *>(friendGlobal));
    ROSE_ABORT();
  }
  if (enable_debug) {
#ifdef __linux__
    cout << "Entering " << __PRETTY_FUNCTION__ << endl;
    cout << "\t source func decl is:" << full_decl << endl;
    full_decl->get_file_info()->display();
#endif

    cout << "\t target class definition is:" << scope << endl;
    scope->get_file_info()->display();

    cout << "\t target class declaration's scope is:" << class_scope << endl;
    class_scope->get_file_info()->display();
  }

  SgFunctionDeclaration *proto = generatePrototype(
      full_decl,
      SageBuilder::function_declaration_ownership::sourceLexicalAtTop(scope),
      class_scope, true, PrototypeFamilyPolicy::friendMember);
  ROSE_ASSERT(proto != NULL);

  // Remove any 'extern' modifiers
  proto->get_declarationModifier().get_storageModifier().reset();

  // Set the 'friend' modifier
  proto->get_declarationModifier().setFriend();
  SgAccessModifier &friendAccess =
      proto->get_declarationModifier().get_accessModifier();
  friendAccess.setNotApplicable();
  friendAccess.set_is_explicit(false);

  // The declaration is lexically owned by the class but semantically belongs
  // to the class declaration's enclosing scope.  Its symbol is therefore
  // published in class_scope directly; no class-scope symbol is created and no
  // late symbol/scope repair is required.
  ROSE_ASSERT(proto->get_parent() == scope);
  ROSE_ASSERT(proto->get_scope() == class_scope);

  ROSE_ASSERT(proto->get_definingDeclaration() == full_decl);
  return proto;
}

/*!
 *  \brief Beginning at the given declaration statement, this routine
 *  resolves the exact lexical global insertion boundary for this declaration.
 *  A declaration owned by SgAuxiliaryDeclarationList is semantic lookup state,
 *  not a lexical boundary.  A generated source declaration needed by such a
 *  semantic target must precede the emitted global declaration sequence; the
 *  first direct declaration is therefore its exact insertion boundary.  A
 *  null result means the global declaration sequence is empty.
 */
static SgDeclarationStatement *
findClosestGlobalInsertPoint(SgDeclarationStatement *f) {
  ROSE_ASSERT(f);
  SgDeclarationStatement *closest = f;
  SgNode *cur_parent = f->get_parent();
  while (cur_parent && !isSgGlobal(cur_parent)) {
    if (isSgDeclarationStatement(cur_parent))
      closest = isSgDeclarationStatement(cur_parent);
    cur_parent = cur_parent->get_parent();
  }
  SgGlobal *global = isSgGlobal(cur_parent);
  if (global == NULL)
    return NULL;

  const SgDeclarationStatementPtrList &declarations =
      global->getDeclarationList();
  if (std::find(declarations.begin(), declarations.end(), closest) !=
      declarations.end())
    return closest;

  SgAuxiliaryDeclarationList *auxiliary =
      isSgAuxiliaryDeclarationList(f->get_parent());
  if (auxiliary == NULL || auxiliary->get_parent() != global ||
      f->get_scope() != global ||
      std::count(auxiliary->get_declarations().begin(),
                 auxiliary->get_declarations().end(), f) != 1) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[global-insertion-boundary]: "
            "declaration=%p/%s name=%s parent=%p scope=%p has neither one "
            "direct global source owner nor one exact auxiliary semantic "
            "owner\n",
            static_cast<void *>(f), f->class_name().c_str(),
            SageInterface::get_name(f).c_str(),
            static_cast<void *>(f->get_parent()),
            static_cast<void *>(f->get_scope()));
    ROSE_ABORT();
  }

  if (!declarations.empty() && declarations.front() == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[global-insertion-boundary]: global=%p "
            "contains a null first lexical declaration\n",
            static_cast<void *>(global));
    ROSE_ABORT();
  }
  return declarations.empty() ? NULL : declarations.front();
}

static bool declarationAppearsNoLaterThan(SgGlobal *scope,
                                          SgDeclarationStatement *candidate,
                                          SgDeclarationStatement *limit) {
  ROSE_ASSERT(scope != NULL);
  if (limit == NULL || candidate == limit)
    return true;
  if (candidate == NULL)
    return false;

  const SgDeclarationStatementPtrList &declarations =
      scope->getDeclarationList();
  for (SgDeclarationStatementPtrList::const_iterator it = declarations.begin();
       it != declarations.end(); ++it) {
    if (*it == candidate)
      return true;
    if (*it == limit)
      return false;
  }

  SgDeclarationGroupStatement *candidate_group =
      isSgDeclarationGroupStatement(candidate->get_parent());
  SgDeclarationGroupStatement *limit_group =
      isSgDeclarationGroupStatement(limit->get_parent());
  auto group_member_index = [](SgDeclarationGroupStatement *group,
                               SgDeclarationStatement *member) {
    if (group == NULL)
      return static_cast<size_t>(-1);
    const SgDeclarationStatementPtrList &members = group->get_declarations();
    SgDeclarationStatementPtrList::const_iterator position =
        std::find(members.begin(), members.end(), member);
    return position != members.end()
               ? static_cast<size_t>(std::distance(members.begin(), position))
               : static_cast<size_t>(-1);
  };
  fprintf(
      stderr,
      "REX_OUTLINER_INVARIANT[prototype-insertion-order]: scope=%p "
      "candidate=%p/%s name=%s parent=%p/%s grandparent=%p scope=%p "
      "global=%p group-index=%zu group-size=%zu "
      "limit=%p/%s name=%s parent=%p/%s grandparent=%p scope=%p "
      "global=%p group-index=%zu group-size=%zu are not both present in "
      "the requested global declaration list\n",
      static_cast<void *>(scope), static_cast<void *>(candidate),
      candidate->class_name().c_str(),
      SageInterface::get_name(candidate).c_str(),
      static_cast<void *>(candidate->get_parent()),
      candidate->get_parent() != NULL
          ? candidate->get_parent()->class_name().c_str()
          : "<null>",
      static_cast<void *>(candidate->get_parent() != NULL
                              ? candidate->get_parent()->get_parent()
                              : NULL),
      static_cast<void *>(candidate->get_scope()),
      static_cast<void *>(SageInterface::getGlobalScope(candidate)),
      group_member_index(candidate_group, candidate),
      candidate_group != NULL ? candidate_group->get_declarations().size() : 0,
      static_cast<void *>(limit),
      limit != NULL ? limit->class_name().c_str() : "<null>",
      limit != NULL ? SageInterface::get_name(limit).c_str() : "<null>",
      static_cast<void *>(limit != NULL ? limit->get_parent() : NULL),
      limit != NULL && limit->get_parent() != NULL
          ? limit->get_parent()->class_name().c_str()
          : "<null>",
      static_cast<void *>(limit != NULL && limit->get_parent() != NULL
                              ? limit->get_parent()->get_parent()
                              : NULL),
      static_cast<void *>(limit != NULL ? limit->get_scope() : NULL),
      static_cast<void *>(limit != NULL ? SageInterface::getGlobalScope(limit)
                                        : NULL),
      group_member_index(limit_group, limit),
      limit_group != NULL ? limit_group->get_declarations().size() : 0);
  ROSE_ABORT();
}

static bool
isPureCommentOrBlankPreprocessingInfo(const PreprocessingInfo *info) {
  if (info == NULL)
    return false;

  switch (info->getTypeOfDirective()) {
  case PreprocessingInfo::C_StyleComment:
  case PreprocessingInfo::CplusplusStyleComment:
  case PreprocessingInfo::CpreprocessorBlankLine:
    return true;
  default:
    break;
  }

  return false;
}

void Outliner::Preprocess::moveLeadingPreprocessorPrefixForPrototype(
    SgStatement *src, SgStatement *dest) {
  ROSE_ASSERT(src != NULL);
  ROSE_ASSERT(dest != NULL);

  AttachedPreprocessingInfoType *src_info =
      src->get_attachedPreprocessingInfoPtr();
  if (src_info == NULL || src_info->empty())
    return;

  AttachedPreprocessingInfoType::size_type last_directive = src_info->size();
  for (AttachedPreprocessingInfoType::size_type i = 0; i < src_info->size();
       ++i) {
    PreprocessingInfo *info = (*src_info)[i];
    if (info != NULL &&
        info->getRelativePosition() == PreprocessingInfo::before &&
        !isPureCommentOrBlankPreprocessingInfo(info)) {
      last_directive = i;
    }
  }

  if (last_directive == src_info->size())
    return;

  AttachedPreprocessingInfoType moved;
  for (AttachedPreprocessingInfoType::size_type i = 0; i < src_info->size();
       ++i) {
    PreprocessingInfo *info = (*src_info)[i];
    if (i <= last_directive && info != NULL &&
        info->getRelativePosition() == PreprocessingInfo::before) {
      moved.push_back(info);
    }
  }

  for (AttachedPreprocessingInfoType::reverse_iterator info = moved.rbegin();
       info != moved.rend(); ++info) {
    SageInterface::publishPreprocessingInfoPhysicalOutputOwner(*info, dest);
    src->transferPreprocessingInfo(
        *info, dest, PreprocessingInfo::before,
        SgLocatedNode::PreprocessingInfoInsertion::front);
  }
}

static SgFunctionDeclaration *
findExactCanonicalDeclarationInScope(SgFunctionDeclaration *definition,
                                     const FuncDeclList_t &friend_declarations,
                                     SgScopeStatement *source_scope) {
  ROSE_ASSERT(definition != NULL);
  ROSE_ASSERT(source_scope != NULL);

  SgFunctionDeclaration *result = NULL;
  auto consider = [&](SgFunctionDeclaration *declaration) {
    if (declaration == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[source-prototype-canonical]: source "
              "declaration family contains a null declaration\n");
      ROSE_ABORT();
    }
    if (declaration->get_scope() != source_scope)
      return;

    SgFunctionDeclaration *canonical =
        isSgFunctionDeclaration(declaration->get_firstNondefiningDeclaration());
    SgFunctionSymbol *symbol =
        canonical != NULL
            ? isSgFunctionSymbol(canonical->get_symbol_from_symbol_table())
            : NULL;
    SgSymbolTable *symbol_table = source_scope->get_symbol_table();
    if (canonical == NULL || canonical->get_scope() != source_scope ||
        canonical->get_firstNondefiningDeclaration() != canonical ||
        symbol == NULL || symbol->get_symbol_basis() != canonical ||
        symbol_table == NULL || symbol->get_parent() != symbol_table ||
        !symbol_table->exists(symbol)) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[source-prototype-canonical]: "
              "declaration=%p canonical=%p symbol=%p basis=%p scope=%p does "
              "not identify one exact source declaration family\n",
              static_cast<void *>(declaration), static_cast<void *>(canonical),
              static_cast<void *>(symbol),
              static_cast<void *>(symbol != NULL ? symbol->get_symbol_basis()
                                                 : NULL),
              static_cast<void *>(source_scope));
      ROSE_ABORT();
    }
    if (result != NULL && result != canonical) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[source-prototype-canonical]: "
              "definition=%p has distinct canonical declarations %p and %p "
              "in source scope=%p\n",
              static_cast<void *>(definition), static_cast<void *>(result),
              static_cast<void *>(canonical),
              static_cast<void *>(source_scope));
      ROSE_ABORT();
    }
    result = canonical;
  };

  consider(definition);
  for (SgFunctionDeclaration *friend_declaration : friend_declarations)
    consider(friend_declaration);
  return result;
}

void Outliner::Preprocess::preparePrototypeParameterDeclarations(
    const SgFunctionDeclaration *prototype, SgGlobal *scope,
    SgDeclarationStatement *insert_point) {
  ASSERT_not_null(prototype);
  ASSERT_not_null(scope);
  ROSE_ASSERT(insert_point != nullptr && insert_point->get_parent() == scope &&
              scope->statementExistsInScope(insert_point));
  for (SgDeclarationStatement *dependency :
       SageInterface::getDependentDeclarations(
           prototype->get_parameterList())) {
    SgClassDeclaration *classDeclaration = isSgClassDeclaration(dependency);
    if (classDeclaration == NULL ||
        classDeclaration->variantT() != V_SgClassDeclaration ||
        classDeclaration->get_scope() != scope ||
        findClosestGlobalInsertPoint(classDeclaration) != insert_point) {
      continue;
    }
    SgClassDeclaration *canonical = isSgClassDeclaration(
        classDeclaration->get_firstNondefiningDeclaration());
    ROSE_ASSERT(canonical != NULL);
    ROSE_ASSERT(canonical->get_firstNondefiningDeclaration() == canonical);
    ROSE_ASSERT(canonical->get_scope() == scope);
    ROSE_ASSERT(!canonical->get_isUnNamed());
    const SgDeclarationStatementPtrList &declarations =
        scope->get_declarations();
    const auto boundary =
        std::find(declarations.begin(), declarations.end(), insert_point);
    ROSE_ASSERT(boundary != declarations.end());
    const bool alreadyIntroduced = std::any_of(
        declarations.begin(), boundary,
        [canonical](SgDeclarationStatement *declaration) {
          SgClassDeclaration *introduction = isSgClassDeclaration(declaration);
          return introduction != NULL &&
                 introduction->get_firstNondefiningDeclaration() == canonical;
        });
    if (alreadyIntroduced)
      continue;

    SgClassDeclaration *forward = buildNondefiningClassDeclaration_nfi(
        declaration_ownership::transformationDetached(), canonical->get_name(),
        canonical->get_class_type(), scope, NULL, NULL, NULL, NULL);
    ROSE_ASSERT(forward->get_firstNondefiningDeclaration() == canonical);
    ROSE_ASSERT(forward->get_type() == canonical->get_type());
    insertStatementBefore(insert_point, forward, false);
    moveLeadingPreprocessorPrefixForPrototype(insert_point, forward);
  }
}

static SgFunctionDeclaration *
insertGlobalPrototypeAtBoundary(SgFunctionDeclaration *def_decl,
                                SgGlobal *scope, SgDeclarationStatement *target,
                                SgFunctionDeclaration *canonical_target,
                                bool requires_external_linkage) {
  ASSERT_not_null(def_decl);
  ASSERT_not_null(scope);
  ROSE_ASSERT(SageInterface::getGlobalScope(def_decl) == scope);
  SgDeclarationStatement *insert_point =
      target != NULL ? findClosestGlobalInsertPoint(target) : NULL;
  if (insert_point != nullptr)
    Outliner::Preprocess::preparePrototypeParameterDeclarations(def_decl, scope,
                                                                insert_point);

  SageBuilder::function_declaration_ownership ownership =
      canonical_target != NULL
          ? insert_point != NULL
                ? SageBuilder::function_declaration_ownership::
                      sourceLexicalCanonicalReplacementBefore(
                          scope, insert_point, canonical_target)
                : SageBuilder::function_declaration_ownership::
                      sourceLexicalCanonicalReplacementIn(scope,
                                                          canonical_target)
      : insert_point != NULL
          ? SageBuilder::function_declaration_ownership::sourceLexicalBefore(
                scope, insert_point)
          : SageBuilder::function_declaration_ownership::sourceLexicalIn(scope);
  SgFunctionDeclaration *proto =
      generatePrototype(def_decl, ownership, scope, false,
                        PrototypeFamilyPolicy::canonicalReplacement);
  ROSE_ASSERT(proto);

  if (insert_point != NULL)
    Outliner::Preprocess::moveLeadingPreprocessorPrefixForPrototype(
        insert_point, proto);
  ROSE_ASSERT(insert_point == NULL ||
              find(scope->getDeclarationList().begin(),
                   scope->getDeclarationList().end(),
                   insert_point) != scope->getDeclarationList().end());

  ROSE_ASSERT(proto->get_parent() == scope);
  ROSE_ASSERT(proto->get_scope() == scope);

  Sg_File_Info *scope_file_info = scope->get_file_info();
  const int scope_physical_file_id =
      scope_file_info != NULL ? scope_file_info->get_physical_file_id() : -1;
  if (scope_physical_file_id < 0) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[global-prototype-ownership]: "
            "prototype=%p name=%s target global scope has no exact "
            "physical file id\n",
            static_cast<void *>(proto), proto->get_name().str());
    ROSE_ABORT();
  }
  if (proto->get_file_info() == NULL ||
      proto->get_file_info()->get_physical_file_id() !=
          scope_physical_file_id ||
      !proto->get_file_info()->isTransformation() ||
      !proto->get_file_info()->isOutputInCodeGeneration()) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[global-prototype-ownership]: "
            "prototype=%p name=%s was not published by its typed lexical "
            "builder in physical file=%d\n",
            static_cast<void *>(proto), proto->get_name().str(),
            scope_physical_file_id);
    ROSE_ABORT();
  }

    SgFunctionDeclaration *first_non_def =
        isSgFunctionDeclaration(proto->get_firstNondefiningDeclaration());
    SgFunctionSymbol *symbol =
        first_non_def != NULL
            ? isSgFunctionSymbol(first_non_def->get_symbol_from_symbol_table())
            : NULL;
    if (first_non_def != proto || symbol == NULL ||
        symbol->get_symbol_basis() != first_non_def ||
        def_decl->get_firstNondefiningDeclaration() != first_non_def ||
        proto->get_definingDeclaration() != def_decl) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[global-prototype-canonical]: "
              "prototype=%p canonical=%p symbol=%p basis=%p definition=%p "
              "definition-canonical=%p is not the exact in-file "
              "declaration family produced by the builder\n",
              static_cast<void *>(proto), static_cast<void *>(first_non_def),
              static_cast<void *>(symbol),
              static_cast<void *>(symbol != NULL ? symbol->get_symbol_basis()
                                                 : NULL),
              static_cast<void *>(def_decl),
              static_cast<void *>(def_decl->get_firstNondefiningDeclaration()));
      ROSE_ABORT();
    }
    // The functions of a header need it there.
    if (insert_point != nullptr &&
        SageInterface::getEnclosingSourceFile(insert_point)
            ->get_unparseHeaderFiles())
      Outliner::moveToFile(proto, insert_point->get_file_info());
    if (requires_external_linkage || Outliner::isSeparate(def_decl)) {
      const auto hasExternalOrDefaultStorage =
          [](SgFunctionDeclaration *declaration) {
            const SgStorageModifier &storage =
                declaration->get_declarationModifier().get_storageModifier();
            return storage.isDefault() || storage.isExtern();
          };
      if (!hasExternalOrDefaultStorage(proto) ||
          !hasExternalOrDefaultStorage(def_decl) ||
          !hasExternalOrDefaultStorage(first_non_def)) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[friend-function-linkage]: "
                "friend-visible outlined family does not have external or "
                "default storage\n");
        ROSE_ABORT();
      }
    } else {
      SageInterface::setStatic(proto);
      SageInterface::setStatic(def_decl);
      SageInterface::setStatic(first_non_def);
    }

  return proto;
}

//! Inserts a prototype into the original global scope of the outline target
static SgFunctionDeclaration *insertGlobalPrototype(
    SgFunctionDeclaration *def, FuncDeclList_t &friendFunctionPrototypeList,
    SgGlobal *scope,
    SgDeclarationStatement
        *default_target, // The enclosing function for the outlining target
    bool is_extern_c)    // Static functions can't be.
{
  SgFunctionDeclaration *prototype = NULL;
  SgFunctionDeclaration *source_canonical_before_insertion = NULL;

  if (def == NULL || scope == NULL || default_target == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[global-prototype-input]: definition=%p "
            "scope=%p default-target=%p must identify one exact source "
            "prototype transaction\n",
            static_cast<void *>(def), static_cast<void *>(scope),
            static_cast<void *>(default_target));
    ROSE_ABORT();
  }

  source_canonical_before_insertion = findExactCanonicalDeclarationInScope(
      def, friendFunctionPrototypeList, scope);
  if (source_canonical_before_insertion == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[source-prototype-canonical]: "
            "definition=%p source-global=%p friends=%zu has no exact source "
            "canonical declaration\n",
            static_cast<void *>(def), static_cast<void *>(scope),
            friendFunctionPrototypeList.size());
    ROSE_ABORT();
  }

  SgDeclarationStatement *insert_point =
      findClosestGlobalInsertPoint(default_target);
  if (insert_point == NULL) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[global-insertion-boundary]: "
            "default-target=%p has no exact global lexical boundary\n",
            static_cast<void *>(default_target));
    ROSE_ABORT();
  }
  for (SgFunctionDeclaration *friend_declaration :
       friendFunctionPrototypeList) {
    SgDeclarationStatement *friend_insert_point =
        findClosestGlobalInsertPoint(friend_declaration);
    if (friend_insert_point == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[global-insertion-boundary]: "
              "friend=%p has no exact global lexical owner\n",
              static_cast<void *>(friend_declaration));
      ROSE_ABORT();
    }
    if (declarationAppearsNoLaterThan(scope, friend_insert_point,
                                      insert_point)) {
      insert_point = friend_insert_point;
    }
  }
  prototype = insertGlobalPrototypeAtBoundary(
      def, scope, insert_point, source_canonical_before_insertion,
      is_extern_c || !friendFunctionPrototypeList.empty());

  // Complete the exact declaration-family transaction for every generated
  // friend that shared the replaced canonical identity.
  if (prototype != NULL) {
    SgFunctionDeclaration *canonical =
        isSgFunctionDeclaration(prototype->get_firstNondefiningDeclaration());
    SgFunctionSymbol *canonical_symbol =
        canonical != NULL
            ? isSgFunctionSymbol(canonical->get_symbol_from_symbol_table())
            : NULL;
    SgSymbolTable *canonical_symbol_table = scope->get_symbol_table();
    if (canonical != prototype || canonical_symbol == NULL ||
        canonical_symbol->get_symbol_basis() != canonical ||
        canonical->get_scope() != scope || canonical_symbol_table == NULL ||
        canonical_symbol->get_parent() != canonical_symbol_table ||
        !canonical_symbol_table->exists(canonical_symbol) ||
        (source_canonical_before_insertion != canonical &&
         source_canonical_before_insertion->get_firstNondefiningDeclaration() !=
             canonical)) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[global-prototype-canonical]: "
              "prototype=%p canonical=%p symbol=%p basis=%p prior=%p did not "
              "atomically replace the exact source declaration identity\n",
              static_cast<void *>(prototype), static_cast<void *>(canonical),
              static_cast<void *>(canonical_symbol),
              static_cast<void *>(canonical_symbol != NULL
                                      ? canonical_symbol->get_symbol_basis()
                                      : NULL),
              static_cast<void *>(source_canonical_before_insertion));
      ROSE_ABORT();
    }
    for (FuncDeclList_t::iterator i = friendFunctionPrototypeList.begin();
         i != friendFunctionPrototypeList.end(); ++i) {
      SgFunctionDeclaration *proto_i = *i;
      SgFunctionDeclaration *prior =
          proto_i != NULL ? isSgFunctionDeclaration(
                                proto_i->get_firstNondefiningDeclaration())
                          : NULL;
      if (proto_i == NULL ||
          (prior != source_canonical_before_insertion && prior != canonical)) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[friend-prototype-canonical]: "
                "friend=%p prior=%p expected-prior=%p canonical=%p is not a "
                "member of the exact source declaration family\n",
                static_cast<void *>(proto_i), static_cast<void *>(prior),
                static_cast<void *>(source_canonical_before_insertion),
                static_cast<void *>(canonical));
        ROSE_ABORT();
      }
      proto_i->set_firstNondefiningDeclaration(canonical);

      proto_i->set_definingDeclaration(def);

      SgClassDefinition *friend_owner =
          isSgClassDefinition(proto_i->get_parent());
      const size_t lexical_memberships =
          friend_owner != NULL
              ? static_cast<size_t>(
                    std::count(friend_owner->get_members().begin(),
                               friend_owner->get_members().end(), proto_i))
              : 0;
      if (proto_i->get_firstNondefiningDeclaration() != canonical ||
          proto_i->get_scope() != scope || friend_owner == NULL ||
          lexical_memberships != 1 ||
          !proto_i->get_declarationModifier().isFriend() ||
          proto_i->get_name() != canonical->get_name() ||
          proto_i->get_type() != canonical->get_type() ||
          proto_i->get_linkage() != canonical->get_linkage() ||
          canonical_symbol->get_symbol_basis() != canonical ||
          canonical_symbol->get_parent() != canonical_symbol_table ||
          !canonical_symbol_table->exists(canonical_symbol) ||
          proto_i->get_definingDeclaration() != def) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[friend-prototype-canonical]: "
                "friend=%p owner=%p lexical-memberships=%zu semantic-scope=%p "
                "canonical=%p canonical-symbol=%p basis=%p definition=%p did "
                "not join the exact source declaration family\n",
                static_cast<void *>(proto_i), static_cast<void *>(friend_owner),
                lexical_memberships, static_cast<void *>(proto_i->get_scope()),
                static_cast<void *>(canonical),
                static_cast<void *>(canonical_symbol),
                static_cast<void *>(canonical_symbol->get_symbol_basis()),
                static_cast<void *>(proto_i->get_definingDeclaration()));
        ROSE_ABORT();
      }
      SgDeclarationStatement *friend_boundary =
          findClosestGlobalInsertPoint(proto_i);
      if (friend_boundary == NULL ||
          !declarationAppearsNoLaterThan(scope, canonical, friend_boundary)) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[friend-prototype-order]: "
                "canonical=%p linkage=%s was not published before friend=%p "
                "owner=%p boundary=%p\n",
                static_cast<void *>(canonical),
                canonical->get_linkage().c_str(), static_cast<void *>(proto_i),
                static_cast<void *>(friend_owner),
                static_cast<void *>(friend_boundary));
        ROSE_ABORT();
      }
    }

    if (prototype->get_parent() != scope ||
        prototype->get_firstNondefiningDeclaration() != prototype ||
        def->get_firstNondefiningDeclaration() != prototype) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[global-prototype-canonical]: "
              "prototype=%p parent=%p scope=%p definition=%p "
              "definition-canonical=%p lost its exact source family after "
              "friend publication\n",
              static_cast<void *>(prototype),
              static_cast<void *>(prototype->get_parent()),
              static_cast<void *>(scope), static_cast<void *>(def),
              static_cast<void *>(def->get_firstNondefiningDeclaration()));
      ROSE_ABORT();
    }

    if (prototype->get_definingDeclaration() != def) {
      std::cerr << "REX_OUTLINER_INVARIANT[global-prototype]: an in-file "
                   "prototype must refer to its exact function definition\n";
      ROSE_ABORT();
    }
  }

  return prototype;
}

/*!
 *  \brief Given a 'friend' declaration, insert it into the given
 *  class definition.
 */
static SgFunctionDeclaration *
insertFriendDecl(const SgFunctionDeclaration *func, SgGlobal *sourceGlobal,
                 SgClassDefinition *cls_def) {
  ROSE_ASSERT(func != nullptr && sourceGlobal != nullptr && cls_def != nullptr);
  SgFunctionDeclaration *friend_proto =
      generateFriendPrototype(func, cls_def, sourceGlobal);
  ROSE_ASSERT(friend_proto->get_parent() == cls_def);
  ROSE_ASSERT(friend_proto->get_scope() == sourceGlobal);
  ROSE_ASSERT(cls_def->get_members().front() == friend_proto);

  Sg_File_Info *class_info = cls_def->get_file_info();
  const int class_physical_id =
      class_info != NULL ? class_info->get_physical_file_id() : -1;
  if (class_physical_id < 0) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[friend-ownership]: target class for "
            "friend=%s has no exact physical ownership\n",
            friend_proto->get_name().str());
    ROSE_ABORT();
  }
  if (friend_proto->get_file_info() == NULL ||
      friend_proto->get_file_info()->get_physical_file_id() !=
          class_physical_id ||
      !friend_proto->get_file_info()->isTransformation() ||
      !friend_proto->get_file_info()->isOutputInCodeGeneration()) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[friend-ownership]: friend=%s was not "
            "published by its typed lexical builder in physical file=%d\n",
            friend_proto->get_name().str(), class_physical_id);
    ROSE_ABORT();
  }

  // DQ (6/4/2019): Need to mark this as a modification, so that it will be
  // detected as something to trigger the output of the header file when the
  // class declaration appears in a header file. Maybe the insert function
  // should do this?
  friend_proto->markAsModified();
  cls_def->markAsModified();
  return friend_proto;
}

/*!
 *  \brief Returns 'true' if the given declaration statement is marked
 *  as 'private' or 'protected'.
 */
static bool isProtPriv(const SgDeclarationStatement *decl) {
  if (decl) {
    const SgAccessModifier &decl_access_mod =
        decl->get_declarationModifier().get_accessModifier();
    const SgDeclarationStatement *const chain_declarations[] = {
        decl, decl->get_firstNondefiningDeclaration(),
        decl->get_definingDeclaration()};
    for (const SgDeclarationStatement *chain_decl : chain_declarations) {
      if (chain_decl != NULL &&
          !(chain_decl->get_declarationModifier().get_accessModifier() ==
            decl_access_mod)) {
        fprintf(stderr,
                "REX_OUTLINER_INVARIANT[declaration-chain-access]: "
                "declaration=%p/%s chain=%p/%s has incongruent access\n",
                static_cast<const void *>(decl), decl->class_name().c_str(),
                static_cast<const void *>(chain_decl),
                chain_decl->class_name().c_str());
        ROSE_ABORT();
      }
    }
    if (decl_access_mod.isPrivate() || decl_access_mod.isProtected())
      return true;
    if (decl_access_mod.isDefault()) {
      const SgScopeStatement *decl_scope = decl->get_scope();
      const SgClassDefinition *class_def = isSgClassDefinition(decl_scope);
      if (class_def != NULL && class_def->get_declaration()->get_class_type() ==
                                   SgClassDeclaration::e_class) {
        return true;
      }
    }
  }

  return false;
}

static bool classHasNonPublicConstructor(SgClassDefinition *cl_def) {
  if (cl_def == NULL)
    return false;
  for (SgDeclarationStatement *member : cl_def->get_members()) {
    SgMemberFunctionDeclaration *func_decl =
        isSgMemberFunctionDeclaration(member);
    if (func_decl == NULL)
      continue;
    if (!func_decl->get_specialFunctionModifier().isConstructor())
      continue;
    if (isProtPriv(func_decl))
      return true;
  }
  return false;
}

// The function or variable that an expression names
static SgDeclarationStatement *namedDeclaration(SgNode *use) {
  if (auto *variable = isSgVarRefExp(use)) {
    SgInitializedName *name = variable->get_symbol()->get_declaration();
    return isSgClassDefinition(name->get_scope()) != nullptr
               ? name->get_declaration()
               : nullptr;
  }
  if (auto *function = isSgFunctionRefExp(use))
    return function->get_symbol()->get_declaration();
  if (auto *function = isSgMemberFunctionRefExp(use))
    return function->get_symbol()->get_declaration();
  if (auto *function = isSgTemplateMemberFunctionRefExp(use))
    return function->get_symbol()->get_declaration();
  auto *name = isSgNonrealRefExp(use);
  if (name == nullptr)
    return nullptr;
  if (SgFunctionDeclaration *function =
          name->get_resolved_function_declaration())
    return function;
  return name->get_resolved_variable_declaration();
}

// An instance of a member template is as accessible as the template.
static SgDeclarationStatement *
withoutInstantiation(SgDeclarationStatement *declaration) {
  SgDeclarationStatement *pattern = nullptr;
  if (auto *function = isSgTemplateInstantiationFunctionDecl(declaration))
    pattern = function->get_templateDeclaration();
  else if (auto *function =
               isSgTemplateInstantiationMemberFunctionDecl(declaration))
    pattern = function->get_templateDeclaration();
  else if (auto *record = isSgTemplateInstantiationDecl(declaration))
    pattern = record->get_templateDeclaration();
  return pattern != nullptr ? pattern : declaration;
}

static bool isMemberOfObject(SgNode *use) {
  return isSgDotExp(use->get_parent()) != nullptr ||
         isSgArrowExp(use->get_parent()) != nullptr;
}

// The classes that hide the function or variable that an expression names.
// Without an object, the expression also names the classes around it.
static std::vector<SgClassDefinition *> classesThatHide(SgNode *use) {
  std::vector<SgClassDefinition *> classes;
  const bool has_object = isMemberOfObject(use);
  SgDeclarationStatement *declaration = namedDeclaration(use);
  while (declaration != nullptr) {
    auto *owner = isSgClassDefinition(declaration->get_scope());
    if (owner == nullptr)
      break;
    if (isProtPriv(withoutInstantiation(declaration)))
      classes.push_back(owner);
    declaration = has_object ? nullptr : owner->get_declaration();
  }
  return classes;
}

static bool
hasExactDeclaringClassSurface(SgDeclarationStatement *declaration,
                              SgClassDefinition *declaringClass,
                              std::set<SgDeclarationStatement *> &visited) {
  if (declaration == NULL || declaringClass == NULL ||
      declaration->get_scope() != declaringClass ||
      !visited.insert(declaration).second) {
    return false;
  }

  if (declaration->get_parent() == declaringClass) {
    return std::count(declaringClass->get_members().begin(),
                      declaringClass->get_members().end(), declaration) == 1;
  }

  if (SgDeclarationGroupStatement *group =
          isSgDeclarationGroupStatement(declaration->get_parent())) {
    group->validate();
    return group->get_scope() == declaringClass &&
           group->get_parent() == declaringClass &&
           std::count(group->get_declarations().begin(),
                      group->get_declarations().end(), declaration) == 1 &&
           std::count(declaringClass->get_members().begin(),
                      declaringClass->get_members().end(), group) == 1;
  }

  if (SgAuxiliaryDeclarationList *auxiliary =
          isSgAuxiliaryDeclarationList(declaration->get_parent())) {
    auxiliary->validate_semantic_non_output_role();
    if (auxiliary->get_parent() != declaringClass ||
        declaringClass->get_auxiliary_declarations() != auxiliary ||
        std::count(auxiliary->get_declarations().begin(),
                   auxiliary->get_declarations().end(), declaration) != 1) {
      return false;
    }
    SgDeclarationStatement *definition =
        isSgDeclarationStatement(declaration->get_definingDeclaration());
    return definition != NULL && definition != declaration &&
           definition->get_firstNondefiningDeclaration() == declaration &&
           hasExactDeclaringClassSurface(definition, declaringClass, visited);
  }

  if (SgDeclarationScope *declarationScope =
          isSgDeclarationScope(declaration->get_parent())) {
    const std::vector<SgNode *> successors =
        declarationScope->get_traversalSuccessorContainer();
    if (std::count(successors.begin(), successors.end(), declaration) != 1) {
      return false;
    }
    SgNode *scopeOwner =
        SageBuilder::getDeclarationScopeOwner(declarationScope);
    if (scopeOwner == declaringClass) {
      return true;
    }
    SgDeclarationStatement *ownerDeclaration =
        isSgDeclarationStatement(scopeOwner);
    return ownerDeclaration != NULL && ownerDeclaration != declaration &&
           hasExactDeclaringClassSurface(ownerDeclaration, declaringClass,
                                         visited);
  }

  return false;
}

/*!
 *  This function need to be recursive. It may involves a chain of base types
 * and some types in the middle are private class types. The deepest base type
 * may not be a private type.
 */
SgClassDefinition *Outliner::classWithHiddenType(SgType *t) {
  if (t) {
    // check self
    if (t && isSgNamedType(t)) {
      SgNamedType *named = isSgNamedType(t);
      ROSE_ASSERT(named);
      SgDeclarationStatement *decl = named->get_declaration();
      // A dependent name can stand for a known member of a class template.
      if (auto *use = isSgNonrealDecl(decl);
          use != NULL && use->get_templateDeclaration() != NULL)
        decl = use->get_templateDeclaration();
      if (isProtPriv(decl)) {
        // Access to a non-public named type is granted by the class that owns
        // the declaration, regardless of whether the type itself is a class,
        // enum, or typedef.  Using a nested class's own definition here grants
        // friendship in the wrong class; casting also loses private enum and
        // typedef declarations entirely.
        SgClassDefinition *declaring_class =
            decl != NULL ? isSgClassDefinition(decl->get_scope()) : NULL;
        std::set<SgDeclarationStatement *> visited;
        if (declaring_class == NULL ||
            !hasExactDeclaringClassSurface(decl, declaring_class, visited)) {
          fprintf(stderr,
                  "REX_OUTLINER_INVARIANT[private-type-owner]: "
                  "declaration=%p/%s parent=%p/%s scope=%p/%s is non-public "
                  "but has no exact declaring-class owner\n",
                  static_cast<void *>(decl),
                  decl != NULL ? decl->class_name().c_str() : "<null>",
                  static_cast<void *>(decl != NULL ? decl->get_parent() : NULL),
                  decl != NULL && decl->get_parent() != NULL
                      ? decl->get_parent()->class_name().c_str()
                      : "<null>",
                  static_cast<void *>(decl != NULL ? decl->get_scope() : NULL),
                  decl != NULL && decl->get_scope() != NULL
                      ? decl->get_scope()->class_name().c_str()
                      : "<null>");
          ROSE_ABORT();
        }
        return declaring_class;
      }
    }

    // recursively check base type if any
    if (SgModifierType *m_type = isSgModifierType(t))
      return Outliner::classWithHiddenType(m_type->get_base_type());
    else if (SgPointerType *p_type = isSgPointerType(t))
      return Outliner::classWithHiddenType(p_type->get_base_type());
    else if (SgArrayType *a_type = isSgArrayType(t))
      return Outliner::classWithHiddenType(a_type->get_base_type());
    else if (SgReferenceType *r_type = isSgReferenceType(t))
      return Outliner::classWithHiddenType(r_type->get_base_type());
    else if (SgTypedefType *t_type = isSgTypedefType(t))
      return Outliner::classWithHiddenType(t_type->get_base_type());
  }

  return NULL;
}

// An implicit instantiation has the friends of its template.
static SgClassDefinition *definitionInSource(SgClassDefinition *definition) {
  auto *instantiation =
      isSgTemplateInstantiationDecl(definition->get_declaration());
  if (instantiation == NULL || instantiation->isSpecialization())
    return definition;
  auto *pattern = isSgClassDeclaration(
      instantiation->get_templateDeclaration()->get_definingDeclaration());
  ROSE_ASSERT(pattern != NULL && pattern->get_definition() != NULL);
  return pattern->get_definition();
}

// The class of an object, an element of an array or, if the type depends on a
// template parameter, the template of its class.
static SgClassDefinition *definitionOfClass(SgType *type) {
  type = Rose::AST::unspelledType(type);
  while (auto *array = isSgArrayType(type))
    type = Rose::AST::unspelledType(array->get_base_type());
  SgClassDeclaration *declaration = nullptr;
  if (auto *class_type = isSgClassType(type))
    declaration = isSgClassDeclaration(class_type->get_declaration());
  else if (auto *nonreal = isSgNonrealType(type))
    declaration = isSgClassDeclaration(
        isSgNonrealDecl(nonreal->get_declaration())->get_templateDeclaration());
  if (declaration != nullptr)
    declaration = isSgClassDeclaration(declaration->get_definingDeclaration());
  return declaration != nullptr
             ? definitionInSource(declaration->get_definition())
             : nullptr;
}

SgClassDefinition *Outliner::classWithHiddenCopyConstructor(SgType *type) {
  SgClassDefinition *definition = definitionOfClass(type);
  if (definition == nullptr)
    return nullptr;
  for (SgDeclarationStatement *member : definition->get_members()) {
    auto *function = isSgMemberFunctionDeclaration(member);
    if (function != nullptr &&
        function->get_functionModifier().getCopyMoveKind() ==
            SgFunctionModifier::e_copy_constructor &&
        isProtPriv(function))
      return definition;
  }
  return nullptr;
}

// The class that hides a member, which only an instance of a template finds:
// the `n` of `x.n`, if the type of x is `Item<T>`.
static SgClassDefinition *isProtPrivMember(SgNonrealRefExp *member) {
  auto *access = isSgBinaryOp(member->get_parent());
  if ((isSgDotExp(access) == nullptr && isSgArrowExp(access) == nullptr) ||
      access->get_rhs_operand() != member)
    return nullptr;
  SgType *type =
      Outliner::captureValueType(access->get_lhs_operand()->get_type());
  if (isSgArrowExp(access) != nullptr) {
    auto *pointer = isSgPointerType(Rose::AST::unspelledType(type));
    if (pointer == nullptr)
      return nullptr;
    type = pointer->get_base_type();
  }
  SgClassDefinition *definition = definitionOfClass(type);
  if (definition == nullptr)
    return nullptr;
  const SgName name = member->get_symbol()->get_name();
  for (SgSymbol *symbol = definition->lookup_symbol(name); symbol != nullptr;
       symbol = definition->next_any_symbol())
    if (auto *variable = isSgVariableSymbol(symbol)) {
      if (isProtPriv(variable->get_declaration()->get_declaration()))
        return definition;
    } else if (auto *function = isSgFunctionSymbol(symbol)) {
      if (isProtPriv(function->get_declaration()))
        return definition;
    }
  return nullptr;
}

static bool isSameClass(SgClassDeclaration *declaration,
                        SgClassDefinition *definition) {
  return withoutInstantiation(declaration)->get_firstNondefiningDeclaration() ==
         withoutInstantiation(definition->get_declaration())
             ->get_firstNondefiningDeclaration();
}

// Calls a function for a class and its bases until it returns true.  It gets
// whether only the class and its friends can reach the members of a base.
static bool
anyBase(SgClassDefinition *definition, bool is_hidden,
        const std::function<bool(SgClassDefinition *, bool)> &matches) {
  if (matches(definition, is_hidden))
    return true;
  for (SgBaseClass *base : definition->get_inheritances()) {
    SgClassDeclaration *declaration = base->get_base_class();
    declaration =
        declaration != nullptr
            ? isSgClassDeclaration(declaration->get_definingDeclaration())
            : nullptr;
    ROSE_ASSERT(base->get_baseClassModifier() != nullptr);
    const SgAccessModifier &access =
        base->get_baseClassModifier()->get_accessModifier();
    const bool is_public =
        access.isPublic() || (access.isDefault() &&
                              definition->get_declaration()->get_class_type() !=
                                  SgClassDeclaration::e_class);
    if (declaration != nullptr && anyBase(declaration->get_definition(),
                                          is_hidden || !is_public, matches))
      return true;
  }
  return false;
}

// Whether a class hides a member or, unless an object stands in front of the
// name, one of the classes around it.  A base is hidden, too, if the
// inheritance isn't public.
static bool hidesDeclaration(SgClassDefinition *definition,
                             SgDeclarationStatement *declaration,
                             bool has_object = false) {
  auto *use = isSgNonrealDecl(declaration);
  // An instance of a dependent template names the template first.
  while (use != nullptr && use->get_templateDeclaration() != nullptr) {
    declaration = use->get_templateDeclaration();
    use = isSgNonrealDecl(declaration);
  }
  if (use != nullptr) {
    // The type of the object can depend on a template parameter.
    return anyBase(
        definition, false, [use](SgClassDefinition *base, bool is_hidden) {
          for (SgSymbol *symbol = base->lookup_symbol(use->get_name());
               symbol != nullptr; symbol = base->next_any_symbol()) {
            auto *member =
                isSgAliasSymbol(symbol) == nullptr
                    ? SageInterface::getEnclosingNode<SgDeclarationStatement>(
                          symbol->get_symbol_basis(), true)
                    : nullptr;
            if (member != nullptr && (is_hidden || isProtPriv(member)))
              return true;
          }
          return false;
        });
  }
  while (declaration != nullptr) {
    declaration = withoutInstantiation(declaration);
    auto *owner = isSgClassDefinition(declaration->get_scope());
    auto *record = isSgClassDeclaration(declaration);
    if (anyBase(
            definition, false, [&](SgClassDefinition *base, bool is_hidden) {
              if (is_hidden && record != nullptr && isSameClass(record, base))
                return true;
              return owner != nullptr &&
                     isSameClass(owner->get_declaration(), base) &&
                     (is_hidden || isProtPriv(declaration));
            }))
      return true;
    declaration =
        owner != nullptr && !has_object ? owner->get_declaration() : nullptr;
  }
  return false;
}

// In templates, `object + 1` doesn't name the operator of the object's class.
static bool hidesOperator(SgClassDefinition *definition) {
  return anyBase(
      definition, false, [](SgClassDefinition *base, bool is_hidden) {
        const auto &members = base->get_members();
        return std::any_of(
            members.begin(), members.end(),
            [is_hidden, base](SgDeclarationStatement *member) {
              auto *function = isSgFunctionDeclaration(member);
              // Friends are no members.
              if (function == nullptr || function->get_scope() != base)
                return false;
              const auto &kind = function->get_specialFunctionModifier();
              return (kind.isOperator() || kind.isConversion()) &&
                     (is_hidden || isProtPriv(function));
            });
      });
}

namespace {
// Searches code for something that a class hides.
class HiddenMemberSearch {
public:
  explicit HiddenMemberSearch(SgClassDefinition *definition)
      : definition(definition), hides_operator(hidesOperator(definition)) {}

  bool isInTree(SgNode *root) {
    const std::vector<SgNode *> nodes = ASTtools::writtenNodes(root);
    return std::any_of(nodes.begin(), nodes.end(),
                       [this](SgNode *node) { return isInNode(node); });
  }

private:
  bool isInNode(SgNode *node) {
    SgDeclarationStatement *declaration = namedDeclaration(node);
    auto *cast = isSgCastExp(node);
    const bool is_implicit =
        cast != nullptr && cast->cast_type() == SgCastExp::e_implicit_cast;
    if (is_implicit && isHiddenBase(cast->get_type()))
      return true;
    // The source doesn't write the other types of implicit conversions, or
    // those of a function and of a call's result.
    auto *object = isSgConstructorInitializer(node);
    const bool has_written_types =
        !is_implicit && declaration == nullptr &&
        isSgFunctionCallExp(node) == nullptr &&
        (object == nullptr || object->get_need_name());
    if (auto *enumerator = isSgEnumVal(node))
      declaration = enumerator->get_declaration();
    if (declaration != nullptr &&
        isInMember(declaration, isMemberOfObject(node)))
      return true;
    if (auto *name = isSgNonrealRefExp(node))
      if (isInName(name->get_symbol()->get_declaration()))
        return true;
    if (has_written_types)
      for (const auto &member : node->returnDataMemberPointers())
        if (isInType(isSgType(member.first)))
          return true;
    return hides_operator && isOperand(isSgExpression(node));
  }

  // Only the class and its friends can convert a pointer to such a base.
  bool isHiddenBase(SgType *type) const {
    SgClassType *record = Rose::AST::resolvedClassType(type, true);
    if (record == nullptr)
      return false;
    auto *target = isSgClassDeclaration(record->get_declaration());
    return anyBase(definition, false,
                   [target](SgClassDefinition *base, bool is_hidden) {
                     return is_hidden && isSameClass(target, base);
                   });
  }

  // Without an object, the name of a member needs the class in front of it.
  bool isInMember(SgDeclarationStatement *member, bool has_object) {
    if (hidesDeclaration(definition, member, has_object))
      return true;
    auto *owner = isSgClassDefinition(member->get_scope());
    return !has_object && owner != nullptr &&
           isInType(owner->get_declaration()->get_type());
  }

  // A dependent name has its qualifiers as owners of its scope.
  bool isInName(SgNonrealDecl *use) {
    for (; use != nullptr;
         use = isSgNonrealDecl(SageBuilder::getDeclarationScopeOwner(
             isSgDeclarationScope(use->get_scope()))))
      if (!use->get_is_template_param() && hidesDeclaration(definition, use))
        return true;
    return false;
  }

  bool isInType(SgType *type) {
    if (type == nullptr || !visited.insert(type).second)
      return false;
    if (auto *named = isSgNamedType(type)) {
      SgDeclarationStatement *declaration = named->get_declaration();
      auto *use = isSgNonrealDecl(declaration);
      if (use != nullptr ? isInName(use)
                         : hidesDeclaration(definition, declaration))
        return true;
    }
    for (SgTemplateArgument *argument : ASTtools::templateArgumentsOf(type))
      if (isInType(argument->get_type()))
        return true;
    for (SgExpression *expression : ASTtools::expressionsOf(type))
      if (isInTree(expression))
        return true;
    // Another type can have a hidden one as its public name.
    if (isSgTypedefType(type) != nullptr)
      return false;
    const auto parts = type->getInternalTypes();
    return std::any_of(parts.begin(), parts.end(),
                       [this](SgType *part) { return isInType(part); });
  }

  // Whether an expression can be an operand of the class's operators
  bool isOperand(SgExpression *object) const {
    if (object == nullptr || !object->has_semantic_value_type() ||
        isSgExpression(object->get_parent()) == nullptr ||
        isMemberOfObject(object))
      return false;
    SgClassDefinition *record =
        definitionOfClass(Rose::AST::referencedType(object->get_type()));
    return record != nullptr &&
           isSameClass(record->get_declaration(), definition);
  }

  SgClassDefinition *const definition;
  const bool hides_operator;
  std::set<SgType *> visited;
};
} // namespace

// The classes around the region of an outlined function whose private and
// protected members the function uses.  Changing a class in a header would need
// the header in the output, and a class in a function can't have a template as
// a friend.
static std::set<SgClassDefinition *> classesAround(SgFunctionDeclaration *func,
                                                   SgStatement *region) {
  std::set<SgClassDefinition *> classes;
  const int file = SageInterface::getEnclosingSourceFile(region)
                       ->get_file_info()
                       ->get_physical_file_id();
  SgNode *node = region;
  while (isSgGlobal(node) == nullptr) {
    auto *function = isSgFunctionDeclaration(node);
    if (function != nullptr && isSgClassDefinition(function->get_scope()))
      node = function->get_scope();
    else
      node = node->get_parent();
    auto *definition = isSgClassDefinition(node);
    if (definition != nullptr &&
        definition->get_file_info()->get_physical_file_id() == file &&
        SageInterface::getEnclosingNode<SgFunctionDefinition>(definition) ==
            nullptr &&
        HiddenMemberSearch(definition).isInTree(func))
      classes.insert(definition);
  }
  return classes;
}

/*!
 *  \brief Inserts all necessary friend declarations.
 *
 *  \returns A list of all generated friend declarations.
 *  func: the generated outlined function
 *  scope: the global scope that the functions belong to
 *  region: the code that it was made from
 */
static FuncDeclList_t insertFriendDecls(SgFunctionDeclaration *func,
                                        SgGlobal *scope, SgBasicBlock *region) {
  ROSE_ASSERT(func != nullptr && scope != nullptr);

  // Collect a list of all classes that need a 'friend' decl.
  // The outlining target has accesses to those classes' private/protected
  // members
  typedef set<SgClassDefinition *> ClassDefSet_t;
  ClassDefSet_t classes;

  auto add = [func, &classes](SgClassDefinition *definition) {
    // Local classes and lambdas move with the code that uses them.
    if (!SageInterface::isAncestor(func, definition))
      classes.insert(definitionInSource(definition));
  };
  for (SgClassDefinition *definition : classesAround(func, region))
    add(definition);

  // better algorithm in one pass to find all types of nodes
  RoseAst ast(func);
  for (RoseAst::iterator i = ast.begin(); i != ast.end(); ++i) {
    SgClassDefinition *cl_def = NULL;
    const std::vector<SgClassDefinition *> hiding = classesThatHide(*i);
    std::for_each(hiding.begin(), hiding.end(), add);
    // variable declarations may use some private types.
    if (SgInitializedName *init_name = isSgInitializedName(*i)) {
      cl_def = Outliner::classWithHiddenType(init_name->get_type());
      // The structure around a private array copies the elements.
      if (cl_def == NULL && isSgClassDefinition(init_name->get_scope()))
        cl_def = classWithHiddenCopyConstructor(init_name->get_type());
    } else if (SgVarRefExp *v_ref = isSgVarRefExp(*i)) {
      if (hiding.empty()) {
        cl_def = Outliner::classWithHiddenType(v_ref->get_type());
        // The region of the clause copies the variable.
        if (cl_def == NULL && v_ref->get_parent() != NULL &&
            isSgOmpFirstprivateClause(v_ref->get_parent()->get_parent()))
          cl_def = classWithHiddenCopyConstructor(
              captureValueType(v_ref->get_type()));
      }
    } else if (SgEnumVal *v_ref = isSgEnumVal(*i)) {
      // EnumVal may have a private type: TODO: all expressions should be
      // check against private type
      if (enable_debug) {
        ROSE_ASSERT(v_ref->get_type() != NULL);
        printf("Calling classWithHiddenType(): v_ref->get_type() = %p = %s \n",
               v_ref->get_type(), v_ref->get_type()->class_name().c_str());
      }
      cl_def = Outliner::classWithHiddenType(v_ref->get_type());
    } else if (auto *member = isSgNonrealRefExp(*i))
      cl_def = isProtPrivMember(member);
    else if (SgConstructorInitializer *ctor = isSgConstructorInitializer(*i)) {
      // C++ constructors are called through SgConstructorInitializer, not
      // SgMemberFunctionRefExp.
      SgMemberFunctionDeclaration *fuc_decl = ctor->get_declaration();
      SgClassDeclaration *cls_decl = ctor->get_class_decl();
      if (!cls_decl) {
        printf("Warning: calling classes.insert() friend decl: constructor "
               "has no class declaration = %p = %s \n",
               ctor, ctor->class_name().c_str());
        continue;
      } else {
        SgClassDeclaration *def_cls_decl =
            isSgClassDeclaration(cls_decl->get_definingDeclaration());
        if (!def_cls_decl) {
          printf("Calling classes.insert(): constructor's class declaration "
                 "has no defining declaration = %p = %s \n",
                 ctor, ctor->class_name().c_str());
          continue;
        }

        SgClassDefinition *class_def = def_cls_decl->get_definition();
        if (fuc_decl != NULL) {
          if (isProtPriv(fuc_decl))
            cl_def = class_def;
        } else if (classHasNonPublicConstructor(class_def)) {
          cl_def = class_def;
        }
      }
    }

    if (cl_def != NULL)
      add(cl_def);
  } // end for RoseAst iterator

  FuncDeclList_t friends;
  for (SgClassDefinition *definition : classes) {
    SgFunctionDeclaration *declaration =
        insertFriendDecl(func, scope, definition);
    if (declaration->get_scope() != scope ||
        declaration->get_definingDeclaration() != func) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[friend-family-policy]: friend=%p "
              "semantic-scope=%p definition=%p did not join the family of the "
              "outlined function\n",
              static_cast<void *>(declaration),
              static_cast<void *>(declaration->get_scope()),
              static_cast<void *>(declaration->get_definingDeclaration()));
      ROSE_ABORT();
    }
    friends.push_back(declaration);
  }
  return friends;
}

// Do blocks of the function declare variables or functions of the file?
static bool declaresNamesOfFile(SgFunctionDeclaration *function) {
  const auto declarations = NodeQuery::querySubTree(function->get_definition(),
                                                    V_SgDeclarationStatement);
  return std::any_of(
      declarations.begin(), declarations.end(), [](SgNode *declaration) {
        return SageInterface::getLocalExternScope(
                   isSgDeclarationStatement(declaration)) != nullptr;
      });
}

void Outliner::refuseCLinkage(SgFunctionDeclaration *function) {
  const Sg_File_Info *position = function->get_file_info();
  std::cerr << "REX_OUTLINER_UNSUPPORTED[c-linkage]: "
            << position->get_physical_filename() << ":"
            << position->get_physical_line() << ": '"
            << function->get_name().getString()
            << "' has C linkage, but needs an `extern \"C\"` outside of "
               "functions for that"
            << std::endl;
  ROSE_ABORT();
}

// A declaration without `extern "C"` has C linkage, too, if an earlier one has.
static bool hasCLinkage(SgFunctionDeclaration *declaration,
                        SgFunctionDeclaration *outlined) {
  const auto declarations = NodeQuery::querySubTree(
      SageInterface::getGlobalScope(declaration), V_SgFunctionDeclaration);
  return std::any_of(
      declarations.begin(), declarations.end(), [&](SgNode *node) {
        return isSgFunctionDeclaration(node)
                       ->get_firstNondefiningDeclaration() ==
                   declaration->get_firstNondefiningDeclaration() &&
               !SageInterface::isAncestor(outlined, node) &&
               SageInterface::isInExternC(node);
      });
}

// Has the outlined function to be `extern "C"` for the functions that its
// blocks declare?
static bool declaresCFunctions(SgFunctionDeclaration *function,
                               SgNode *region) {
  const bool is_in_extern_c = SageInterface::isInExternC(region);
  SgFunctionDeclaration *c_function = nullptr, *other = nullptr;
  for (SgNode *node : NodeQuery::querySubTree(function->get_definition(),
                                              V_SgFunctionDeclaration)) {
    auto *declaration = isSgFunctionDeclaration(node);
    if (SageInterface::getLocalExternScope(declaration) == nullptr)
      continue;
    // A separate file doesn't have the earlier declarations.
    (is_in_extern_c || (Outliner::isSeparate(function) &&
                        hasCLinkage(declaration, function))
         ? c_function
         : other) = declaration;
  }
  if (c_function != nullptr &&
      (other != nullptr ||
       isSgTemplateFunctionDeclaration(function) != nullptr))
    Outliner::refuseCLinkage(c_function);
  return c_function != nullptr;
}

// =====================================================================
//! Insert func into the global scope of the target's original enclosing
//! function, and insert the necessary declarations there.  Returns the
//! declaration that calls refer to.

SgFunctionDeclaration *Outliner::insert(SgFunctionDeclaration *func,
                                        SgScopeStatement *scope,
                                        SgBasicBlock *target_outlined_code) {
  ROSE_ASSERT(func != NULL && scope != NULL);
  ROSE_ASSERT(Outliner::isValidOutliningScope(scope));
  ROSE_ASSERT(target_outlined_code != NULL);

  ROSE_ASSERT(func->get_parameterList()->get_parent() != NULL);

  SgFunctionDeclaration *target_func = const_cast<SgFunctionDeclaration *>(
      SageInterface::getEnclosingFunctionDeclaration(target_outlined_code));
  ROSE_ASSERT(target_func != NULL);

  ROSE_ASSERT(target_func->get_parameterList()->get_parent() != NULL);

  SgGlobal *src_global = SageInterface::getGlobalScope(target_func);
  ROSE_ASSERT(src_global != NULL);
  ROSE_ASSERT(scope == src_global);

  // Make sure this is a defining function
  ROSE_ASSERT(func->get_definition() != NULL);
  ROSE_ASSERT(func->get_definingDeclaration() != NULL);
  ROSE_ASSERT(func->get_definingDeclaration() == func);

  SgSourceFile *enclosingSourceFile = getEnclosingSourceFile(scope, false);
  ROSE_ASSERT(enclosingSourceFile != NULL);

  int enclosingSourceFileId =
      enclosingSourceFile->get_file_info()->get_physical_file_id();
  if (enclosingSourceFileId < 0) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[generated-function-ownership]: "
            "target source=%s has no exact physical file id\n",
            enclosingSourceFile->getFileName().c_str());
    ROSE_ABORT();
  }

  ROSE_ASSERT(func->get_definingDeclaration()->get_file_info() != NULL);
  ROSE_ASSERT(func->get_definingDeclaration()->get_startOfConstruct() != NULL);
  ROSE_ASSERT(func->get_definingDeclaration()->get_endOfConstruct() != NULL);

  ROSE_ASSERT(func->get_definition()->get_body()->get_parent() ==
              func->get_definition());
  // generateFunction() publishes the defining declaration in its final source
  // scope.  Insertion validates that exact construction-time ownership instead
  // of transferring it out of a semantic holding container.
  ROSE_ASSERT(func->get_scope() == scope);
  ROSE_ASSERT(func->get_parent() == scope);
  ROSE_ASSERT(scope->statementExistsInScope(func));

  // generateFunction() and every subsequent body mutation publish or relocate
  // their exact source surfaces at the point where ownership changes.  This
  // insertion boundary only validates that completed transaction; republishing
  // the whole function here would be a late repair that could overwrite stale
  // physical provenance from an earlier producer.
  if (func->get_parent() != scope || !scope->statementExistsInScope(func) ||
      func->get_scope() != scope || func->get_file_info() == NULL ||
      func->get_file_info()->get_physical_file_id() != enclosingSourceFileId ||
      !func->get_file_info()->isOutputInCodeGeneration()) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[generated-function-ownership]: "
            "function=%p name=%s lost exact structural or physical source "
            "ownership after insertion\n",
            static_cast<void *>(func), func->get_name().str());
    ROSE_ABORT();
  }

  // Insert all necessary 'friend' declarations.
  FuncDeclList_t friendFunctionPrototypeList =
      insertFriendDecls(func, src_global, target_outlined_code);
  SgFunctionDeclaration *sourceFileFunctionPrototype = NULL;

  // insert a pointer to function declaration if use_dlopen is true
  // insert it into the original global scope
  // No need to generate this declaration if we use the simple call convention.
  if (use_dlopen && !use_dlopen_simple && isSeparate(func)) {
    SgStatement *insertion_anchor =
        SageInterface::prepareStatementInsertionAnchor(target_outlined_code);
    SgScopeStatement *insertion_scope = insertion_anchor->get_scope();
    if (insertion_scope == NULL) {
      fprintf(stderr,
              "REX_OUTLINER_INVARIANT[dlopen-pointer-insertion]: anchor=%p/%s "
              "has no exact post-normalization lexical scope\n",
              static_cast<void *>(insertion_anchor),
              insertion_anchor->class_name().c_str());
      ROSE_ABORT();
    }

    // void (*OUT_xxx__p) (void**); // this parameter type depends on the number
    // of variables. If zero variables, empty parameter.
    SgFunctionParameterTypeList *tlist = buildFunctionParameterTypeList();
    // Only if func's argument list is not emtpy
    SgFunctionParameterTypeList *func_para_type_list =
        func->get_type()->get_argument_list();
    if (func_para_type_list->get_arguments().size() > 0)
      tlist->append_argument(
          buildPointerType(buildPointerType(buildVoidType())));

    SgFunctionType *ftype =
        buildFunctionType(buildVoidType(), tlist); // func->get_type();
    string var_name = func->get_name().getString() + "p";
    SgVariableDeclaration *ptofunc = buildVariableDeclaration(
        var_name, buildPointerType(ftype), NULL, insertion_scope);
    SageInterface::insertStatementBefore(insertion_anchor, ptofunc);
  }
  // Insert a single, global prototype (i.e., a first non-defining declaration),
  // which specifies the linkage property of 'func'.

  const bool is_extern_c = declaresCFunctions(func, target_func);
  sourceFileFunctionPrototype = insertGlobalPrototype(
      func, friendFunctionPrototypeList, src_global, target_func, is_extern_c);

  SgFunctionDeclaration *source_first_nondef =
      sourceFileFunctionPrototype != NULL
          ? isSgFunctionDeclaration(
                sourceFileFunctionPrototype->get_firstNondefiningDeclaration())
          : NULL;
  SgFunctionSymbol *sourceFileFunctionPrototypeSymbol =
      source_first_nondef != NULL
          ? isSgFunctionSymbol(
                source_first_nondef->get_symbol_from_symbol_table())
          : NULL;
  if (sourceFileFunctionPrototype == NULL || source_first_nondef == NULL ||
      source_first_nondef->get_firstNondefiningDeclaration() !=
          source_first_nondef ||
      sourceFileFunctionPrototype->get_firstNondefiningDeclaration() !=
          source_first_nondef ||
      sourceFileFunctionPrototypeSymbol == NULL ||
      sourceFileFunctionPrototypeSymbol->get_declaration() !=
          source_first_nondef ||
      sourceFileFunctionPrototype->get_definingDeclaration() != func ||
      source_first_nondef->get_definingDeclaration() != func) {
    fprintf(
        stderr,
        "REX_OUTLINER_INVARIANT[source-prototype-chain]: "
        "prototype=%p canonical=%p symbol=%p symbol-declaration=%p "
        "prototype-definition=%p canonical-definition=%p "
        "expected-definition=%p does not identify one exact source "
        "declaration family\n",
        static_cast<void *>(sourceFileFunctionPrototype),
        static_cast<void *>(source_first_nondef),
        static_cast<void *>(sourceFileFunctionPrototypeSymbol),
        static_cast<void *>(
            sourceFileFunctionPrototypeSymbol != NULL
                ? sourceFileFunctionPrototypeSymbol->get_declaration()
                : NULL),
        static_cast<void *>(
            sourceFileFunctionPrototype != NULL
                ? sourceFileFunctionPrototype->get_definingDeclaration()
                : NULL),
        static_cast<void *>(source_first_nondef != NULL
                                ? source_first_nondef->get_definingDeclaration()
                                : NULL),
        static_cast<void *>(func));
    ROSE_ABORT();
  }
  const SgDeclarationStatementPtrList &source_declarations =
      src_global->get_declarations();
  if (source_first_nondef->get_parent() != src_global ||
      source_first_nondef->get_scope() != src_global ||
      std::count(source_declarations.begin(), source_declarations.end(),
                 source_first_nondef) != 1 ||
      sourceFileFunctionPrototypeSymbol->get_parent() !=
          src_global->get_symbol_table()) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[source-call-declaration]: canonical=%p "
            "name=%s has no exact source-global lexical and symbol "
            "publication\n",
            static_cast<void *>(source_first_nondef),
            source_first_nondef->get_name().str());
    ROSE_ABORT();
  }
  if (sourceFileFunctionPrototype == NULL ||
      sourceFileFunctionPrototype->get_definingDeclaration() != func ||
      func->get_firstNondefiningDeclaration() !=
          sourceFileFunctionPrototype->get_firstNondefiningDeclaration()) {
    fprintf(stderr,
            "REX_OUTLINER_INVARIANT[source-prototype-chain]: in-file "
            "prototype=%p definition=%p canonical=%p did not retain "
            "the exact builder-published declaration family\n",
            static_cast<void *>(sourceFileFunctionPrototype),
            static_cast<void *>(
                sourceFileFunctionPrototype != NULL
                    ? sourceFileFunctionPrototype->get_definingDeclaration()
                    : NULL),
            static_cast<void *>(func->get_firstNondefiningDeclaration()));
    ROSE_ABORT();
  }

  ROSE_ASSERT(func->get_definition()->get_body()->get_parent() ==
              func->get_definition());
  ROSE_ASSERT(func->get_firstNondefiningDeclaration() != NULL);

  // `extern "C"` in front of a definition is also the linkage of what its
  // blocks declare.  The prototype in front of it has it.
  if (is_extern_c) {
    // Later declarations of these functions have the linkage from here.
    SgDeclarationStatement *target = findClosestGlobalInsertPoint(target_func);
    if (target->get_file_info()->get_physical_file_id() ==
        enclosingSourceFileId) {
      SageInterface::detachStatement(func);
      SageInterface::insertStatement(target, func, false);
    }
  } else if (declaresNamesOfFile(func))
    func->set_linkage("");

  return source_first_nondef;
} // end Outliner::insert()

// eof
