/* OpenMP C and C++ Grammar */
/* Author: Markus Schordan, 2003 */
/* Modified by Christian Biesinger 2006 for OpenMP 2.0 */
/* Modified by Chunhua Liao for OpenMP 3.0, 2008 */
/* Updated by Chunhua Liao for OpenMP 4.5,  2017 */

/*
To debug bison conflicts, use the following command line in the build tree

/bin/sh ../../../../sourcetree/config/ylwrap
../../../../sourcetree/src/frontend/Sab.h `echo expression_parser.cc | sed -e
s/cc$/hh/ -e s/cpp$/hpp/ -e s/cxx$/hxx/ -e s/c++$/h++/ -e s/c$/h/` y.output
expression_parser.output -- bison -y -d -r state in the build tree
*/
%define api.prefix {omp_exprparser_}
%defines
%define parse.error verbose

%code requires {
class SgExpression;
}

%{
/* DQ (2/10/2014): IF is conflicting with template IF. */
#undef IF

#include "AstNodes/Expression/ExpressionTypeClassification.h"
#include "Rose/StringUtility/Escape.h"
#include "directiveExpressions.h"
#include "ompAstConstruction.h"
#include "sage3basic.h" // Sage Interface and Builders
#include "sageBuilder.h"
#include <assert.h>
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <set>
#include <stdio.h>
#include <vector>

  using namespace OmpSupport;
  using namespace SageInterface;

  /* Parser - BISON */

  /*the scanner function*/
  extern int omp_exprparser_lex();

  /*A customized initialization function for the scanner, str is the string to
   * be scanned.*/
  extern void omp_exprparser_lexer_init(const char *str);
  extern void omp_exprparser_lexer_finish();
  extern bool omp_exprparser_lexer_is_clean();

  extern SgExpression *parseExpression(SgNode *, const char *);
  extern SgExpression *parseArraySectionExpression(SgNode *, const char *);

  static int omp_exprparser_error(const char *);

  // The context node with the pragma annotation being parsed
  //
  // We attach the attribute to the pragma declaration directly for now,
  // A few OpenMP directive does not affect the next structure block
  // This variable is set by the prefix_parser_init() before prefix_parse() is
  // called.
  // Liao
  static SgNode *omp_directive_node;

  static const char *orig_str;

  // The current expression node being generated
  static SgExpression *current_exp = NULL;
  // a flag to indicate if the program is looking forward in the symbol table
  static std::map<std::string, SgVariableSymbol *>
      omp_exprparser_context_variable_symbols;
  // The function that a declarative directive describes
  static SgFunctionDeclaration *omp_exprparser_context_function = NULL;
  static std::set<std::string> omp_exprparser_context_name_expressions;

  // Grammar entry-state flags.  Successful reductions must restore both before
  // the wrapper releases the non-reentrant parser invocation.
  static bool is_ompparser_variable = false;
  static bool is_ompparser_expression = false;

  static void requireIdleOpenMPExpressionParser(const char *operation) {
    OmpSupport::requireOpenMPConversionSession();
    if (operation == NULL || omp_directive_node != NULL || orig_str != NULL ||
        current_exp != NULL || is_ompparser_variable ||
        is_ompparser_expression || !omp_exprparser_lexer_is_clean()) {
      std::cerr << "REX_OMP_AST_INVARIANT[expression-parser-lifecycle]: "
                << (operation != NULL ? operation : "<null>")
                << " requires an idle OpenMP expression parser\n";
      ROSE_ABORT();
    }
  }

  static void beginOpenMPExpressionParse(SgNode * directive, const char *str) {
    requireIdleOpenMPExpressionParser("parse entry");
    if (directive == NULL || str == NULL || str[0] == '\0') {
      std::cerr << "REX_OMP_AST_INVARIANT[expression-parser-input]: OpenMP "
                   "expression parse requires a directive and nonempty "
                   "source text\n";
      ROSE_ABORT();
    }
    orig_str = str;
    omp_directive_node = directive;
    omp_exprparser_lexer_init(str);
  }

  static SgExpression *finishOpenMPExpressionParse(int parse_status) {
    if (parse_status != 0 || omp_directive_node == NULL || orig_str == NULL ||
        is_ompparser_variable || is_ompparser_expression) {
      std::cerr << "REX_OMP_AST_INVARIANT[expression-parser-lifecycle]: "
                   "OpenMP expression parser did not complete its exact "
                   "grammar state\n";
      ROSE_ABORT();
    }
    SgExpression *result = current_exp;
    omp_exprparser_lexer_finish();
    omp_directive_node = NULL;
    orig_str = NULL;
    current_exp = NULL;
    return result;
  }

  static void requireOpenMPGeneratedExpressionSource(SgExpression * expression,
                                                     const char *producer) {
    Sg_File_Info *primary =
        expression != NULL ? expression->get_file_info() : NULL;
    Sg_File_Info *start =
        expression != NULL ? expression->get_startOfConstruct() : NULL;
    Sg_File_Info *end =
        expression != NULL ? expression->get_endOfConstruct() : NULL;
    Sg_File_Info *operator_position =
        expression != NULL ? expression->get_operatorPosition() : NULL;
    auto exact = [expression](Sg_File_Info *info) {
      return info != NULL && info->get_parent() == expression &&
             info->isTransformation() && info->isOutputInCodeGeneration();
    };
    if (producer == NULL || !exact(primary) || !exact(start) || !exact(end) ||
        !exact(operator_position)) {
      std::cerr << "REX_OMP_AST_INVARIANT[expression-parser-source]: "
                << (producer != NULL ? producer : "<null>")
                << " did not publish one exact generated source identity\n";
      ROSE_ABORT();
    }
  }

  static SgExprListExp *buildOpenMPExpressionList() {
    SgExprListExp *list = SageBuilder::buildExprListExp_nfi();
    SageInterface::setOneSourcePositionForTransformation(list);
    requireOpenMPGeneratedExpressionSource(list,
                                           "parenthesized expression list");
    return list;
  }

  static DirectiveExpressions expressions() {
    return DirectiveExpressions(omp_directive_node,
                                omp_exprparser_context_function);
  }
  static DirectiveExpressionTypes types() {
    return DirectiveExpressionTypes(omp_directive_node);
  }
  using Operator = DirectiveExpressions::Operator;

  // The scanner accepts only valid suffixes, but also 08.
  static SgExpression *buildOpenMPIntegerLiteral(const char *source) {
    const std::string spelling(source);
    errno = 0;
    char *end = NULL;
    DirectiveExpressions::Integer integer = {
        std::strtoull(source, &end, 0),
        spelling[0] != '0' || spelling.size() == 1, false, 0};
    bool is_number = errno != ERANGE;
    for (const char *letter = end; *letter != '\0'; ++letter) {
      if (*letter == 'u' || *letter == 'U') {
        integer.has_unsigned_suffix = true;
      } else if (*letter == 'l' || *letter == 'L') {
        ++integer.longs;
      } else {
        is_number = false;
      }
    }
    if (!is_number) {
      std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: invalid or "
                   "out-of-range C/C++ integer literal '"
                << spelling << "'\n";
      ROSE_ABORT();
    }
    return expressions().buildInteger(integer, spelling);
  }

  static bool isKnownVariableSymbolType(SgVariableSymbol * symbol);
  static SgExpression *buildOpenMPIdentifierExpression(
      const std::string &name);

  void omp_exprparser_clear_context_variable_symbols() {
    requireIdleOpenMPExpressionParser("context clear");
    omp_exprparser_context_variable_symbols.clear();
    omp_exprparser_context_function = NULL;
    omp_exprparser_context_name_expressions.clear();
  }

  void omp_exprparser_add_context_variable_symbol(SgVariableSymbol * symbol) {
    requireIdleOpenMPExpressionParser("context-symbol installation");
    if (symbol == NULL || symbol->get_declaration() == NULL ||
        symbol->get_name().is_null()) {
      std::cerr << "REX_OMP_AST_INVARIANT[context-symbol]: invalid "
                   "directive-local variable symbol\n";
      ROSE_ABORT();
    }
    const std::string name = symbol->get_name().getString();
    if (!omp_exprparser_context_variable_symbols.emplace(name, symbol).second) {
      std::cerr << "REX_OMP_AST_INVARIANT[context-symbol]: duplicate "
                   "directive-local variable '"
                << name << "'\n";
      ROSE_ABORT();
    }
  }

  void omp_exprparser_set_context_function(SgFunctionDeclaration * function) {
    requireIdleOpenMPExpressionParser("context-function installation");
    ROSE_ASSERT(function != NULL && omp_exprparser_context_function == NULL);
    omp_exprparser_context_function = function;
  }

  void omp_exprparser_add_context_name_expression(const std::string &name) {
    requireIdleOpenMPExpressionParser("context-name installation");
    if (name.empty()) {
      std::cerr << "REX_OMP_AST_INVARIANT[context-name]: empty "
                   "directive-local name\n";
      ROSE_ABORT();
    }
    omp_exprparser_context_name_expressions.insert(name);
  }

  // add ompparser var
  static bool addOmpVariableExpr(SgExpression *);

  static bool isKnownVariableSymbolType(SgVariableSymbol * symbol) {
    if (symbol == NULL) {
      return false;
    }
    SgType *type = DirectiveExpressionTypes::valueType(symbol->get_type());
    return type != NULL && isSgTypeUnknown(type) == NULL;
  }

  static SgExpression *buildOpenMPIdentifierExpression(
      const std::string &name) {
    const DirectiveNames names = expressions().names;
    if (name == "this") {
      return names.buildThis();
    }
    const auto local = omp_exprparser_context_variable_symbols.find(name);
    if (local != omp_exprparser_context_variable_symbols.end()) {
      if (local->second == NULL ||
          local->second->get_declaration() == NULL ||
          !isKnownVariableSymbolType(local->second)) {
        std::cerr << "REX_OMP_AST_INVARIANT[sage-name-lookup]: "
                     "directive-local identifier '"
                  << name << "' has no exact typed Sage identity\n";
        ROSE_ABORT();
      }
      return SageBuilder::buildVarRefExp(local->second);
    }
    if (omp_exprparser_context_name_expressions.count(name) != 0 ||
        name == "omp_all_memory" || name == "omp_cur_iteration") {
      SgOmpNameExpression *expression = new SgOmpNameExpression(name);
      SageInterface::setOneSourcePositionForTransformation(expression);
      return expression;
    }

    std::vector<DirectiveNames::Component> components;
    const bool explicit_global = name.compare(0, 2, "::") == 0;
    size_t begin = explicit_global ? 2 : 0;
    while (begin <= name.size()) {
      const size_t separator = name.find("::", begin);
      const size_t end =
          separator == std::string::npos ? name.size() : separator;
      if (end == begin) {
        std::cerr << "REX_OMP_AST_INVARIANT[sage-name-lookup]: empty "
                     "component in '"
                  << name << "'\n";
        ROSE_ABORT();
      }
      components.push_back({name.substr(begin, end - begin)});
      if (separator == std::string::npos) {
        break;
      }
      begin = separator + 2;
    }
    if (components.empty()) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-name-lookup]: empty "
                   "identifier spelling\n";
      ROSE_ABORT();
    }

    return names.buildValue(components, explicit_global);
  }

