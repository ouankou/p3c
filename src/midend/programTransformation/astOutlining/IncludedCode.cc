// Code that a function includes inside of its body:
//
//   #pragma omp parallel
//   {
//   #include "work.inc"
//   }
//
// The included file isn't written, so changes of its statements would be lost.
// Files of the system keep their includes: they are more than what the tree has
// of them.
#include "sage3basic.h"

#include "ASTtools.hh"
#include "Outliner.hh"
#include "RoseAst.h"
#include "tokenStreamMapping.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

using IncludeMap = std::map<std::string, std::set<PreprocessingInfo *>>;

bool isPartOf(const Sg_File_Info *position, const SgSourceFile *file) {
  return position->get_physical_file_id() ==
         file->get_file_info()->get_physical_file_id();
}

bool isInclude(const PreprocessingInfo *directive) {
  return directive->getTypeOfDirective() ==
             PreprocessingInfo::CpreprocessorIncludeDeclaration ||
         directive->getTypeOfDirective() ==
             PreprocessingInfo::CpreprocessorIncludeNextDeclaration;
}

// The includes in a tree, also those of included files
std::set<PreprocessingInfo *> findIncludes(SgNode *tree) {
  std::set<PreprocessingInfo *> includes;
  for (SgNode *node : RoseAst(tree))
    if (auto *located = isSgLocatedNode(node);
        located != nullptr &&
        located->getAttachedPreprocessingInfo() != nullptr)
      for (PreprocessingInfo *directive :
           *located->getAttachedPreprocessingInfo())
        if (isInclude(directive))
          includes.insert(directive);
  return includes;
}

std::set<std::string> systemFiles(const SgSourceFile *file) {
  const SgStringList &paths =
      file->get_frontendSystemIncludeOwnershipPathList();
  return {paths.begin(), paths.end()};
}

// The files that an include brings, except for those of the system
std::set<std::string> findFiles(PreprocessingInfo *include,
                                const IncludeMap &resolved,
                                const std::set<std::string> &system) {
  std::set<std::string> files;
  std::vector<std::string> parents;
  const auto add = [&](const auto &isIncludedBy) {
    for (const auto &[path, directives] : resolved)
      if (system.count(path) == 0 &&
          std::any_of(directives.begin(), directives.end(), isIncludedBy) &&
          files.insert(path).second)
        parents.push_back(path);
  };
  add([&](const PreprocessingInfo *directive) { return directive == include; });
  while (!parents.empty()) {
    const std::string parent = parents.back();
    parents.pop_back();
    add([&](const PreprocessingInfo *directive) {
      return directive->get_file_info()->get_physical_filename() == parent;
    });
  }
  return files;
}

[[noreturn]] void refuse(const Sg_File_Info *place, const std::string &reason) {
  std::cerr << "REX_OUTLINER_UNSUPPORTED[system-file]: "
            << place->get_filenameString() << ":" << place->get_line() << ": "
            << reason << "\n";
  ROSE_ABORT();
}

void removeIncludes(SgNode *tree, SgSourceFile *file,
                    const std::set<PreprocessingInfo *> &includes) {
  IncludeMap resolved = file->get_frontendResolvedIncludeDirectivesMap();
  for (auto entry = resolved.begin(); entry != resolved.end();) {
    for (PreprocessingInfo *include : includes)
      entry->second.erase(include);
    entry = entry->second.empty() ? resolved.erase(entry) : std::next(entry);
  }
  file->set_frontendResolvedIncludeDirectivesMap(resolved);
  for (SgNode *node : RoseAst(tree)) {
    auto *located = isSgLocatedNode(node);
    AttachedPreprocessingInfoType *attached =
        located != nullptr ? located->getAttachedPreprocessingInfo() : nullptr;
    if (attached == nullptr)
      continue;
    const auto first = std::stable_partition(
        attached->begin(), attached->end(), [&](PreprocessingInfo *directive) {
          return includes.count(directive) == 0;
        });
    for (auto directive = first; directive != attached->end(); ++directive) {
      retireTokensOfMovedRecord(file, *directive);
      delete *directive;
    }
    attached->erase(first, attached->end());
  }
}

