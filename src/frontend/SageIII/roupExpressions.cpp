#include "sage3basic.h"

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "roupExpressions.h"

#include "Rose/Integer128Value.h"
#include "sageBuilder.h"

#include <cstdlib>
#include <iostream>
#include <list>
#include <string>
#include <vector>

namespace {

[[noreturn]] void unsupported(const std::string &what) {
  std::cerr << "REX_DIRECTIVE_AST_INVARIANT[unsupported-expression]: a "
               "directive cannot contain "
            << what << " yet\n";
  ROSE_ABORT();
}

[[noreturn]] void fail(const std::string &message) {
  std::cerr << "REX_DIRECTIVE_AST_INVARIANT[expression]: " << message << '\n';
  ROSE_ABORT();
}

std::string nameOf(const RoupQualifiedName &name) {
  std::string result = name.root.tag == ROUP_NAME_ROOT_GLOBAL ? "::" : "";
  for (size_t index = 0; index < name.segments.count; ++index)
    result += (index > 0 ? "::" : "") +
              stringOf(name.segments.items[index].identifier);
  return result;
}

SgExpression *sourceLiteral(SgValueExp *literal) {
  literal->set_literal_spelling_form(SgValueExp::e_literal_source_spelled);
  SageInterface::setOneSourcePositionForTransformation(literal);
  return literal;
}

// The number with all of its digits in front of an exponent, for strtod
std::string decimalOf(const RoupRealLiteral &real) {
  int64_t exponent = -int64_t{real.fractional_digits};
  if (real.exponent != nullptr)
    exponent += real.exponent->negative ? -int64_t{real.exponent->magnitude}
                                        : int64_t{real.exponent->magnitude};
  return Rose::Integer128Value::fromBits(
             {real.coefficient.low, real.coefficient.high}, true)
             .decimal() +
         'e' + std::to_string(exponent);
}

void appendUtf8(std::string &bytes, uint32_t character) {
  if (character < 0x80) {
    bytes += static_cast<char>(character);
    return;
  }
  const int continuations = character < 0x800 ? 1 : character < 0x10000 ? 2 : 3;
  const uint32_t lead = 0xFF00 >> (continuations + 1) & 0xFF;
  bytes += static_cast<char>(lead | character >> 6 * continuations);
  for (int index = continuations - 1; index >= 0; --index)
    bytes += static_cast<char>(0x80 | (character >> 6 * index & 0x3F));
}

std::string bytesOf(const RoupStringLiteral &literal) {
  std::string bytes;
  for (size_t index = 0; index < literal.code_units.count; ++index) {
    const RoupLiteralCodeUnit &unit = literal.code_units.items[index];
    if (unit.tag == ROUP_LITERAL_CODE_UNIT_SCALAR)
      appendUtf8(bytes, unit.scalar);
    else
      bytes += static_cast<char>(unit.numeric_escape.value);
  }
  return bytes;
}

bool isQualifiedName(const RoupExpr &expression) {
  return expression.kind.tag == ROUP_EXPR_KIND_NAME &&
         (expression.kind.name.root.tag != ROUP_NAME_ROOT_LOCAL ||
          expression.kind.name.segments.count > 1);
}

SgType *buildFundamentalType(RoupFundamentalType type) {
  switch (type) {
  case ROUP_FUNDAMENTAL_TYPE_VOID:
    return SageBuilder::buildVoidType();
  case ROUP_FUNDAMENTAL_TYPE_BOOL:
    return SageBuilder::buildBoolType();
  case ROUP_FUNDAMENTAL_TYPE_CHAR:
    return SageBuilder::buildCharType();
  case ROUP_FUNDAMENTAL_TYPE_SIGNED_CHAR:
    return SageBuilder::buildSignedCharType();
  case ROUP_FUNDAMENTAL_TYPE_UNSIGNED_CHAR:
    return SageBuilder::buildUnsignedCharType();
  case ROUP_FUNDAMENTAL_TYPE_WCHAR_T:
    return SageBuilder::buildWcharType();
  case ROUP_FUNDAMENTAL_TYPE_CHAR8:
    return SageBuilder::buildChar8Type();
  case ROUP_FUNDAMENTAL_TYPE_CHAR16:
    return SageBuilder::buildChar16Type();
  case ROUP_FUNDAMENTAL_TYPE_CHAR32:
    return SageBuilder::buildChar32Type();
  case ROUP_FUNDAMENTAL_TYPE_SHORT:
    return SageBuilder::buildShortType();
  case ROUP_FUNDAMENTAL_TYPE_UNSIGNED_SHORT:
    return SageBuilder::buildUnsignedShortType();
  case ROUP_FUNDAMENTAL_TYPE_INT:
    return SageBuilder::buildIntType();
  case ROUP_FUNDAMENTAL_TYPE_UNSIGNED_INT:
    return SageBuilder::buildUnsignedIntType();
  case ROUP_FUNDAMENTAL_TYPE_LONG:
    return SageBuilder::buildLongType();
  case ROUP_FUNDAMENTAL_TYPE_UNSIGNED_LONG:
    return SageBuilder::buildUnsignedLongType();
  case ROUP_FUNDAMENTAL_TYPE_LONG_LONG:
    return SageBuilder::buildLongLongType();
  case ROUP_FUNDAMENTAL_TYPE_UNSIGNED_LONG_LONG:
    return SageBuilder::buildUnsignedLongLongType();
  case ROUP_FUNDAMENTAL_TYPE_INT128:
    return SageBuilder::buildSigned128bitIntegerType();
  case ROUP_FUNDAMENTAL_TYPE_UNSIGNED_INT128:
    return SageBuilder::buildUnsigned128bitIntegerType();
  case ROUP_FUNDAMENTAL_TYPE_FLOAT:
    return SageBuilder::buildFloatType();
  case ROUP_FUNDAMENTAL_TYPE_DOUBLE:
    return SageBuilder::buildDoubleType();
  case ROUP_FUNDAMENTAL_TYPE_LONG_DOUBLE:
    return SageBuilder::buildLongDoubleType();
  case ROUP_FUNDAMENTAL_TYPE_DECIMAL32:
  case ROUP_FUNDAMENTAL_TYPE_DECIMAL64:
  case ROUP_FUNDAMENTAL_TYPE_DECIMAL128:
    unsupported("a decimal floating-point type");
  }
  ROSE_ABORT();
}

bool isObjectType(SgType *type) {
  return !Rose::AST::isDependentType(type) &&
         isSgClassType(Rose::AST::unspelledType(type)) != nullptr;
}

// "T(value)", if only an instance of a template tells whether this calls a
// constructor
SgExpression *buildDependentConstruct(SgType *type, SgExpression *value,
                                      bool is_list) {
  SgExprListExp *arguments = SageBuilder::buildExprListExp();
  arguments->append_expression(value);
  auto *named = isSgNonrealType(type);
  auto *link =
      named != nullptr ? isSgNonrealDecl(named->get_declaration()) : nullptr;
  const bool has_class =
      isSgClassType(Rose::AST::unspelledType(type)) != nullptr ||
      (link != nullptr &&
       isSgClassDeclaration(link->get_templateDeclaration()) != nullptr);
  SgConstructorInitializer *construct =
      SageBuilder::buildConstructorInitializer(nullptr, arguments, type, true,
                                               false, !is_list, !has_class);
  construct->set_is_braced_initialized(is_list);
  return construct;
}

// An object needs a conversion function to have a value of another type.
SgExpression *requireValue(SgExpression *operand, SgType *type,
                           const std::string &spelling) {
  SgType *result = Rose::AST::unspelledType(type);
  if (isObjectType(Rose::AST::referencedType(operand->get_type())) &&
      (result->isIntegerType() || result->isFloatType() ||
       isSgEnumType(result) != nullptr || isSgPointerType(result) != nullptr))
    unsupported("the conversion of an object in '" + spelling + "'");
  return operand;
}

using Operator = DirectiveExpressions::Operator;

Operator operatorOf(RoupUnaryOp operation) {
  switch (operation) {
  case ROUP_UNARY_OP_PLUS:
    return SgFunctionCallExp::e_prefix_plus;
  case ROUP_UNARY_OP_MINUS:
    return SgFunctionCallExp::e_prefix_minus;
  case ROUP_UNARY_OP_LOGICAL_NOT:
    return SgFunctionCallExp::e_logical_not;
  case ROUP_UNARY_OP_BITWISE_NOT:
    return SgFunctionCallExp::e_bitwise_not;
  case ROUP_UNARY_OP_DEREFERENCE:
    return SgFunctionCallExp::e_dereference;
  case ROUP_UNARY_OP_ADDRESS_OF:
    return SgFunctionCallExp::e_address_of;
  case ROUP_UNARY_OP_PRE_INCREMENT:
    return SgFunctionCallExp::e_prefix_increment;
  case ROUP_UNARY_OP_PRE_DECREMENT:
    return SgFunctionCallExp::e_prefix_decrement;
  }
  ROSE_ABORT();
}

Operator operatorOf(RoupBinaryOp operation) {
  switch (operation) {
  case ROUP_BINARY_OP_MULTIPLY:
    return SgFunctionCallExp::e_binary_multiply;
  case ROUP_BINARY_OP_DIVIDE:
    return SgFunctionCallExp::e_binary_divide;
  case ROUP_BINARY_OP_REMAINDER:
    return SgFunctionCallExp::e_binary_remainder;
  case ROUP_BINARY_OP_ADD:
    return SgFunctionCallExp::e_binary_plus;
  case ROUP_BINARY_OP_SUBTRACT:
    return SgFunctionCallExp::e_binary_minus;
  case ROUP_BINARY_OP_SHIFT_LEFT:
    return SgFunctionCallExp::e_binary_left_shift;
  case ROUP_BINARY_OP_SHIFT_RIGHT:
    return SgFunctionCallExp::e_binary_right_shift;
  case ROUP_BINARY_OP_LESS:
    return SgFunctionCallExp::e_binary_less;
  case ROUP_BINARY_OP_LESS_EQUAL:
    return SgFunctionCallExp::e_binary_less_equal;
  case ROUP_BINARY_OP_GREATER:
    return SgFunctionCallExp::e_binary_greater;
  case ROUP_BINARY_OP_GREATER_EQUAL:
    return SgFunctionCallExp::e_binary_greater_equal;
  case ROUP_BINARY_OP_THREE_WAY:
    return SgFunctionCallExp::e_binary_spaceship;
  case ROUP_BINARY_OP_EQUAL:
    return SgFunctionCallExp::e_binary_equal;
  case ROUP_BINARY_OP_NOT_EQUAL:
    return SgFunctionCallExp::e_binary_not_equal;
  case ROUP_BINARY_OP_BITWISE_AND:
    return SgFunctionCallExp::e_binary_and;
  case ROUP_BINARY_OP_BITWISE_XOR:
    return SgFunctionCallExp::e_binary_xor;
  case ROUP_BINARY_OP_BITWISE_OR:
    return SgFunctionCallExp::e_binary_or;
  case ROUP_BINARY_OP_LOGICAL_AND:
    return SgFunctionCallExp::e_binary_logical_and;
  case ROUP_BINARY_OP_LOGICAL_OR:
    return SgFunctionCallExp::e_binary_logical_or;
  case ROUP_BINARY_OP_COMMA:
    return SgFunctionCallExp::e_binary_comma;
  case ROUP_BINARY_OP_MEMBER_POINTER_DOT:
  case ROUP_BINARY_OP_MEMBER_POINTER_ARROW:
    unsupported("an access with a pointer to a member");
  case ROUP_BINARY_OP_POWER:
  case ROUP_BINARY_OP_CONCATENATE:
  case ROUP_BINARY_OP_LOGICAL_EQV:
  case ROUP_BINARY_OP_LOGICAL_NEQV:
    unsupported("an operator of Fortran");
  }
  ROSE_ABORT();
}

Operator operatorOf(RoupAssignmentOp operation) {
  switch (operation) {
  case ROUP_ASSIGNMENT_OP_ASSIGN:
    return SgFunctionCallExp::e_binary_assign;
  case ROUP_ASSIGNMENT_OP_ADD_ASSIGN:
    return SgFunctionCallExp::e_binary_plus_assign;
  case ROUP_ASSIGNMENT_OP_SUBTRACT_ASSIGN:
    return SgFunctionCallExp::e_binary_minus_assign;
  case ROUP_ASSIGNMENT_OP_MULTIPLY_ASSIGN:
    return SgFunctionCallExp::e_binary_multiply_assign;
  case ROUP_ASSIGNMENT_OP_DIVIDE_ASSIGN:
    return SgFunctionCallExp::e_binary_divide_assign;
  case ROUP_ASSIGNMENT_OP_REMAINDER_ASSIGN:
    return SgFunctionCallExp::e_binary_remainder_assign;
  case ROUP_ASSIGNMENT_OP_SHIFT_LEFT_ASSIGN:
    return SgFunctionCallExp::e_binary_left_shift_assign;
  case ROUP_ASSIGNMENT_OP_SHIFT_RIGHT_ASSIGN:
    return SgFunctionCallExp::e_binary_right_shift_assign;
  case ROUP_ASSIGNMENT_OP_BITWISE_AND_ASSIGN:
    return SgFunctionCallExp::e_binary_and_assign;
  case ROUP_ASSIGNMENT_OP_BITWISE_XOR_ASSIGN:
    return SgFunctionCallExp::e_binary_xor_assign;
  case ROUP_ASSIGNMENT_OP_BITWISE_OR_ASSIGN:
    return SgFunctionCallExp::e_binary_or_assign;
  }
  ROSE_ABORT();
}

} // namespace