%}

%locations

    /* The %union declaration specifies the entire collection of possible data
    types for semantic values. these names are used in the %token and %type
    declarations to pick one of the types for a terminal or nonterminal symbol
corresponding C type is union name defaults to YYSTYPE.
*/

%union {
  int itype;
  double ftype;
  const char *stype;
  void *ptype; /* For expressions */
  struct {
    const char *spelling;
    bool qualified;
  } identifier;
  struct {
    SgExpression *node;
    bool qualified_id;
  } operand;
}

        /*Some operators have a suffix 2 to avoid name conflicts with ROSE's
          existing types, We may want to reuse them if it is proper.
          experimental BEGIN END are defined by default, we use TARGET_BEGIN
          TARGET_END instead. Liao*/
%token '(' ')' ',' ':' '+' '*' '-' '&' '!' '~' '^' '|' LOGAND LOGOR
              SHLEFT SHRIGHT PLUSPLUS MINUSMINUS PTR_TO '.' LE_OP2 GE_OP2
                  EQ_OP2 NE_OP2 RIGHT_ASSIGN2 LEFT_ASSIGN2 ADD_ASSIGN2
                      SUB_ASSIGN2 MUL_ASSIGN2 DIV_ASSIGN2 MOD_ASSIGN2
                          AND_ASSIGN2 XOR_ASSIGN2 OR_ASSIGN2 DEPEND IN OUT INOUT
                              MERGEABLE LEXICALERROR IDENTIFIER MIN MAX VARLIST
                                  ARRAY_SECTION STATIC_CAST SIZEOF TYPE_INT
        /*We ignore NEWLINE since we only care about the pragma string , We
           relax the syntax check by allowing it as part of line continuation */