// An initializer list tells which of its elements an include brings, and which
// of them are behind a comma of the file that includes them.
void updateElementRoles(SgAggregateInitializer *list,
                        const SgSourceFile *file) {
  using List = SgAggregateInitializer;
  const SgUnsignedCharList old_roles = list->get_source_element_roles();
  const SgExpressionPtrList &elements =
      list->get_initializers()->get_expressions();
  const auto wasIncluded = [&](std::size_t i) {
    return old_roles[i] == List::e_source_element_include_expansion ||
           old_roles[i] ==
               List::e_source_element_include_expansion_after_owner_separator;
  };
  const auto hasInclude = [](SgLocatedNode *node,
                             PreprocessingInfo::RelativePositionType position) {
    const AttachedPreprocessingInfoType *attached =
        node->getAttachedPreprocessingInfo();
    return attached != nullptr &&
           std::any_of(attached->begin(), attached->end(),
                       [&](const PreprocessingInfo *directive) {
                         return isInclude(directive) &&
                                directive->getRelativePosition() == position;
                       });
  };
  SgUnsignedCharList roles = old_roles;
  bool has_includes = hasInclude(list, PreprocessingInfo::inside);
  for (std::size_t i = 0; i < roles.size(); ++i) {
    const auto isIncluded = [&](std::size_t element) {
      return !isPartOf(elements[element]->get_startOfConstruct(), file);
    };
    has_includes |= hasInclude(elements[i], PreprocessingInfo::before);
    if (i == 0 || isIncluded(i - 1) == isIncluded(i)) {
      if (!isIncluded(i) && (i == 0 || !isIncluded(i - 1)))
        roles[i] = List::e_source_element_ast;
      continue;
    }
    // An include that stays has a neighbor that isn't included any more.
    if (!wasIncluded(isIncluded(i) ? i - 1 : i))
      continue;
    if (old_roles[i] == List::e_source_element_include_expansion)
      refuse(list->get_file_info(),
             "a comma between the elements of two included files");
    if (!isIncluded(i))
      roles[i] = List::e_source_element_ast_after_owner_separator;
  }
  list->set_source_element_roles(has_includes ? roles : SgUnsignedCharList());
}

// Classes and enumerations do the same for their members.
void updateMemberRoles(SgFunctionDefinition *definition,
                       const SgSourceFile *file) {
  for (auto *members : SageInterface::querySubTree<SgClassDefinition>(
           definition, V_SgClassDefinition)) {
    SgUnsignedCharList roles = members->get_source_member_roles();
    for (std::size_t i = 0; i < roles.size(); ++i)
      if (isPartOf(members->get_members()[i]->get_startOfConstruct(), file))
        roles[i] = SgClassDefinition::e_source_member_ast;
    members->set_source_member_roles(roles);
  }
  for (auto *enumeration : SageInterface::querySubTree<SgEnumDeclaration>(
           definition, V_SgEnumDeclaration))
    for (SgInitializedName *enumerator : enumeration->get_enumerators())
      if (enumerator->get_enum_constant_source_ownership() ==
              SgInitializedName::e_enum_constant_source_external &&
          isPartOf(enumerator->get_startOfConstruct(), file))
        enumerator->set_enum_constant_source_ownership(
            SgInitializedName::e_enum_constant_source_body);
}

std::vector<Sg_File_Info *> positionsOf(SgNode *node) {
  std::vector<Sg_File_Info *> positions = {node->get_startOfConstruct(),
                                           node->get_endOfConstruct()};
  if (auto *expression = isSgExpression(node))
    positions.push_back(expression->get_operatorPosition());
  return positions;
}

