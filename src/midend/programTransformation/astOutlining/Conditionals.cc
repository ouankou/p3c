// Conditionals of the preprocessor in regions to be outlined
//
// The AST has only the code that the preprocessor chose; the lines of the
// conditionals and the inactive code are records at the statements around them:
//
//   #pragma omp parallel for
//   #ifdef FAST
//     for (int i = 0; i < n; i += 2)
//   #else
//     for (int i = 0; i < n; ++i)
//   #endif
//       f(i);
//
// An outlined function has another place, often in another file, so such a
// conditional would lose its beginning or its end, or its condition could have
// another value.

#include "sage3basic.h"

#include "Outliner.hh"
#include "tokenStreamMapping.h"

#include <algorithm>
#include <map>
#include <set>
#include <vector>

namespace {

struct Record {
  SgLocatedNode *owner;
  PreprocessingInfo *info;
};

bool isConditional(const PreprocessingInfo *info) {
  switch (info->getTypeOfDirective()) {
  case PreprocessingInfo::CpreprocessorIfDeclaration:
  case PreprocessingInfo::CpreprocessorIfdefDeclaration:
  case PreprocessingInfo::CpreprocessorIfndefDeclaration:
  case PreprocessingInfo::CpreprocessorDeadIfDeclaration:
  case PreprocessingInfo::CpreprocessorElifDeclaration:
  case PreprocessingInfo::CpreprocessorElseDeclaration:
  case PreprocessingInfo::CpreprocessorEndifDeclaration:
  case PreprocessingInfo::CSkippedToken: // Inactive code
    return true;
  default:
    return false;
  }
}

bool isInRegion(const Record &record, const std::set<SgNode *> &regions) {
  const auto position = record.info->getRelativePosition();
  SgNode *node = record.owner;
  // Such a record is outside of its owner.
  if (position == PreprocessingInfo::before ||
      position == PreprocessingInfo::after)
    node = node->get_parent();
  while (node != nullptr && regions.count(node) == 0)
    node = node->get_parent();
  return node != nullptr;
}

} // namespace

void Outliner::removeConditionals(const std::vector<SgStatement *> &regions) {
  if (regions.empty())
    return;
  SgSourceFile *file = SageInterface::getEnclosingSourceFile(regions.front());
  const std::set<SgNode *> all(regions.begin(), regions.end());
  // A file can be included several times.
  std::map<std::pair<int, unsigned>, std::vector<Record>> records;
  for (SgNode *node : NodeQuery::querySubTree(file, V_SgLocatedNode)) {
    auto *owner = isSgLocatedNode(node);
    if (AttachedPreprocessingInfoType *attached =
            owner->get_attachedPreprocessingInfoPtr())
      for (PreprocessingInfo *info : *attached)
        if (isConditional(info))
          records[{info->get_file_info()->get_physical_file_id(),
                   info->get_file_info()->get_physical_file_occurrence_id()}]
              .push_back({owner, info});
  }
  for (auto &entry : records) {
    std::vector<Record> &lines = entry.second;
    auto position = [](const Record &record) {
      const Sg_File_Info *start = record.info->get_file_info();
      return std::make_pair(start->get_physical_line(), start->get_col());
    };
    std::stable_sort(lines.begin(), lines.end(),
                     [&](const Record &left, const Record &right) {
                       return position(left) < position(right);
                     });
    // The conditionals around the current line
    std::vector<std::vector<Record>> open;
    for (const Record &record : lines) {
      switch (record.info->getTypeOfDirective()) {
      case PreprocessingInfo::CpreprocessorIfDeclaration:
      case PreprocessingInfo::CpreprocessorIfdefDeclaration:
      case PreprocessingInfo::CpreprocessorIfndefDeclaration:
      case PreprocessingInfo::CpreprocessorDeadIfDeclaration:
        open.emplace_back();
        break;
      default:
        break;
      }
      if (open.empty())
        continue;
      open.back().push_back(record);
      if (record.info->getTypeOfDirective() !=
          PreprocessingInfo::CpreprocessorEndifDeclaration)
        continue;
      const std::vector<Record> conditional = std::move(open.back());
      open.pop_back();
      if (std::any_of(
              conditional.begin(), conditional.end(),
              [&](const Record &line) { return isInRegion(line, all); }))
        for (const Record &line : conditional) {
          retireTokensOfMovedRecord(file, line.info);
          delete line.owner->detachPreprocessingInfo(line.info);
        }
    }
  }
}