%token <identifier> ID_EXPRESSION
%token <stype> ICONSTANT EXPRESSION HEXCONSTANT
              STRING_LITERAL

        /* nonterminals names, types for semantic values, only for nonterminals
         * representing expressions!! not for clauses with expressions.
         */
%type <ptype> expression assignment_expr conditional_expr logical_or_expr
            logical_and_expr inclusive_or_expr exclusive_or_expr and_expr
                equality_expr relational_expr shift_expr additive_expr
                    multiplicative_expr cast_expr parenthesized_argument_list
                            parenthesized_argument_list_opt
                                parenthesized_argument_item
%type <operand> primary_expr unary_expr postfix_expr

        /* start point for the parsing */
%start openmp_expression

%%

        /* NOTE: We can't use the EXPRESSION lexer token directly. Instead, we
         * have to first call omp_parse_expr, because we parse up to the
         * terminating paren.
         */

        openmp_expression : omp_varlist |
    omp_expression | omp_array_section;

omp_varlist : VARLIST { is_ompparser_variable = true; }
variable_list { is_ompparser_variable = false; };

omp_expression : EXPRESSION { is_ompparser_expression = true; }
'(' expression ')' { is_ompparser_expression = false; };

omp_array_section : ARRAY_SECTION { is_ompparser_expression = true; }
'(' array_section_list ')' { is_ompparser_expression = false; };

