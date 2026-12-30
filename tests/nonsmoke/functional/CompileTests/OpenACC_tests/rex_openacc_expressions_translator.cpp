#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "rose.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

// Every directive of the input follows a statement "(void)(expression);" and
// has a clause "if(expression)". Both expressions must have the same text, the
// same type and the same numbers.

namespace {

// The type of the value, where arrays are pointers
SgType *valueType(SgExpression *expression) {
  SgType *type = Rose::AST::unspelledType(
      Rose::AST::referencedType(expression->get_type()));
  if (auto *array = isSgArrayType(type))
    return SageBuilder::buildPointerType(array->get_base_type());
  return type;
}

std::string text(SgExpression *expression) {
  std::string result = expression->unparseToString();
  result.erase(std::remove_if(result.begin(), result.end(),
                              [](unsigned char character) {
                                return std::isspace(character) != 0;
                              }),
               result.end());
  return result;
}

// The text without the parentheses around single names, which the translator
// writes in different places
std::string withoutNameParentheses(std::string text) {
  const auto is_name = [](unsigned char character) {
    return std::isalnum(character) != 0 || character == '_';
  };
  for (size_t begin = text.find('('); begin != std::string::npos;
       begin = text.find('(', begin + 1)) {
    const size_t end = text.find(')', begin);
    if ((begin == 0 || !is_name(text[begin - 1])) &&
        std::all_of(text.begin() + begin + 1, text.begin() + end, is_name)) {
      text.erase(end, 1);
      text.erase(begin, 1);
    }
  }
  return text;
}

// The values of the literals, which the text has as the source spells them
std::vector<double> numbers(SgExpression *expression) {
  std::vector<double> result;
  for (SgNode *node : NodeQuery::querySubTree(expression, V_SgValueExp)) {
    auto *literal = isSgValueExp(node);
    if (auto *number = isSgDoubleVal(literal))
      result.push_back(number->get_value());
    else if (auto *number = isSgFloatVal(literal))
      result.push_back(number->get_value());
    else if (!isSgTemplateParameterVal(literal) &&
             SageInterface::isStrictIntegerType(literal->get_type()))
      result.push_back(SageInterface::getIntegerConstantValue(literal));
  }
  return result;
}

} // namespace

int main(int argc, char **argv) {
  SgProject *project = frontend(argc, argv);
  ROSE_ASSERT(project != nullptr && frontendExitStatus(project) == 0);
  size_t directives = 0;
  bool failed = false;
  for (SgNode *node : NodeQuery::querySubTree(project, V_SgAccIfClause)) {
    SgExpression *condition = isSgAccIfClause(node)->get_expression();
    SgStatement *directive = isSgStatement(node->get_parent());
    auto *statement =
        isSgExprStatement(SageInterface::getPreviousStatement(directive));
    ROSE_ASSERT(statement != nullptr);
    auto *discarded = isSgCastExp(statement->get_expression());
    ROSE_ASSERT(discarded != nullptr);
    SgExpression *expected = discarded->get_operand();
    expected->set_need_paren(false);
    const int line = directive->get_file_info()->get_line();
    // The expected text is the operand of a cast.
    const std::string condition_text = withoutNameParentheses(text(condition));
    const std::string expected_text = withoutNameParentheses(text(expected));
    if (expected_text != condition_text &&
        expected_text != '(' + condition_text + ')') {
      failed = true;
      std::cerr << "line " << line << ": " << text(condition) << " instead of "
                << text(expected) << '\n';
    }
    SgType *expected_type = valueType(expected);
    SgType *type = valueType(condition);
    if (!SageInterface::isEquivalentType(expected_type, type)) {
      failed = true;
      std::cerr << "line " << line << ": the type of " << text(condition)
                << " is " << type->get_mangled() << " instead of "
                << expected_type->get_mangled() << '\n';
    }
    if (numbers(expected) != numbers(condition)) {
      failed = true;
      std::cerr << "line " << line << ": wrong numbers in " << text(condition)
                << '\n';
    }
    ++directives;
  }
  std::cout << directives << " directives\n";
  return failed || directives == 0 ? 1 : 0;
}