std::string stringOf(const RoupString &string) {
  return std::string(string.data, string.length);
}

// The parts of a name with their template arguments, which are needed only to
// find what the name means
class RoupExpressions::Name {
public:
  Name(const RoupExpressions &expressions, const RoupQualifiedName &name);
  ~Name();
  Name(const Name &) = delete;
  Name &operator=(const Name &) = delete;

  std::vector<DirectiveNames::Component> components;
  const bool is_global;

private:
  std::list<SgTemplateArgumentPtrList> arguments_;
};

RoupExpressions::Name::Name(const RoupExpressions &expressions,
                            const RoupQualifiedName &name)
    : is_global(name.root.tag == ROUP_NAME_ROOT_GLOBAL) {
  if (name.root.tag == ROUP_NAME_ROOT_DECLTYPE)
    unsupported("a name in a decltype");
  for (size_t index = 0; index < name.segments.count; ++index) {
    const RoupNameSegment &segment = name.segments.items[index];
    DirectiveNames::Component component{stringOf(segment.identifier)};
    component.has_template_keyword = segment.has_template_keyword;
    if (segment.template_arguments != nullptr) {
      SgTemplateArgumentPtrList &arguments = arguments_.emplace_back();
      component.template_arguments = &arguments;
      for (size_t position = 0; position < segment.template_arguments->count;
           ++position) {
        const Operand argument = expressions.buildOperand(
            segment.template_arguments->items[position]);
        arguments.push_back(
            argument.type != nullptr
                ? SageBuilder::buildTemplateArgument(argument.type)
                : SageBuilder::buildTemplateArgument(argument.expression));
      }
    }
    components.push_back(component);
  }
}