array_section_list : assignment_expr {
  if (!addOmpVariableExpr((SgExpression *)($1)))
    YYABORT;
}
| array_section_list ',' assignment_expr {
  if (!addOmpVariableExpr((SgExpression *)($3)))
    YYABORT;
};

/* Sara Royuela, 04/27/2012
 * Extending grammar to accept conditional expressions, arithmetic and bitwise
 * expressions and member accesses
 */
expression : assignment_expr

                 assignment_expr
    : conditional_expr |
      logical_or_expr | unary_expr '=' assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr RIGHT_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_right_shift_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr LEFT_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_left_shift_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr ADD_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_plus_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr SUB_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_minus_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr MUL_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_multiply_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr DIV_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_divide_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr MOD_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_remainder_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr AND_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_and_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr XOR_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_xor_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
}
| unary_expr OR_ASSIGN2 assignment_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_or_assign, $1.node, (SgExpression *)($3));
  $$ = current_exp;
};

conditional_expr : logical_or_expr '?' assignment_expr ':' assignment_expr {
  current_exp = expressions().buildConditional(
      (SgExpression *)($1), (SgExpression *)($3), (SgExpression *)($5));
  $$ = current_exp;
};

logical_or_expr : logical_and_expr | logical_or_expr LOGOR logical_and_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_logical_or,
      (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

logical_and_expr : inclusive_or_expr |
                   logical_and_expr LOGAND inclusive_or_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_logical_and,
      (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

inclusive_or_expr : exclusive_or_expr |
                    inclusive_or_expr '|' exclusive_or_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_or, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

exclusive_or_expr : and_expr | exclusive_or_expr '^' and_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_xor, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

and_expr : equality_expr | and_expr '&' equality_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_and, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

equality_expr : relational_expr | equality_expr EQ_OP2 relational_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_equal, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
}
| equality_expr NE_OP2 relational_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_not_equal, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

relational_expr : shift_expr | relational_expr '<' shift_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_less, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
  // std::cout<<"debug:
  // buildLessThanOp():\n"<<current_exp->unparseToString()<<std::endl;
}
| relational_expr '>' shift_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_greater, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
}
| relational_expr LE_OP2 shift_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_less_equal,
      (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
}
| relational_expr GE_OP2 shift_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_greater_equal,
      (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

shift_expr : additive_expr | shift_expr SHRIGHT additive_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_right_shift,
      (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
}
| shift_expr SHLEFT additive_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_left_shift,
      (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

additive_expr : multiplicative_expr | additive_expr '+' multiplicative_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_plus, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
}
| additive_expr '-' multiplicative_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_minus, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

multiplicative_expr : cast_expr | multiplicative_expr '*' cast_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_multiply, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
}
| multiplicative_expr '/' cast_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_divide, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
}
| multiplicative_expr '%' cast_expr {
  current_exp = expressions().buildBinary(
      Operator::e_binary_remainder, (SgExpression *)($1), (SgExpression *)($3));
  $$ = current_exp;
};

