#ifndef ROUP_EXPRESSIONS_H
#define ROUP_EXPRESSIONS_H

#include "directiveExpressions.h"
#include "roup.h"

#include <string>

// Builds the expressions of a directive from the trees of roup.
class RoupExpressions {
public:
  // The source is the text that roup has parsed. It must outlive this object.
  // See DirectiveNames for the described function.
  RoupExpressions(SgNode *directive, const std::string &source,
                  SgFunctionDeclaration *described = nullptr)
      : RoupExpressions(DirectiveExpressions(directive, described), directive,
                        source) {}

  // See DirectiveNames::within.
  RoupExpressions within(SgDeclarationScope *scope) const {
    return RoupExpressions(expressions_.within(scope), directive_, source_);
  }

  SgExpression *build(const RoupExpr &expression) const;
  // A component of an iteration vector, such as "i - 1"
  SgExpression *build(const RoupOmpDoacrossVectorItem &item) const;
  SgExpression *buildName(const RoupString &name) const;
  SgExpression *buildName(const RoupQualifiedName &name) const;
  SgExprListExp *buildList(const RoupExprList &expressions) const;
  // The variables and array sections in a clause
  SgExprListExp *buildList(const RoupClauseItemList &items) const;
  SgType *buildType(const RoupTypeName &type_name) const;
  // The text of a part of the directive
  std::string spelling(const RoupSpan &span) const;

private:
  RoupExpressions(const DirectiveExpressions &expressions, SgNode *directive,
                  const std::string &source)
      : expressions_(expressions), directive_(directive), source_(source) {}

  class Name;
  // One of both is null.
  struct Operand {
    SgType *type;
    SgExpression *expression;
  };

  SgExpression *buildLiteral(const RoupLiteral &literal,
                             const std::string &spelling) const;
  SgExpression *buildSizeof(const RoupTypeOrExpression &operand) const;
  SgExpression *buildAlignof(const RoupExprKindAlignof &expression) const;
  // "T(value)" and "T{value}"
  SgExpression *buildConstruct(const RoupExprKindConstruct &construct,
                               const std::string &spelling) const;
  SgExpression *buildConstruct(SgType *type, const RoupExprList &arguments,
                               const std::string &spelling) const;
  SgExpression *buildConstruct(SgType *type, const RoupExpr &value,
                               bool is_list, const std::string &spelling) const;
  SgExpression *buildCast(const RoupExprKindCast &cast,
                          const std::string &spelling) const;
  SgExpression *buildUnary(const RoupExprKindUnary &unary) const;
  SgExpression *buildBinary(DirectiveExpressions::Operator operation,
                            const RoupExpr &left, const RoupExpr &right) const;
  SgExpression *buildSubscript(const RoupExprKindSubscript &subscript) const;
  // The arguments are null if the member isn't called.
  SgExpression *buildMember(const RoupExpr &expression,
                            const SgExprListExp *arguments) const;
  // The called expression, whose meaning can depend on the arguments
  SgExpression *buildCallee(const RoupExpr &expression,
                            const SgExprListExp &arguments) const;
  Operand buildOperand(const RoupTypeOrExpression &operand) const;
  SgType *findType(const RoupQualifiedName &name, bool is_tag) const;
  SgType *findType(const RoupCTypeKindNamed &type) const;
  bool isType(const RoupTypeName &type_name) const;
  // Null if the type is of an unsupported kind
  SgType *buildType(const RoupCType &type) const;

  const DirectiveExpressions expressions_;
  SgNode *directive_;
  const std::string &source_;
};

std::string stringOf(const RoupString &string);

#endif
