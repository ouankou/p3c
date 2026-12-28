// A clause of a directive in a member function can name a member of the class.
// The thread's copy is no member, so before anything is lowered, the directive
// gets a reference that it uses instead:
//   #pragma omp parallel for reduction(+ : total)
//   for (int i = 0; i < n; i++)
//     this->total += i;
// becomes
//   int &total__member = this->total;
//   #pragma omp parallel for reduction(+ : total__member)
//   for (int i = 0; i < n; i++)
//     total__member += i;
#include "sage3basic.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"

#include "omp_lowering.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace SageBuilder;

namespace {

SgVariableSymbol *findMember(SgExpression *item) {
  std::vector<SgPntrArrRefExp *> subscripts;
  SgVarRefExp *reference = OmpSupport::findArrayPart(item, subscripts);
  if (reference == nullptr)
    return nullptr;
  SgInitializedName *name = reference->get_symbol()->get_declaration();
  auto *declaration = isSgVariableDeclaration(name->get_declptr());
  return isSgClassDefinition(name->get_scope()) != nullptr &&
                 declaration != nullptr && !SageInterface::isStatic(declaration)
             ? reference->get_symbol()
             : nullptr;
}

// The type of a member that a member function names without the object
SgType *typeInFunction(SgVarRefExp *member) {
  SgInitializedName *name = member->get_symbol()->get_declaration();
  SgType *type = Rose::AST::referencedType(name->get_type());
  if (type != name->get_type() || isSgVariableDeclaration(name->get_declptr())
                                      ->get_declarationModifier()
                                      .get_storageModifier()
                                      .isMutable())
    return type;
  SgFunctionDeclaration *function = nullptr;
  SgNode *node = member;
  do {
    function =
        SageInterface::getEnclosingFunctionDefinition(node)->get_declaration();
    node = function;
  } while (isSgLambdaExp(function->get_parent()) != nullptr);
  auto *function_type = isSgMemberFunctionType(function->get_type());
  return OmpSupport::changeElementType(type, [&](SgType *element) -> SgType * {
    if (function_type->isConstFunc())
      element = buildConstType(element);
    if (function_type->isVolatileFunc())
      element = buildVolatileType(element);
    return element;
  });
}

void nameMember(SgOmpClauseBodyStatement *directive, SgVariableSymbol *member) {
  std::vector<SgVarRefExp *> items;
  std::vector<SgArrowExp *> uses;
  for (SgNode *node : NodeQuery::querySubTree(directive, V_SgVarRefExp)) {
    auto *reference = isSgVarRefExp(node);
    if (reference->get_symbol() != member)
      continue;
    if (SgArrowExp *use = SageInterface::getMemberOfThis(reference))
      uses.push_back(use);
    else if (!SageInterface::isMemberOfAnotherObject(reference))
      items.push_back(reference);
  }
  // Nothing can be between the parts of a combined directive.
  SgStatement *place = directive;
  while (auto *outer = isSgOmpBodyStatement(place->get_parent())) {
    if (!outer->get_source_form_is_combined())
      break;
    place = outer;
  }
  if (SageInterface::isBodyStatement(place))
    SageInterface::makeSingleStatementBodyToBlock(place);

  static size_t count = 0;
  SgExpression *value = items.front();
  SgType *type = typeInFunction(items.front());
  if (!uses.empty()) {
    value = uses.front();
    type = value->get_type();
  }
  type = buildReferenceType(type);
  SgVariableDeclaration *declaration = buildVariableDeclaration(
      member->get_name() + "__member" + std::to_string(++count), type,
      buildAssignInitializer(SageInterface::copyExpression(value), type),
      place->get_scope());
  SageInterface::insertStatementBefore(place, declaration);
  for (SgVarRefExp *item : items)
    SageInterface::replaceExpression(item, buildVarRefExp(declaration));
  for (SgArrowExp *use : uses)
    SageInterface::replaceExpression(use, buildVarRefExp(declaration));
  OmpSupport::replaceTaskVariable(
      directive, member->get_declaration(),
      SageInterface::getFirstInitializedName(declaration));
}

} // namespace

void OmpSupport::nameClauseMembers(SgSourceFile *file) {
  // The outer directives come first.
  for (SgNode *node :
       NodeQuery::querySubTree(file, V_SgOmpClauseBodyStatement)) {
    auto *directive = isSgOmpClauseBodyStatement(node);
    if (!directive->isOutputInCodeGeneration())
      continue;
    std::vector<SgVariableSymbol *> members;
    for (VariantT kind : {V_SgOmpPrivateClause, V_SgOmpFirstprivateClause,
                          V_SgOmpLastprivateClause, V_SgOmpLinearClause,
                          V_SgOmpReductionClause})
      for (SgOmpClause *clause : getClause(directive, kind))
        for (SgExpression *item :
             isSgOmpVariablesClause(clause)->get_variables()->get_expressions())
          if (SgVariableSymbol *member = findMember(item))
            if (std::find(members.begin(), members.end(), member) ==
                members.end())
              members.push_back(member);
    for (SgVariableSymbol *member : members)
      nameMember(directive, member);
  }
}