primary_expr : ICONSTANT {
  current_exp = buildOpenMPIntegerLiteral($1);
  free(const_cast<char *>($1));
  $$ = {current_exp, false};
}
| HEXCONSTANT {
  current_exp = buildOpenMPIntegerLiteral($1);
  free(const_cast<char *>($1));
  $$ = {current_exp, false};
}
| STRING_LITERAL {
  const std::string source_literal((const char *)($1));
  free(const_cast<char *>($1));
  if (source_literal.size() < 2 ||
      source_literal.front() != source_literal.back() ||
      (source_literal.front() != '\'' && source_literal.front() != '"')) {
    std::cerr << "REX_OMP_AST_INVARIANT[string-literal]: lexer "
                 "returned a malformed source literal\n";
    ROSE_ABORT();
  }
  const std::string value = Rose::StringUtility::cUnescape(
      source_literal.substr(1, source_literal.size() - 2));
  SgStringVal *string_literal = SageBuilder::buildStringVal_nfi(value);
  SgType *literal_type = types().ofString(value.size());
  if (string_literal->get_literal_type() != NULL) {
    std::cerr << "REX_OMP_AST_INVARIANT[string-literal]: reconstructed "
                 "literal unexpectedly owns a preexisting semantic type\n";
    ROSE_ABORT();
  }
  string_literal->set_literal_type(literal_type);
  if (source_literal.front() != '"') {
    std::cerr << "REX_OMP_AST_INVARIANT[string-literal]: C/C++ OpenMP "
                 "expression uses a character-literal delimiter\n";
    ROSE_ABORT();
  }
  string_literal->set_literal_spelling_form(
      SgValueExp::e_literal_source_spelled);
  SageInterface::setOneSourcePositionForTransformation(string_literal);
  if (string_literal->get_type() != literal_type) {
    std::cerr << "REX_OMP_AST_INVARIANT[string-literal]: reconstructed "
                 "literal did not retain the frontend-owned semantic type\n";
    ROSE_ABORT();
  }
  current_exp = string_literal;
  $$ = {current_exp, false};
}
| ID_EXPRESSION {
  current_exp = buildOpenMPIdentifierExpression($1.spelling);
  if (current_exp == NULL) {
    std::cerr << "[REX-OMP-UNRESOLVED-CXX-NAME] no symbol for '"
              << $1.spelling << "'\n";
    ROSE_ABORT();
  }
  free(const_cast<char *>($1.spelling));
  $$ = {current_exp, $1.qualified};
}
| '(' expression ')' {
  SgExpression *parenthesized = isSgExpression((SgNode *)($2));
  if (parenthesized != NULL) {
    parenthesized->set_need_paren(true);
    current_exp = parenthesized;
  }
  $$ = {current_exp, false};
};

cast_expr : unary_expr {
  current_exp = $1.node;
  $$ = current_exp;
}
| '(' TYPE_INT ')' cast_expr {
  current_exp = SageBuilder::buildCastExp(
      (SgExpression *)($4),
      SageBuilder::buildIntType(),
      SgCastExp::e_C_style_cast);
  $$ = current_exp;
};