RoupExpressions::Name::~Name() {
  for (const SgTemplateArgumentPtrList &arguments : arguments_)
    for (SgTemplateArgument *argument : arguments)
      SageInterface::deleteAST(argument,
                               SageInterface::DeleteAstMode::kRequireIsolated);
}

std::string RoupExpressions::spelling(const RoupSpan &span) const {
  return source_.substr(span.start.byte_offset,
                        span.end.byte_offset - span.start.byte_offset);
}

SgExpression *RoupExpressions::build(const RoupExpr &expression) const {
  const RoupExprKind &kind = expression.kind;
  switch (kind.tag) {
  case ROUP_EXPR_KIND_LITERAL:
    return buildLiteral(kind.literal, spelling(expression.span));
  case ROUP_EXPR_KIND_NAME:
    return buildName(kind.name);
  case ROUP_EXPR_KIND_THIS:
    return expressions_.names.buildThis();
  case ROUP_EXPR_KIND_SIZEOF:
    return buildSizeof(kind.sizeof_);
  case ROUP_EXPR_KIND_ALIGNOF:
    return buildAlignof(kind.alignof_);
  case ROUP_EXPR_KIND_NOEXCEPT:
    return SageBuilder::buildNoexceptOp(build(*kind.noexcept_));
  case ROUP_EXPR_KIND_CONSTRUCT:
    return buildConstruct(kind.construct, spelling(expression.span));
  case ROUP_EXPR_KIND_PARENTHESIZED: {
    SgExpression *inner = build(*kind.parenthesized);
    inner->set_need_paren(true);
    return inner;
  }
  case ROUP_EXPR_KIND_CAST:
    return buildCast(kind.cast, spelling(expression.span));
  case ROUP_EXPR_KIND_UNARY:
    return buildUnary(kind.unary);
  case ROUP_EXPR_KIND_BINARY:
    return buildBinary(operatorOf(kind.binary.op), *kind.binary.left,
                       *kind.binary.right);
  case ROUP_EXPR_KIND_CONDITIONAL: {
    SgExpression *condition = build(*kind.conditional.condition);
    SgExpression *then_expression = build(*kind.conditional.then_expr);
    SgExpression *else_expression = build(*kind.conditional.else_expr);
    return expressions_.buildConditional(condition, then_expression,
                                         else_expression);
  }
  case ROUP_EXPR_KIND_ASSIGNMENT:
    return buildBinary(operatorOf(kind.assignment.op), *kind.assignment.target,
                       *kind.assignment.value);
  case ROUP_EXPR_KIND_CALL: {
    if (kind.call.callee->kind.tag == ROUP_EXPR_KIND_NAME)
      if (SgType *type = findType(kind.call.callee->kind.name, false))
        return buildConstruct(type, kind.call.arguments,
                              spelling(expression.span));
    SgExprListExp *arguments = buildList(kind.call.arguments);
    return expressions_.buildCall(buildCallee(*kind.call.callee, *arguments),
                                  arguments);
  }
  case ROUP_EXPR_KIND_SUBSCRIPT:
    return buildSubscript(kind.subscript);
  case ROUP_EXPR_KIND_MEMBER:
    return buildMember(expression, nullptr);
  case ROUP_EXPR_KIND_POSTFIX:
    return expressions_.buildUnary(kind.postfix.op == ROUP_POSTFIX_OP_INCREMENT
                                       ? SgFunctionCallExp::e_postfix_increment
                                       : SgFunctionCallExp::e_postfix_decrement,
                                   build(*kind.postfix.operand));
  default:
    unsupported("'" + spelling(expression.span) + "'");
  }
}

