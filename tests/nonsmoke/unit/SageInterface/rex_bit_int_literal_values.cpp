// Adds 1 to each _BitInt literal of a program. The changed literals must keep
// their types. Also checks the values and the sizes of _BitInt types: the names
// of types with a known size are size_<bits>.
#include "rose.h"

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  int changed = 0;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgInteger128Val)) {
    auto *literal = isSgInteger128Val(node);
    if (isSgTypeBitInt(literal->get_type()) == nullptr)
      continue;
    const auto value = literal->get_value();
    auto words = value.words();
    ++words[0];
    literal->set_value(
        Rose::Integer128Value::fromBits(words, value.isUnsigned()));
    ++changed;
  }
  ROSE_ASSERT(changed == 3);

  int named = 0, sized = 0;
  for (SgNode *node :
       NodeQuery::querySubTree(project, V_SgTypedefDeclaration)) {
    auto *declaration = isSgTypedefDeclaration(node);
    const std::string name = declaration->get_name().getString();
    if (name.rfind("size_", 0) == 0 && std::isdigit(name[5])) {
      ROSE_ASSERT(SageInterface::requireTargetScalarSizeBits(
                      declaration->get_type(), declaration) ==
                  std::stoul(name.substr(5)));
      ++sized;
    }
    if (name != "named_bit_int")
      continue;
    bool is_unsigned = false;
    unsigned width = 0;
    SageInterface::requireTargetIntegerDomain(declaration->get_type(),
                                              declaration, is_unsigned, width);
    ROSE_ASSERT(is_unsigned && width == 24);
    ++named;
  }
  // A target with at most 128 bits doesn't have the largest type.
  ROSE_ASSERT(named == 1 && (sized == 5 || sized == 6));
  return backend(project);
}