unary_expr : postfix_expr {
  current_exp = $1.node;
  $$ = $1;
}
| PLUSPLUS unary_expr {
  current_exp = expressions().buildUnary(Operator::e_prefix_increment, $2.node);
  $$ = {current_exp, false};
}
| '+' unary_expr {
  current_exp = expressions().buildUnary(Operator::e_prefix_plus, $2.node);
  $$ = {current_exp, false};
}
| '-' unary_expr {
  current_exp = expressions().buildUnary(Operator::e_prefix_minus, $2.node);
  $$ = {current_exp, false};
}
| '!' unary_expr {
  current_exp = expressions().buildUnary(Operator::e_logical_not, $2.node);
  $$ = {current_exp, false};
}
| '~' unary_expr {
  current_exp = expressions().buildUnary(Operator::e_bitwise_not, $2.node);
  $$ = {current_exp, false};
}
| '&' unary_expr {
  current_exp = expressions().buildAddress($2.node, $2.qualified_id);
  $$ = {current_exp, false};
}
| STATIC_CAST '<' TYPE_INT '>' '(' expression ')' {
  current_exp = SageBuilder::buildCastExp(
      (SgExpression *)($6),
      SageBuilder::buildIntType(),
      SgCastExp::e_static_cast);
  $$ = {current_exp, false};
}
| SIZEOF unary_expr {
  current_exp = SageBuilder::buildSizeOfOp(
      $2.node,
      SageInterface::requireTargetSizeType(omp_directive_node));
  $$ = {current_exp, false};
}
| SIZEOF '(' TYPE_INT ')' {
  current_exp = SageBuilder::buildSizeOfOp(
      SageBuilder::buildIntType(),
      SageInterface::requireTargetSizeType(omp_directive_node));
  $$ = {current_exp, false};
}
| '*' unary_expr {
  current_exp =
      expressions().buildUnary(Operator::e_dereference, $2.node);
  $$ = {current_exp, false};
}
| MINUSMINUS unary_expr {
  current_exp = expressions().buildUnary(Operator::e_prefix_decrement, $2.node);
  $$ = {current_exp, false};
}

;
parenthesized_argument_list_opt : %empty { $$ = buildOpenMPExpressionList(); }
| parenthesized_argument_list { $$ = $1; };

parenthesized_argument_list : parenthesized_argument_item {
  SgExprListExp *args = buildOpenMPExpressionList();
  args->append_expression((SgExpression *)($1));
  $$ = args;
}
| parenthesized_argument_list ',' parenthesized_argument_item {
  SgExprListExp *args = isSgExprListExp((SgNode *)($1));
  ROSE_ASSERT(args != NULL);
  args->append_expression((SgExpression *)($3));
  $$ = args;
};

parenthesized_argument_item : assignment_expr { $$ = $1; };

postfix_expr : primary_expr {
  current_exp = $1.node;
  $$ = $1;
}
| postfix_expr '(' parenthesized_argument_list_opt ')' {
  current_exp =
      expressions().buildCall($1.node, (SgExprListExp *)($3));
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ']' {
  current_exp = expressions().buildBinary(
      Operator::e_subscript_operator_surface,
      $1.node, (SgExpression *)($3));
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' expression ']' {
  current_exp = expressions().buildSection(
      $1.node, (SgExpression *)($3), (SgExpression *)($5), NULL);
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' expression ':' expression ']' {
  current_exp = expressions().buildSection(
      $1.node, (SgExpression *)($3), (SgExpression *)($5),
      (SgExpression *)($7));
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' expression ']' {
  current_exp = expressions().buildSection(
      $1.node, NULL, (SgExpression *)($4), NULL);
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' ']' {
  current_exp = expressions().buildSection(
      $1.node, NULL, NULL, NULL);
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' expression ':' expression ']' {
  current_exp = expressions().buildSection(
      $1.node, NULL, (SgExpression *)($4), (SgExpression *)($6));
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' ':' expression ']' {
  current_exp = expressions().buildSection(
      $1.node, NULL, NULL, (SgExpression *)($5));
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' ']' {
  current_exp = expressions().buildSection(
      $1.node, (SgExpression *)($3), NULL, NULL);
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' ':' expression ']' {
  current_exp = expressions().buildSection(
      $1.node, (SgExpression *)($3), NULL, (SgExpression *)($6));
  $$ = {current_exp, false};
}
| postfix_expr '.' ID_EXPRESSION {
  current_exp = expressions().buildMember($1.node, $3.spelling, false);
  free(const_cast<char *>($3.spelling));
  $$ = {current_exp, false};
}
| postfix_expr PTR_TO ID_EXPRESSION {
  current_exp = expressions().buildMember($1.node, $3.spelling, true);
  free(const_cast<char *>($3.spelling));
  $$ = {current_exp, false};
}
| postfix_expr PLUSPLUS {
  current_exp = expressions().buildUnary(
      Operator::e_postfix_increment, $1.node);
  $$ = {current_exp, false};
}
| postfix_expr MINUSMINUS {
  current_exp = expressions().buildUnary(
      Operator::e_postfix_decrement, $1.node);
  $$ = {current_exp, false};
};