SgExpression *
RoupExpressions::buildMember(const RoupExpr &expression,
                             const SgExprListExp *arguments) const {
  const RoupExprKindMember &access = expression.kind.member;
  const RoupQualifiedName &member = access.member;
  if (member.root.tag != ROUP_NAME_ROOT_LOCAL || member.segments.count != 1 ||
      member.segments.items->template_arguments != nullptr)
    unsupported("the qualified member in '" + spelling(expression.span) + "'");
  return expressions_.buildMember(
      build(*access.base), stringOf(member.segments.items->identifier),
      access.access == ROUP_MEMBER_ACCESS_ARROW, arguments);
}

SgExpression *
RoupExpressions::buildCallee(const RoupExpr &expression,
                             const SgExprListExp &arguments) const {
  switch (expression.kind.tag) {
  case ROUP_EXPR_KIND_NAME: {
    const Name name(*this, expression.kind.name);
    return expressions_.buildCallee(name.components, name.is_global, arguments);
  }
  case ROUP_EXPR_KIND_MEMBER:
    return buildMember(expression, &arguments);
  default:
    return build(expression);
  }
}

SgExpression *
RoupExpressions::build(const RoupOmpDoacrossVectorItem &item) const {
  SgExpression *variable = buildName(item.variable);
  if (item.offset == nullptr)
    return variable;
  const bool is_sum = item.offset->tag == ROUP_OMP_DOACROSS_OFFSET_ADD;
  return expressions_.buildBinary(
      is_sum ? SgFunctionCallExp::e_binary_plus
             : SgFunctionCallExp::e_binary_minus,
      variable, build(is_sum ? item.offset->add : item.offset->subtract));
}

