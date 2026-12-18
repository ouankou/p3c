#include "ompAstConstruction.h"
#include "rose.h"

#include <type_traits>

int main(int argc, char **argv) {
  static_assert(!std::is_default_constructible_v<OmpExactSubexpressionType>);

  constexpr const char *fixtureFilename = "rex_openmp_hard_contracts.cpp";
  SgSourceFile sourceFile;
  sourceFile.set_file_info(new Sg_File_Info(fixtureFilename, 1, 1));
  sourceFile.get_file_info()->set_parent(&sourceFile);
  sourceFile.set_sourceFileNameWithPath(fixtureFilename);
  sourceFile.set_sourceFileNameWithoutPath(fixtureFilename);
  SgGlobal *scope = new SgGlobal();
  scope->set_file_info(new Sg_File_Info(fixtureFilename, 1, 1));
  scope->get_file_info()->set_parent(scope);
  scope->set_parent(&sourceFile);
  sourceFile.set_globalScope(scope);
  OmpSupport::OpenMPConversionSession conversionSession(&sourceFile);

  const std::string mode = argc == 2 ? argv[1] : std::string();
  if (mode == "declare-simd-missing-target") {
    static_cast<void>(new SgOmpDeclareSimdStatement(
        new SgFunctionRefExp(
            static_cast<SgFunctionSymbol *>(nullptr),
            SageBuilder::buildFunctionType(SageBuilder::buildVoidType(),
                                           new SgFunctionParameterTypeList())),
        false, 0));
    return 0;
  }
  if (mode == "declare-variant-missing-target") {
    static_cast<void>(new SgOmpDeclareVariantStatement(
        new SgFunctionRefExp(
            static_cast<SgFunctionSymbol *>(nullptr),
            SageBuilder::buildFunctionType(SageBuilder::buildVoidType(),
                                           new SgFunctionParameterTypeList())),
        new SgFunctionRefExp(
            static_cast<SgFunctionSymbol *>(nullptr),
            SageBuilder::buildFunctionType(SageBuilder::buildVoidType(),
                                           new SgFunctionParameterTypeList())),
        false, 0));
    return 0;
  }
  if (mode == "openmp-nonentity-identity") {
    SgOmpRequiresStatement *statement = new SgOmpRequiresStatement();
    SageInterface::setOneSourcePositionForTransformation(statement);
    SageInterface::appendStatement(statement, scope);
    static_cast<void>(statement->get_mangled_name());
    return 0;
  }
  if (mode == "malformed-subexpression-type") {
    static_cast<void>(
        OmpExactSubexpressionType(OmpExactSubexpressionKind::add, nullptr));
    return 0;
  }
  if (mode == "combined-order-republication") {
    SgOmpNowaitClause *clause =
        new SgOmpNowaitClause(static_cast<SgExpression *>(nullptr));
    clause->initialize_combined_source_order(0);
    clause->initialize_combined_source_order(1);
    return 0;
  }
  return 2;
}