/* ----------------------end for parsing expressions ------------------*/

/*  in C
variable-list : identifier
              | variable-list , identifier
*/

/* in C++ (we use the C++ version) */
variable_list : assignment_expr {
  if (!addOmpVariableExpr((SgExpression *)($1)))
    YYABORT;
}
| variable_list ',' assignment_expr {
  if (!addOmpVariableExpr((SgExpression *)($3)))
    YYABORT;
}

%%

    int yyerror(const char *s) {
  SgLocatedNode *lnode = isSgLocatedNode(omp_directive_node);
  if (lnode == NULL || lnode->get_file_info() == NULL) {
    std::cerr << "REX_OMP_AST_INVARIANT[expression-parser-error]: parse "
                 "failure has no exact located directive owner\n";
    ROSE_ABORT();
  }
  MLOG_ERROR_C("omp_exprparser", "Error when parsing pragma at line %d: %s\n",
               lnode->get_file_info()->get_line(), orig_str ? orig_str : "");
  MLOG_ERROR_C("omp_exprparser", "%s\n", s ? s : "unknown parse error");
  ROSE_ABORT();
  return 0; // we want to the program to stop on error
}

static bool addOmpVariableExpr(SgExpression *expr) {
  if (expr == NULL) {
    return false;
  }

  if (SgVarRefExp *vref = isSgVarRefExp(expr)) {
    if (SgVariableSymbol *sym = isSgVariableSymbol(vref->get_symbol())) {
      std::string name = sym->get_name().getString();
      SgInitializedName *declaration = sym->get_declaration();
      if (name.empty() || declaration == NULL ||
          !isKnownVariableSymbolType(sym)) {
        std::cerr << "REX_OMP_AST_INVARIANT[exact-variable]: exact "
                     "C/C++ clause binding has no typed declaration\n";
        ROSE_ABORT();
      }
      if (expr->get_parent() != NULL) {
        std::cerr << "REX_OMP_AST_INVARIANT[exact-variable]: parser "
                     "temporary already has a structural owner\n";
        ROSE_ABORT();
      }
      if (vref->get_originalExpressionTree() != NULL ||
          !vref->get_traversalSuccessorContainer().empty()) {
        std::cerr << "REX_OMP_AST_INVARIANT[exact-variable]: parser variable "
                     "temporary is not an isolated semantic leaf\n";
        ROSE_ABORT();
      }
      delete vref;
      if (SgNode::isLiveNode(expr)) {
        std::cerr << "REX_OMP_AST_INVARIANT[exact-variable]: parser "
                     "temporary remained live after exact identity "
                     "extraction\n";
        ROSE_ABORT();
      }
      OmpSupport::openMPExpressionVariables().push_back(declaration);
      return true;
    }
  }

  if (SgFunctionRefExp *fref = isSgFunctionRefExp(expr)) {
    if (SgFunctionSymbol *sym = fref->get_symbol()) {
      std::string name = sym->get_name().getString();
      if (!name.empty()) {
        OmpSupport::openMPExpressionVariables().push_back(expr);
        return true;
      }
    }
  }

  OmpSupport::openMPExpressionVariables().push_back(expr);
  return true;
}

SgExpression *parseArraySectionExpression(SgNode *directive, const char *str) {
  beginOpenMPExpressionParse(directive, str);
  SgExpression *result = finishOpenMPExpressionParse(omp_exprparser_parse());
  if (result == NULL) {
    std::cerr << "REX_OMP_AST_INVARIANT[expression-parser-result]: array "
                 "section parse produced no expression\n";
    ROSE_ABORT();
  }
  return result;
}

SgExpression *parseExpression(SgNode *directive, const char *str) {
  beginOpenMPExpressionParse(directive, str);
  return finishOpenMPExpressionParse(omp_exprparser_parse());
}

void omp_exprparser_require_clean_state() {
  requireIdleOpenMPExpressionParser("session teardown");
  if (!omp_exprparser_context_variable_symbols.empty() ||
      !omp_exprparser_context_name_expressions.empty()) {
    std::cerr << "REX_OMP_AST_INVARIANT[expression-parser-lifecycle]: "
                 "OpenMP conversion session ended with borrowed parser "
                 "context\n";
    ROSE_ABORT();
  }
}