SgExprListExp *
RoupExpressions::buildList(const RoupExprList &expressions) const {
  SgExprListExp *list = SageBuilder::buildExprListExp();
  for (size_t index = 0; index < expressions.count; ++index)
    list->append_expression(build(expressions.items[index]));
  return list;
}

SgExprListExp *
RoupExpressions::buildList(const RoupClauseItemList &items) const {
  SgExprListExp *list = SageBuilder::buildExprListExp();
  for (size_t index = 0; index < items.count; ++index) {
    const RoupClauseItem &item = items.items[index];
    ROSE_ASSERT(item.tag != ROUP_CLAUSE_ITEM_FORTRAN_COMMON_BLOCK);
    list->append_expression(build(item.variable));
  }
  return list;
}

SgExpression *RoupExpressions::buildLiteral(const RoupLiteral &literal,
                                            const std::string &spelling) const {
  switch (literal.tag) {
  case ROUP_LITERAL_BOOLEAN:
    return SageBuilder::buildBoolValExp(literal.boolean);
  case ROUP_LITERAL_NULL_POINTER:
    return SageBuilder::buildNullptrValExp();
  case ROUP_LITERAL_INTEGER: {
    const RoupIntegerLiteral &integer = literal.integer;
    const bool has_suffix = integer.suffix.tag == ROUP_INTEGER_SUFFIX_C;
    if (integer.value.high != 0 || (has_suffix && integer.suffix.c.size_t))
      unsupported("the integer '" + spelling + "'");
    unsigned longs = 0;
    if (has_suffix && integer.suffix.c.width != ROUP_C_INTEGER_WIDTH_DEFAULT)
      longs = integer.suffix.c.width == ROUP_C_INTEGER_WIDTH_LONG ? 1 : 2;
    return expressions_.buildInteger(
        {integer.value.low, integer.base == ROUP_INTEGER_BASE_DECIMAL,
         has_suffix && integer.suffix.c.unsigned_, longs},
        spelling);
  }
  case ROUP_LITERAL_REAL:
    switch (literal.real.suffix.c) {
    case ROUP_C_REAL_SUFFIX_FLOAT:
      return sourceLiteral(SageBuilder::buildFloatVal_nfi(
          std::strtof(decimalOf(literal.real).c_str(), nullptr), spelling));
    case ROUP_C_REAL_SUFFIX_DOUBLE:
      return sourceLiteral(SageBuilder::buildDoubleVal_nfi(
          std::strtod(decimalOf(literal.real).c_str(), nullptr), spelling));
    case ROUP_C_REAL_SUFFIX_LONG_DOUBLE:
      return sourceLiteral(SageBuilder::buildLongDoubleVal_nfi(
          std::strtold(decimalOf(literal.real).c_str(), nullptr), spelling));
    }
    ROSE_ABORT();
  case ROUP_LITERAL_CHARACTER: {
    const RoupCharacterLiteral &character = literal.character;
    const RoupLiteralCodeUnit &unit = character.code_unit;
    const uint32_t value = unit.tag == ROUP_LITERAL_CODE_UNIT_SCALAR
                               ? unit.scalar
                               : unit.numeric_escape.value;
    if (character.encoding != ROUP_CHARACTER_ENCODING_ORDINARY || value > 0xFF)
      unsupported("the character " + spelling);
    SgCharVal *result =
        SageBuilder::buildCharVal_nfi(static_cast<char>(value), spelling);
    if (SageInterface::is_C_language())
      result->set_literal_type(SageBuilder::buildIntType());
    return sourceLiteral(result);
  }
  case ROUP_LITERAL_STRING: {
    if (literal.string.encoding != ROUP_CHARACTER_ENCODING_ORDINARY)
      unsupported("the string " + spelling);
    const std::string bytes = bytesOf(literal.string);
    SgStringVal *result = SageBuilder::buildStringVal_nfi(bytes);
    result->set_literal_type(expressions_.types.ofString(bytes.size()));
    return sourceLiteral(result);
  }
  }
  ROSE_ABORT();
}

