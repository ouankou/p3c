#include "rose.h"

#include <map>
#include <string>

// The declarator that owns each tag's first declaration.  A tag that a
// semantic declarator introduces has none: it is a semantic declaration of its
// scope.
static const std::map<std::string, std::string> expected_owners = {
    {"rex_dto_result", "rex_dto_variable"},
    {"rex_dto_parameter", "rex_dto_variable"},
    {"rex_dto_shared", "rex_dto_first"},
    {"rex_dto_base", "rex_dto_alias"},
    {"rex_dto_pattern", "rex_dto_template"},
    {"rex_dto_row", "rex_dto_alias_template"},
    {"rex_dto_boxed", "rex_dto_box_variable"},
    {"rex_dto_nested", "rex_dto_box_pointer"},
    {"rex_dto_packed", "rex_dto_box_typedef"},
    {"rex_dto_crated", "rex_dto_box_alias"},
    {"rex_dto_stored", "rex_dto_box_field"},
    {"rex_dto_held", "rex_dto_box_local"},
    {"rex_dto_scoped", "rex_dto_callback"},
    {"rex_dto_argument", "rex_dto_member"},
    {"rex_dto_inner", "rex_dto_local"},
    {"rex_dto_named", "rex_dto_local_alias"},
    {"rex_dto_step", "rex_dto_init"},
    {"rex_dto_check", "rex_dto_condition"},
    {"rex_dto_gf", "rex_dto_group_f"},
    {"rex_dto_gg", "rex_dto_group_g"},
    {"rex_dto_gv", "rex_dto_group_v"},
    {"rex_dto_gs", "rex_dto_group_h"},
    {"rex_dto_gt", "rex_dto_group_t"},
    {"rex_dto_gu", "rex_dto_group_u"},
    {"rex_dto_gd", "rex_dto_group_field"},
    {"rex_dto_go", "rex_dto_group_other"},
    {"rex_dto_gm", "rex_dto_group_method"},
    {"rex_dto_ca", "rex_dto_c_alias"},
    {"rex_dto_cf", "rex_dto_c_function"},
    {"rex_dto_cv", "rex_dto_c_variable"},
    {"rex_dto_ct", "rex_dto_c_typedef"},
    {"rex_dto_cd", "rex_dto_c_field"},
    {"rex_dto_lf", "rex_dto_local_f"},
    {"rex_dto_lg", "rex_dto_local_g"},
    {"rex_dto_hgt", ""},
    {"rex_dto_hgu", ""},
    {"rex_dto_hgf", "rex_dto_header_group_f"},
    {"rex_dto_hgg", "rex_dto_header_group_g"},
    {"rex_dto_hgv", "rex_dto_header_group_v"},
    {"rex_dto_hgw", "rex_dto_header_group_w"},
    {"rex_dto_hgs", "rex_dto_header_group_h"},
    {"rex_dto_hgr", "rex_dto_header_group_y"},
    {"rex_dto_hca", ""},
    {"rex_dto_hcf", ""},
    {"rex_dto_hcg", ""},
    {"rex_dto_hcv", "rex_dto_header_c_v"},
    {"rex_dto_hcw", "rex_dto_header_c_w"},
    {"rex_dto_hlf", "rex_dto_header_local_f"},
    {"rex_dto_ht", ""},
    {"rex_dto_ha", ""},
    {"rex_dto_hb", ""},
    {"rex_dto_hr", "rex_dto_header_variable"},
    {"rex_dto_hv", "rex_dto_header_variable"},
    {"rex_dto_hm", ""},
    {"rex_dto_hc", ""},
    {"rex_dto_hl", "rex_dto_header_local"},
};

static std::string declaratorName(SgNode *owner) {
  if (SgVariableDeclaration *variable = isSgVariableDeclaration(owner)) {
    ROSE_ASSERT(variable->get_variables().size() == 1);
    return variable->get_variables().front()->get_name().getString();
  }
  if (SgFunctionDeclaration *function = isSgFunctionDeclaration(owner)) {
    return function->get_name().getString();
  }
  SgTypedefDeclaration *alias = isSgTypedefDeclaration(owner);
  ROSE_ASSERT(alias != nullptr);
  return alias->get_name().getString();
}

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr);
  ROSE_ASSERT(frontendExitStatus(project) == 0);

  std::map<std::string, size_t> seen;
  VariantVector variants(V_SgClassDeclaration);
  for (SgNode *node : NodeQuery::queryMemoryPool(variants)) {
    SgClassDeclaration *tag = isSgClassDeclaration(node);
    const auto expected = expected_owners.find(tag->get_name().getString());
    if (expected == expected_owners.end() ||
        tag->get_firstNondefiningDeclaration() != tag) {
      continue;
    }
    ++seen[expected->first];
    SgNode *parent = tag->get_parent();
    if (expected->second.empty()) {
      ROSE_ASSERT(isSgAuxiliaryDeclarationList(parent) != nullptr);
      ROSE_ASSERT(parent->get_parent() == tag->get_scope());
      continue;
    }
    SgDeclarationScope *scope = isSgDeclarationScope(parent);
    ROSE_ASSERT(scope != nullptr);
    SgDeclarationStatement *owner =
        isSgDeclarationStatement(scope->get_parent());
    SgFunctionDeclaration *function = isSgFunctionDeclaration(owner);
    ROSE_ASSERT(owner != nullptr &&
                (function != nullptr
                     ? function->get_function_declarator_scope()
                     : owner->get_source_declarator_scope()) == scope);
    ROSE_ASSERT(declaratorName(owner) == expected->second);
  }
  ROSE_ASSERT(seen.size() == expected_owners.size());
  for (const auto &entry : seen) {
    ROSE_ASSERT(entry.second == 1);
  }

  // Deleting the AST proves that no tag is left outside it.
  SageInterface::deleteAST(project);
  return 0;
}
