
#include "unparser.h"

#include "sage3basic.h"

#include "rose_config.h"

#include <cctype>
#include <set>

static std::string validate_asm_name(const std::string &name,
                                     const char *context) {
  if (name.empty()) {
    fprintf(stderr, "REX_UNPARSE_INVARIANT[%s]: empty asm name\n", context);
    ROSE_ABORT();
  }

  for (unsigned char ch : name) {
    if (ch == '"' || ch == '\\' || std::iscntrl(ch)) {
      fprintf(stderr,
              "REX_UNPARSE_INVARIANT[%s]: invalid character in asm name\n",
              context);
      ROSE_ABORT();
    }
  }

  return name;
}

std::string unparse_asm_clobber_name(const std::string &register_name) {
  return validate_asm_name(register_name, "asm-clobber");
}

std::string unparse_asm_label_name(const std::string &label_name) {
  return validate_asm_name(label_name, "asm-label");
}

bool isNonFriendMemberFunctionDeclaration(const SgFunctionDeclaration *decl) {
  const SgMemberFunctionDeclaration *member_decl =
      isSgMemberFunctionDeclaration(const_cast<SgFunctionDeclaration *>(decl));
  return member_decl != nullptr &&
         !member_decl->get_declarationModifier().isFriend();
}

bool cxxGlobalDeclaratorIdNeedsParentheses(SgType *type) {
  // The array layers and the cv-qualifiers of the declared type follow the
  // declarator-id or precede the type name: the specifiers end with the base
  // type unless a pointer or reference layer writes `*` or `&` after them.
  std::set<SgType *> visited;
  while (true) {
    if (type == nullptr || !visited.insert(type).second) {
      fprintf(stderr, "REX_UNPARSE_INVARIANT[declarator-type]: declarator has "
                      "a null or cyclic specifier type\n");
      ROSE_ABORT();
    }
    if (SgModifierType *modifier = isSgModifierType(type)) {
      type = modifier->get_base_type();
    } else if (SgArrayType *array = isSgArrayType(type)) {
      type = array->get_base_type();
    } else {
      break;
    }
  }
  // A class, enum, typedef or dependent name, a template-id, a template
  // parameter and a decltype-specifier can each begin a nested-name-specifier.
  return isSgNamedType(type) != nullptr || isSgTemplateType(type) != nullptr ||
         isSgDeclType(type) != nullptr;
}