SgExpression *RoupExpressions::buildName(const RoupString &name) const {
  return expressions_.names.buildValue({{stringOf(name), nullptr}}, false);
}

SgExpression *RoupExpressions::buildName(const RoupQualifiedName &name) const {
  const Name parts(*this, name);
  return expressions_.names.buildValue(parts.components, parts.is_global);
}

RoupExpressions::Operand
RoupExpressions::buildOperand(const RoupTypeOrExpression &operand) const {
  switch (operand.tag) {
  case ROUP_TYPE_OR_EXPRESSION_TYPE:
    return {buildType(*operand.type), nullptr};
  case ROUP_TYPE_OR_EXPRESSION_EXPRESSION:
    return {nullptr, build(*operand.expression)};
  case ROUP_TYPE_OR_EXPRESSION_NAME:
    if (SgType *type = findType(operand.name, false))
      return {type, nullptr};
    return {nullptr, buildName(operand.name)};
  case ROUP_TYPE_OR_EXPRESSION_AMBIGUOUS:
    if (isType(*operand.ambiguous.type_name))
      return {buildType(*operand.ambiguous.type_name), nullptr};
    return {nullptr, build(*operand.ambiguous.expression)};
  }
  ROSE_ABORT();
}

SgExpression *
RoupExpressions::buildSizeof(const RoupTypeOrExpression &operand) const {
  SgType *type = SageInterface::requireTargetSizeType(directive_);
  const Operand built = buildOperand(operand);
  return built.type != nullptr
             ? SageBuilder::buildSizeOfOp(built.type, type)
             : SageBuilder::buildSizeOfOp(built.expression, type);
}