std::vector<Sg_File_Info *> positionsOfDirectives(SgNode *node) {
  std::vector<Sg_File_Info *> positions;
  if (auto *located = isSgLocatedNode(node))
    if (auto *directives = located->getAttachedPreprocessingInfo())
      for (PreprocessingInfo *directive : *directives)
        positions.push_back(directive->get_file_info());
  return positions;
}

void takeIncludedCode(SgFunctionDefinition *definition) {
  SgSourceFile *file = SageInterface::getEnclosingSourceFile(definition);
  if (!isPartOf(definition->get_file_info(), file))
    return;
  const std::set<PreprocessingInfo *> includes = findIncludes(definition);
  if (includes.empty())
    return;
  const IncludeMap resolved = file->get_frontendResolvedIncludeDirectivesMap();
  const std::set<std::string> system = systemFiles(file);
  std::map<PreprocessingInfo *, std::set<std::string>> files;
  std::set<std::string> all_files;
  for (PreprocessingInfo *include : includes) {
    files[include] = findFiles(include, resolved, system);
    all_files.insert(files[include].begin(), files[include].end());
  }

  const auto isIncluded = [&](const Sg_File_Info *position) {
    return position != nullptr && position->get_physical_file_id() >= 0 &&
           !isPartOf(position, file) &&
           all_files.count(position->get_physical_filename()) != 0;
  };
  const auto hasIncluded = [&](const std::vector<Sg_File_Info *> &positions) {
    return std::any_of(positions.begin(), positions.end(), isIncluded);
  };
  std::vector<SgNode *> nodes;
  for (SgNode *node : RoseAst(definition))
    if (hasIncluded(positionsOf(node)) ||
        hasIncluded(positionsOfDirectives(node)))
      nodes.push_back(node);
  if (nodes.empty())
    return;
  // The lines of a file tell which conditionals belong together. Afterwards,
  // the function has lines of several files.
  Outliner::removeConditionals({definition});

  std::set<std::string> taken;
  const Sg_File_Info *owner = definition->get_file_info();
  const auto take = [&](const std::vector<Sg_File_Info *> &positions) {
    for (Sg_File_Info *position : positions)
      if (isIncluded(position)) {
        taken.insert(position->get_physical_filename());
        position->set_physical_file_id(owner->get_physical_file_id());
        position->set_physical_file_occurrence_id(
            owner->get_physical_file_occurrence_id());
      }
  };
  for (SgNode *node : nodes) {
    // The declaration of a function owns the text of its definition.
    if (hasIncluded(positionsOf(node)) &&
        isSgFunctionDefinition(node) == nullptr)
      node->set_isModified(true);
    take(positionsOf(node));
    take(positionsOfDirectives(node));
  }

  std::set<PreprocessingInfo *> replaced;
  for (const auto &[include, names] : files)
    if (std::any_of(names.begin(), names.end(), [&](const std::string &name) {
          return taken.count(name) != 0;
        }))
      replaced.insert(include);
  removeIncludes(definition, file, replaced);
  for (auto *list : SageInterface::querySubTree<SgAggregateInitializer>(
           definition, V_SgAggregateInitializer))
    updateElementRoles(list, file);
  updateMemberRoles(definition, file);
}

void refuseSystemCode(SgStatement *region) {
  const SgSourceFile *file = SageInterface::getEnclosingSourceFile(region);
  const std::set<std::string> system = systemFiles(file);
  for (SgNode *node : RoseAst(region))
    if (const Sg_File_Info *position = node->get_startOfConstruct();
        position != nullptr && position->get_physical_file_id() >= 0 &&
        !isPartOf(position, file) &&
        system.count(position->get_physical_filename()) != 0)
      refuse(region->get_startOfConstruct(),
             "an outlined region with code of the system file " +
                 position->get_physical_filename());
}

} // namespace

void Outliner::takeIncludedCode(const std::vector<SgStatement *> &regions) {
  for (SgFunctionDefinition *function : ASTtools::outermostFunctions(regions))
    ::takeIncludedCode(function);
  for (SgStatement *region : regions)
    refuseSystemCode(region);
}