SgExpression *
RoupExpressions::buildAlignof(const RoupExprKindAlignof &expression) const {
  SgType *type = SageInterface::requireTargetSizeType(directive_);
  const auto kind = expression.operator_ == ROUP_ALIGNOF_OPERATOR_REQUIRED
                        ? SgExpression::e_alignof
                        : SgExpression::e_preferred_alignof;
  const Operand built = buildOperand(expression.operand);
  return built.type != nullptr
             ? SageBuilder::buildAlignOfOp(built.type, type, kind)
             : SageBuilder::buildAlignOfOp(built.expression, type, kind);
}

SgExpression *
RoupExpressions::buildConstruct(const RoupExprKindConstruct &construct,
                                const std::string &spelling) const {
  SgType *type = buildType(*construct.type_name);
  if (construct.arguments.tag == ROUP_CONSTRUCTOR_ARGUMENTS_PARENTHESIZED)
    return buildConstruct(type, construct.arguments.parenthesized, spelling);
  const RoupInitializerElementList &elements = construct.arguments.braced;
  if (elements.count != 1 || elements.items->designators.count != 0 ||
      elements.items->value.tag != ROUP_INITIALIZER_EXPRESSION)
    unsupported("'" + spelling + "'");
  return buildConstruct(type, *elements.items->value.expression, true,
                        spelling);
}

SgExpression *
RoupExpressions::buildConstruct(SgType *type, const RoupExprList &arguments,
                                const std::string &spelling) const {
  if (arguments.count != 1)
    unsupported("'" + spelling + "'");
  return buildConstruct(type, *arguments.items, false, spelling);
}

SgExpression *
RoupExpressions::buildConstruct(SgType *type, const RoupExpr &value,
                                bool is_list,
                                const std::string &spelling) const {
  if (isObjectType(type))
    unsupported("the construction of an object in '" + spelling + "'");
  SgExpression *operand = requireValue(build(value), type, spelling);
  if (Rose::AST::isDependentType(type) ||
      Rose::AST::isDependentType(operand->get_type()))
    return buildDependentConstruct(type, operand, is_list);
  if (is_list) {
    SgExprListExp *values = SageBuilder::buildExprListExp();
    values->append_expression(operand);
    operand = SageBuilder::buildAggregateInitializer(
        values, type,
        SgAggregateInitializer::e_aggregate_initializer_source_braced);
  }
  // If T isn't a class, "T(value)" means the same as "(T)value".
  SgCastExp *cast =
      SageBuilder::buildCastExp(operand, type, SgCastExp::e_C_style_cast);
  cast->set_cast_type(is_list ? SgCastExp::e_functional_list_cast
                              : SgCastExp::e_functional_cast);
  cast->validate_semantic_conversion();
  return cast;
}

SgExpression *RoupExpressions::buildCast(const RoupExprKindCast &cast,
                                         const std::string &spelling) const {
  const auto style = [&] {
    switch (cast.style) {
    case ROUP_CAST_STYLE_PARENTHESIZED:
      return SgCastExp::e_C_style_cast;
    case ROUP_CAST_STYLE_STATIC:
      return SgCastExp::e_static_cast;
    case ROUP_CAST_STYLE_DYNAMIC:
      return SgCastExp::e_dynamic_cast;
    case ROUP_CAST_STYLE_CONST:
      return SgCastExp::e_const_cast;
    case ROUP_CAST_STYLE_REINTERPRET:
      return SgCastExp::e_reinterpret_cast;
    }
    ROSE_ABORT();
  }();
  SgType *type = buildType(*cast.type_name);
  return SageBuilder::buildCastExp(
      requireValue(build(*cast.operand), type, spelling), type, style);
}

SgExpression *
RoupExpressions::buildUnary(const RoupExprKindUnary &unary) const {
  SgExpression *operand = build(*unary.operand);
  if (unary.op == ROUP_UNARY_OP_ADDRESS_OF)
    return expressions_.buildAddress(operand, isQualifiedName(*unary.operand));
  return expressions_.buildUnary(operatorOf(unary.op), operand);
}

SgExpression *RoupExpressions::buildBinary(Operator operation,
                                           const RoupExpr &left,
                                           const RoupExpr &right) const {
  SgExpression *lhs = build(left);
  return expressions_.buildBinary(operation, lhs, build(right));
}

SgExpression *
RoupExpressions::buildSubscript(const RoupExprKindSubscript &subscript) const {
  if (subscript.subscript.tag == ROUP_SUBSCRIPT_INDEX)
    return buildBinary(SgFunctionCallExp::e_subscript_operator_surface,
                       *subscript.base, *subscript.subscript.index);
  SgExpression *base = build(*subscript.base);
  const RoupArraySection &section = subscript.subscript.section;
  const auto bound = [&](const RoupExpr *expression) {
    return expression != nullptr ? build(*expression) : nullptr;
  };
  SgExpression *lower = bound(section.lower);
  SgExpression *length = bound(section.upper_or_length);
  return expressions_.buildSection(base, lower, length, bound(section.stride));
}

SgType *RoupExpressions::findType(const RoupQualifiedName &name,
                                  bool is_tag) const {
  const Name parts(*this, name);
  return expressions_.names.findType(parts.components, parts.is_global, is_tag);
}

SgType *RoupExpressions::findType(const RoupCTypeKindNamed &type) const {
  if (type.keyword != nullptr &&
      *type.keyword == ROUP_C_TYPE_KEYWORD_TYPENAME) {
    const Name parts(*this, type.name);
    SgType *found =
        expressions_.names.findType(parts.components, parts.is_global, false);
    return found != nullptr ? found
                            : expressions_.names.buildDependentType(
                                  parts.components, parts.is_global);
  }
  return findType(type.name, type.keyword != nullptr &&
                                 *type.keyword != ROUP_C_TYPE_KEYWORD_TYPENAME);
}

// Whether the innermost name in what can also be an expression means a type
bool RoupExpressions::isType(const RoupTypeName &type_name) const {
  ROSE_ASSERT(type_name.kind.tag == ROUP_TYPE_NAME_KIND_C);
  for (const RoupCType *type = &type_name.kind.c;;) {
    const RoupCTypeKind &kind = type->kind;
    switch (kind.tag) {
    case ROUP_C_TYPE_KIND_POINTER:
      type = kind.pointer;
      break;
    case ROUP_C_TYPE_KIND_REFERENCE:
      type = kind.reference.referent;
      break;
    case ROUP_C_TYPE_KIND_ARRAY:
      type = kind.array.element;
      break;
    case ROUP_C_TYPE_KIND_FUNCTION:
      type = &kind.function->result;
      break;
    case ROUP_C_TYPE_KIND_NAMED:
      return findType(kind.named) != nullptr;
    default:
      return true;
    }
  }
}

SgType *RoupExpressions::buildType(const RoupTypeName &type_name) const {
  ROSE_ASSERT(type_name.kind.tag == ROUP_TYPE_NAME_KIND_C);
  SgType *type = buildType(type_name.kind.c);
  if (type == nullptr)
    unsupported("the type '" + spelling(type_name.span) + "'");
  return type;
}

SgType *RoupExpressions::buildType(const RoupCType &type) const {
  if (type.qualifiers.is_restrict || type.qualifiers.is_atomic)
    return nullptr;
  const RoupCTypeKind &kind = type.kind;
  SgType *result = nullptr;
  switch (kind.tag) {
  case ROUP_C_TYPE_KIND_FUNDAMENTAL:
    result = buildFundamentalType(kind.fundamental);
    break;
  case ROUP_C_TYPE_KIND_NAMED:
    result = findType(kind.named);
    if (result == nullptr)
      fail("'" + nameOf(kind.named.name) + "' is not a type");
    break;
  case ROUP_C_TYPE_KIND_POINTER:
    if ((result = buildType(*kind.pointer)) != nullptr)
      result = SageBuilder::buildPointerType(result);
    break;
  case ROUP_C_TYPE_KIND_REFERENCE:
    if ((result = buildType(*kind.reference.referent)) == nullptr)
      break;
    if (kind.reference.is_rvalue)
      result = SageBuilder::buildRvalueReferenceType(result);
    else
      result = SageBuilder::buildReferenceType(result);
    break;
  case ROUP_C_TYPE_KIND_ARRAY: {
    if (kind.array.bound.tag != ROUP_C_ARRAY_BOUND_EXPRESSION ||
        (result = buildType(*kind.array.element)) == nullptr)
      return nullptr;
    SgExpression *bound = build(*kind.array.bound.expression);
    if (!SageInterface::evaluateConstIntegerExpression(bound).hasValue_) {
      SageInterface::deleteAST(bound);
      return nullptr;
    }
    result = SageBuilder::buildArrayType(result, bound);
    break;
  }
  default:
    break;
  }
  return result != nullptr
             ? SageInterface::addQualifiers(result, type.qualifiers.is_const,
                                            type.qualifiers.is_volatile)
             : nullptr;
}
