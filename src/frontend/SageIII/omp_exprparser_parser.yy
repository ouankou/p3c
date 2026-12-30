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
#include "argumentConversions.h"
#include "builtInOperators.h"
#include "directiveNames.h"
#include "directiveOperators.h"
#include "ompAstConstruction.h"
#include "sage3basic.h" // Sage Interface and Builders
#include "sageBuilder.h"
#include <algorithm>
#include <assert.h>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <set>
#include <stdio.h>
#include <utility>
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
  static std::set<std::string> omp_exprparser_context_name_expressions;

  // We now follow the OpenMP 4.0 standard's C-style array section syntax:
  // [lower-bound:length] or just [length] the latest variable symbol being
  // parsed, used to help parsing the array dimensions associated with array
  // symbol such as a[0:n][0:m]
  static SgVariableSymbol *array_symbol;
  static SgExpression *lower_exp = NULL;
  static SgExpression *length_exp = NULL;
  // check if the parsed a[][] is an array element access a[i][j] or array
  // section a[lower:length][lower:length]
  //
  static bool arraySection = true;
  // Grammar entry-state flags.  Successful reductions must restore both before
  // the wrapper releases the non-reentrant parser invocation.
  static bool is_ompparser_variable = false;
  static bool is_ompparser_expression = false;

  static void requireIdleOpenMPExpressionParser(const char *operation) {
    OmpSupport::requireOpenMPConversionSession();
    if (operation == NULL || omp_directive_node != NULL || orig_str != NULL ||
        current_exp != NULL || array_symbol != NULL || lower_exp != NULL ||
        length_exp != NULL || !arraySection || is_ompparser_variable ||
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
    array_symbol = NULL;
    lower_exp = NULL;
    length_exp = NULL;
    arraySection = true;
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

  static SgNullExpression *buildOpenMPSyntacticAbsence() {
    SgNullExpression *absence = SageBuilder::buildNullExpression_nfi(
        SgNullExpression::e_null_expression_syntactic_absence);
    SageInterface::setOneSourcePositionForTransformation(absence);
    requireOpenMPGeneratedExpressionSource(absence,
                                           "array-section omitted operand");
    return absence;
  }

  static SgSubscriptExpression *buildOpenMPArraySectionSubscript(
      SgExpression * lower, SgExpression * length,
      SgExpression *stride = NULL) {
    ROSE_ASSERT(lower != NULL);
    if (length == NULL) {
      length = buildOpenMPSyntacticAbsence();
    }
    if (stride == NULL) {
      stride = buildOpenMPSyntacticAbsence();
    }
    SgSubscriptExpression *subscript =
        SageBuilder::buildSubscriptExpression_nfi(lower, length, stride);
    SageInterface::setOneSourcePositionForTransformation(subscript);
    requireOpenMPGeneratedExpressionSource(subscript,
                                           "array-section subscript");
    return subscript;
  }

  static SgValueExp *buildOpenMPIntegerLiteral(const char *source,
                                               bool hexadecimal_token) {
    if (source == NULL || source[0] == '\0') {
      std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: empty source "
                   "spelling\n";
      ROSE_ABORT();
    }

    const std::string spelling(source);
    auto source_literal = [](SgValueExp *value) {
      ROSE_ASSERT(value != NULL);
      SageInterface::setOneSourcePositionForTransformation(value);
      if (value->get_file_info() == NULL ||
          value->get_startOfConstruct() == NULL ||
          value->get_endOfConstruct() == NULL ||
          value->get_operatorPosition() == NULL ||
          !value->get_file_info()->isTransformation() ||
          !value->get_startOfConstruct()->isTransformation() ||
          !value->get_endOfConstruct()->isTransformation() ||
          !value->get_operatorPosition()->isTransformation()) {
        std::cerr << "REX_OMP_AST_INVARIANT[integer-literal-provenance]: "
                     "expression parser did not construct one exact "
                     "generated source identity\n";
        ROSE_ABORT();
      }
      value->set_literal_spelling_form(SgValueExp::e_literal_source_spelled);
      return value;
    };
    std::size_t numeric_end = hexadecimal_token ? 2 : 0;
    while (
        numeric_end < spelling.size() &&
        (hexadecimal_token
             ? std::isxdigit(static_cast<unsigned char>(spelling[numeric_end]))
             : std::isdigit(
                   static_cast<unsigned char>(spelling[numeric_end])))) {
      ++numeric_end;
    }
    const std::string numeric_spelling = spelling.substr(0, numeric_end);
    std::string suffix = spelling.substr(numeric_end);
    bool suffix_unsigned = false;
    unsigned suffix_long_count = 0;
    for (char character : suffix) {
      character = static_cast<char>(
          std::tolower(static_cast<unsigned char>(character)));
      if (character == 'u') {
        if (suffix_unsigned) {
          std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: "
                       "duplicate unsigned suffix in '"
                    << spelling << "'\n";
          ROSE_ABORT();
        }
        suffix_unsigned = true;
      } else if (character == 'l') {
        ++suffix_long_count;
      } else {
        std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: invalid "
                     "suffix in '"
                  << spelling << "'\n";
        ROSE_ABORT();
      }
    }
    if (suffix_long_count > 2 || numeric_spelling.empty()) {
      std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: invalid suffix "
                   "or numeric spelling in '"
                << spelling << "'\n";
      ROSE_ABORT();
    }

    errno = 0;
    char *end = NULL;
    const unsigned long long value =
        std::strtoull(numeric_spelling.c_str(), &end, 0);
    if (errno == ERANGE || end == numeric_spelling.c_str() || end == NULL ||
        *end != '\0') {
      std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: invalid or "
                   "out-of-range C/C++ integer literal '"
                << spelling << "'\n";
      ROSE_ABORT();
    }

    const bool nondecimal =
        hexadecimal_token ||
        (numeric_spelling.size() > 1 && numeric_spelling.front() == '0');
    SgProject *project = SageInterface::getProject(omp_directive_node);
    if (project == NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: no exact target "
                   "ABI for '"
                << spelling << "'\n";
      ROSE_ABORT();
    }
    enum class Candidate {
      Int,
      UnsignedInt,
      Long,
      UnsignedLong,
      LongLong,
      UnsignedLongLong
    };
    std::vector<Candidate> candidates;
    if (suffix_unsigned) {
      if (suffix_long_count == 0)
        candidates = {Candidate::UnsignedInt, Candidate::UnsignedLong,
                      Candidate::UnsignedLongLong};
      else if (suffix_long_count == 1)
        candidates = {Candidate::UnsignedLong, Candidate::UnsignedLongLong};
      else
        candidates = {Candidate::UnsignedLongLong};
    } else if (suffix_long_count == 0) {
      candidates = nondecimal
                       ? std::vector<Candidate>{Candidate::Int,
                                                Candidate::UnsignedInt,
                                                Candidate::Long,
                                                Candidate::UnsignedLong,
                                                Candidate::LongLong,
                                                Candidate::UnsignedLongLong}
                       : std::vector<Candidate>{Candidate::Int, Candidate::Long,
                                                Candidate::LongLong};
    } else if (suffix_long_count == 1) {
      candidates =
          nondecimal
              ? std::vector<Candidate>{Candidate::Long, Candidate::UnsignedLong,
                                       Candidate::LongLong,
                                       Candidate::UnsignedLongLong}
              : std::vector<Candidate>{Candidate::Long, Candidate::LongLong};
    } else {
      candidates = nondecimal
                       ? std::vector<Candidate>{Candidate::LongLong,
                                                Candidate::UnsignedLongLong}
                       : std::vector<Candidate>{Candidate::LongLong};
    }

    const unsigned long_width = project->get_mode_32_bit() ? 32 : 64;
    auto fits_unsigned = [value](unsigned width) {
      return width == 64 ||
             value <= ((static_cast<unsigned long long>(1) << width) - 1);
    };
    auto fits_signed = [value](unsigned width) {
      return value <=
             (width == 64
                  ? static_cast<unsigned long long>(LLONG_MAX)
                  : (static_cast<unsigned long long>(1) << (width - 1)) - 1);
    };
    for (Candidate candidate : candidates) {
      switch (candidate) {
      case Candidate::Int:
        if (fits_signed(32))
          return source_literal(
              SageBuilder::buildIntVal_nfi(static_cast<int>(value), spelling));
        break;
      case Candidate::UnsignedInt:
        if (fits_unsigned(32))
          return source_literal(SageBuilder::buildUnsignedIntVal_nfi(
              static_cast<unsigned int>(value), spelling));
        break;
      case Candidate::Long:
        if (fits_signed(long_width))
          return source_literal(SageBuilder::buildLongIntVal_nfi(
              static_cast<long>(value), spelling));
        break;
      case Candidate::UnsignedLong:
        if (fits_unsigned(long_width))
          return source_literal(SageBuilder::buildUnsignedLongVal_nfi(
              static_cast<unsigned long>(value), spelling));
        break;
      case Candidate::LongLong:
        if (fits_signed(64))
          return source_literal(SageBuilder::buildLongLongIntVal_nfi(
              static_cast<long long>(value), spelling));
        break;
      case Candidate::UnsignedLongLong:
        return source_literal(
            SageBuilder::buildUnsignedLongLongIntVal_nfi(value, spelling));
      }
    }

    std::cerr << "REX_OMP_AST_INVARIANT[integer-literal]: literal does not "
                 "fit any exact target candidate type: '"
              << spelling << "'\n";
    ROSE_ABORT();
  }

  static bool isKnownVariableSymbolType(SgVariableSymbol * symbol);
  static SgExpression *buildOpenMPIdentifierExpression(
      const std::string &name);

  void omp_exprparser_clear_context_variable_symbols() {
    requireIdleOpenMPExpressionParser("context clear");
    omp_exprparser_context_variable_symbols.clear();
    omp_exprparser_context_name_expressions.clear();
  }

  // The type of the value that an expression of the type refers to
  static SgType *stripOpenMPCxxValueType(SgType * type) {
    return type != NULL
               ? Rose::AST::unspelledType(Rose::AST::referencedType(type))
               : NULL;
  }

  // The pointer type of a pointer, or of an array or a function that is used as
  // one.  Null for other types.
  static SgPointerType *decayedOpenMPCxxPointerType(SgType * type) {
    type = stripOpenMPCxxValueType(type);
    if (SgArrayType *array = isSgArrayType(type)) {
      return SageBuilder::buildPointerType(array->get_base_type());
    }
    if (isSgFunctionType(type) != NULL) {
      return SageBuilder::buildPointerType(type);
    }
    return isSgPointerType(type);
  }

  static SgType *deriveOpenMPElementType(SgType * base_type) {
    base_type = stripOpenMPCxxValueType(base_type);

    SgType *result_type = NULL;
    if (SgPointerType *pointer = decayedOpenMPCxxPointerType(base_type)) {
      result_type = pointer->get_base_type();
    } else {
      std::cerr << "REX_OMP_AST_INVARIANT[array-section-base]: expected a "
                   "pointer or array type, got "
                << base_type->class_name() << "\n";
      ROSE_ABORT();
    }

    if (result_type == NULL || isSgTypeUnknown(result_type) != NULL ||
        isSgTypeDefault(result_type) != NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[array-section-result-type]: "
                   "pointer or array base has no exact element type\n";
      ROSE_ABORT();
    }
    return result_type;
  }

  static SgType *requireOpenMPSageExpressionType(SgExpression * expression,
                                                 const char *operation) {
    SgType *type = expression != NULL ? expression->get_type() : NULL;
    if (operation == NULL || type == NULL ||
        isSgTypeUnknown(type) != NULL || isSgTypeDefault(type) != NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: "
                << (operation != NULL ? operation : "<null>")
                << " has no exact Sage operand type\n";
      ROSE_ABORT();
    }
    return type;
  }

  static SgType *deriveOpenMPArraySectionResultType(SgExpression * base) {
    return deriveOpenMPElementType(
        requireOpenMPSageExpressionType(base, "C/C++ array section"));
  }

  // The type of the operand of a built-in operator
  static SgType *requireOpenMPSageOperandType(BuiltInOperator operation,
                                              SgExpression * operand,
                                              const char *role) {
    requireOpenMPSageExpressionType(operand, role);
    return builtInOperandTypes(operation, {operand}, omp_directive_node)
        .front();
  }

  // The types of the operands of a built-in operator
  static SgTypePtrList requireOpenMPSageOperandTypes(
      BuiltInOperator operation, SgExpression * lhs, SgExpression * rhs) {
    requireOpenMPSageExpressionType(lhs, "C/C++ left operand");
    requireOpenMPSageExpressionType(rhs, "C/C++ right operand");
    return builtInOperandTypes(operation, {lhs, rhs}, omp_directive_node);
  }

  static SgType *deriveOpenMPCxxAssignmentResultType(SgExpression * lhs,
                                                     SgExpression * rhs) {
    SgType *lhs_type =
        requireOpenMPSageExpressionType(lhs, "C/C++ assignment left operand");
    requireOpenMPSageExpressionType(rhs, "C/C++ assignment right operand");
    return lhs_type;
  }

  static SgType *deriveOpenMPCxxCompoundAssignmentResultType(
      BuiltInOperator operation, SgExpression * lhs, SgExpression * rhs) {
    SgType *type =
        requireOpenMPSageOperandTypes(operation, lhs, rhs).front();
    if (SageInterface::is_Cxx_language() &&
        isSgClassType(stripOpenMPCxxValueType(type)) != NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C++ "
                   "compound assignment has a non-scalar left operand\n";
      ROSE_ABORT();
    }
    return type;
  }

  static bool isOpenMPCxxIntegerType(SgType * type) {
    type = stripOpenMPCxxValueType(type);
    return type != NULL &&
           (type->isIntegerType() || isSgEnumType(type) != NULL);
  }

  static bool isOpenMPCxxArithmeticType(SgType * type) {
    type = stripOpenMPCxxValueType(type);
    return type != NULL &&
           (type->isIntegerType() || type->isFloatType() ||
            isSgEnumType(type) != NULL);
  }

  static bool isOpenMPCxxNullPointerType(SgType * type) {
    return isSgTypeNullptr(stripOpenMPCxxValueType(type)) != NULL;
  }

  static bool isOpenMPCxxScalarType(SgType * type) {
    return isOpenMPCxxArithmeticType(type) ||
           isOpenMPCxxNullPointerType(type) ||
           decayedOpenMPCxxPointerType(type) != NULL;
  }

  static bool isOpenMPCxxCondition(SgType * type) {
    return isOpenMPCxxScalarType(type) ||
           SageInterface::convertsToCondition(type);
  }

  static SgType *deriveOpenMPCxxIntegerBinaryResultType(
      SgExpression * lhs, SgExpression * rhs, bool shift) {
    const SgTypePtrList types =
        requireOpenMPSageOperandTypes(BuiltInOperator::integer, lhs, rhs);
    SgType *lhs_type = types.front();
    SgType *rhs_type = types.back();
    if (!isOpenMPCxxIntegerType(lhs_type) ||
        !isOpenMPCxxIntegerType(rhs_type)) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                   "integer operation has a non-integer operand\n";
      ROSE_ABORT();
    }
    if (shift) {
      return SageInterface::usualArithmeticConversionType(
          lhs_type, SageBuilder::buildIntType(), omp_directive_node);
    }
    return SageInterface::usualArithmeticConversionType(
        lhs_type, rhs_type, omp_directive_node);
  }

  static SgType *deriveOpenMPCxxLogicalBinaryResultType(
      SgExpression * lhs, SgExpression * rhs) {
    SgType *lhs_type =
        requireOpenMPSageExpressionType(lhs, "C/C++ logical left operand");
    SgType *rhs_type =
        requireOpenMPSageExpressionType(rhs, "C/C++ logical right operand");
    if (!isOpenMPCxxCondition(lhs_type) || !isOpenMPCxxCondition(rhs_type)) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                   "logical operation has a non-scalar operand\n";
      ROSE_ABORT();
    }
    return SageInterface::is_C_language()
               ? static_cast<SgType *>(SageBuilder::buildIntType())
               : static_cast<SgType *>(SageBuilder::buildBoolType());
  }

  enum class OpenMPCxxUnary {
    step, // ++ or --
    plus,
    minus,
    logical_not,
    bit_complement
  };

  static SgType *deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary operation,
                                                SgExpression * operand) {
    const char *role = "C/C++ unary operand";
    SgType *operand_type = requireOpenMPSageExpressionType(operand, role);
    switch (operation) {
    case OpenMPCxxUnary::step:
      operand_type =
          requireOpenMPSageOperandType(BuiltInOperator::step, operand, role);
      if (!isOpenMPCxxArithmeticType(operand_type) &&
          isSgPointerType(stripOpenMPCxxValueType(operand_type)) == NULL) {
        std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                     "increment/decrement has a non-scalar operand\n";
        ROSE_ABORT();
      }
      return operand_type;
    case OpenMPCxxUnary::plus:
      operand_type = requireOpenMPSageOperandType(
          BuiltInOperator::plus, operand, role);
      if (SageInterface::is_Cxx_language()) {
        if (SgPointerType *pointer = decayedOpenMPCxxPointerType(operand_type))
          return pointer;
      }
      [[fallthrough]];
    case OpenMPCxxUnary::minus:
      operand_type = requireOpenMPSageOperandType(
          BuiltInOperator::minus, operand, role);
      if (!isOpenMPCxxArithmeticType(operand_type)) {
        std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                     "unary arithmetic has a non-arithmetic operand\n";
        ROSE_ABORT();
      }
      return SageInterface::usualArithmeticConversionType(
          operand_type, SageBuilder::buildIntType(), omp_directive_node);
    case OpenMPCxxUnary::logical_not:
      if (!isOpenMPCxxCondition(operand_type)) {
        std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                     "logical not has a non-scalar operand\n";
        ROSE_ABORT();
      }
      return SageInterface::is_C_language()
                 ? static_cast<SgType *>(SageBuilder::buildIntType())
                 : static_cast<SgType *>(SageBuilder::buildBoolType());
    case OpenMPCxxUnary::bit_complement:
      operand_type = requireOpenMPSageOperandType(
          BuiltInOperator::complement, operand, role);
      if (!isOpenMPCxxIntegerType(operand_type)) {
        std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                     "bit complement has a non-integer operand\n";
        ROSE_ABORT();
      }
      return SageInterface::usualArithmeticConversionType(
          operand_type, SageBuilder::buildIntType(), omp_directive_node);
    }
    ROSE_ABORT();
  }

  // "&Class::member" points to a member of any object, unless it is static.
  // Null if the operand is something else.
  static SgType *deriveOpenMPCxxMemberPointerType(SgExpression * operand) {
    SgDeclarationStatement *member = NULL;
    if (SgVarRefExp *variable = isSgVarRefExp(operand)) {
      member = variable->get_symbol()->get_declaration()->get_declaration();
    } else if (SgMemberFunctionRefExp *function =
                   isSgMemberFunctionRefExp(operand)) {
      member = function->get_symbol()->get_declaration();
    }
    if (member == NULL || member->get_declarationModifier()
                              .get_storageModifier()
                              .isStatic()) {
      return NULL;
    }
    SgClassDefinition *definition = isSgClassDefinition(member->get_scope());
    return definition != NULL
               ? SageBuilder::buildPointerMemberType(
                     operand->get_type(),
                     definition->get_declaration()->get_type())
               : NULL;
  }

  static SgType *deriveOpenMPCxxAddressType(SgExpression * operand) {
    SgType *type =
        requireOpenMPSageExpressionType(operand, "C/C++ address operand");
    // A static member function is an ordinary function.
    if (SgMemberFunctionType *function = isSgMemberFunctionType(type)) {
      type = SageBuilder::buildFunctionType(function);
    }
    return SageBuilder::buildAddressOfResultType(type);
  }

  // The common type of two pointers, or of a pointer and a null pointer
  // constant.  Null if there is none.
  static SgType *deriveOpenMPCxxCommonPointerType(SgType * lhs, SgType * rhs) {
    SgPointerType *left = decayedOpenMPCxxPointerType(lhs);
    SgPointerType *right = decayedOpenMPCxxPointerType(rhs);
    if (left == NULL || right == NULL) {
      SgType *other = left == NULL ? lhs : rhs;
      SgPointerType *pointer = left == NULL ? right : left;
      return isOpenMPCxxIntegerType(other) || isOpenMPCxxNullPointerType(other)
                 ? pointer
                 : NULL;
    }
    return compositePointerType(left, right, omp_directive_node);
  }

  // An operand that needs a conversion function becomes a call of it.
  static SgType *deriveOpenMPCxxConditionalResultType(
      SgExpression * condition, SgExpression * &true_expression,
      SgExpression * &false_expression) {
    SgType *condition_type = requireOpenMPSageExpressionType(
        condition, "C/C++ conditional condition");
    if (!isOpenMPCxxCondition(condition_type)) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                   "conditional has a non-scalar condition\n";
      ROSE_ABORT();
    }
    SgType *true_type = requireOpenMPSageExpressionType(
        true_expression, "C/C++ conditional true operand");
    SgType *false_type = requireOpenMPSageExpressionType(
        false_expression, "C/C++ conditional false operand");
    const bool is_cxx = SageInterface::is_Cxx_language();
    const bool has_object =
        isSgClassType(stripOpenMPCxxValueType(true_type)) != NULL ||
        isSgClassType(stripOpenMPCxxValueType(false_type)) != NULL;
    // In C, and as arguments of a built-in operator function, the operands
    // aren't objects any more, and arrays and functions become pointers.
    bool are_values = !is_cxx;
    if (is_cxx && has_object &&
        !SageInterface::differOnlyInQualifiers(
            stripOpenMPCxxValueType(true_type),
            stripOpenMPCxxValueType(false_type))) {
      const SgTypePtrList types = convertConditionalOperands(
          true_expression, false_expression, omp_directive_node);
      if (types.size() > 1) {
        std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C++ "
                     "conditional has operands that convert to each other\n";
        ROSE_ABORT();
      }
      if (!types.empty()) {
        return types.front();
      }
      const SgTypePtrList operand_types = requireOpenMPSageOperandTypes(
          BuiltInOperator::conditional, true_expression, false_expression);
      true_type = stripOpenMPCxxValueType(operand_types.front());
      false_type = stripOpenMPCxxValueType(operand_types.back());
      are_values = true;
    }
    const bool arithmetic = isOpenMPCxxArithmeticType(true_type) &&
                            isOpenMPCxxArithmeticType(false_type);
    if (are_values) {
      for (SgType **type : {&true_type, &false_type}) {
        if (SgPointerType *pointer = decayedOpenMPCxxPointerType(*type)) {
          *type = pointer;
        }
      }
    }
    SgType *value_type = stripOpenMPCxxValueType(true_type);
    // C++ doesn't promote operands of the same type.
    if ((!arithmetic || is_cxx) &&
        SageInterface::differOnlyInQualifiers(
            value_type, stripOpenMPCxxValueType(false_type))) {
      // Two objects make the one with more qualifiers, if neither lacks any of
      // the other's. A scalar value has none, and an array becomes a pointer.
      const TypeQualifiers qualifiers =
          TypeQualifiers::of(Rose::AST::referencedType(true_type));
      const TypeQualifiers others =
          TypeQualifiers::of(Rose::AST::referencedType(false_type));
      const bool is_object =
          !are_values && (isSgClassType(value_type) != NULL ||
                          (true_expression->isLValue() &&
                           false_expression->isLValue() &&
                           (qualifiers.includes(others) ||
                            others.includes(qualifiers))));
      if (is_object || isSgArrayType(value_type) == NULL) {
        return SageInterface::addQualifiers(
            value_type, is_object && (qualifiers.is_const || others.is_const),
            is_object && (qualifiers.is_volatile || others.is_volatile));
      }
    }
    if (arithmetic) {
      return SageInterface::usualArithmeticConversionType(
          true_type, false_type, omp_directive_node);
    }
    SgType *pointer_type =
        deriveOpenMPCxxCommonPointerType(true_type, false_type);
    if (pointer_type == NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                   "conditional has operands without a common type\n";
      ROSE_ABORT();
    }
    return pointer_type;
  }

  static SgType *deriveOpenMPCxxDereferenceResultType(
      SgExpression * operand) {
    SgPointerType *pointer =
        decayedOpenMPCxxPointerType(requireOpenMPSageOperandType(
            BuiltInOperator::dereference, operand,
            "C/C++ dereference operand"));
    SgType *result_type =
        pointer != NULL ? pointer->get_base_type() : NULL;
    if (result_type == NULL || isSgTypeUnknown(result_type) != NULL ||
        isSgTypeDefault(result_type) != NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                   "dereference operand is not one exact pointer type\n";
      ROSE_ABORT();
    }
    return result_type;
  }

  // "n[a]" becomes "a[n]", as in the rest of the program.
  static SgType *deriveOpenMPCxxSubscriptResultType(SgExpression * &base,
                                                    SgExpression * &index) {
    const SgTypePtrList types =
        requireOpenMPSageOperandTypes(BuiltInOperator::subscript, base, index);
    if (!isOpenMPCxxIntegerType(types.front())) {
      return deriveOpenMPElementType(types.front());
    }
    std::swap(base, index);
    return deriveOpenMPElementType(types.back());
  }

  static SgType *deriveOpenMPCxxStringLiteralType(
      const std::string & literal_value) {
    if (literal_value.size() >=
            static_cast<std::size_t>(std::numeric_limits<int>::max())) {
      std::cerr << "REX_OMP_AST_INVARIANT[string-literal-type]: C/C++ "
                   "ordinary literal has no representable exact array bound\n";
      ROSE_ABORT();
    }
    SgType *element_type = SageBuilder::buildCharType();
    if (SageInterface::is_Cxx_language()) {
      element_type = SageBuilder::buildConstType(element_type);
    }
    SgIntVal *bound = SageBuilder::buildIntVal_nfi(
        static_cast<int>(literal_value.size() + 1),
        std::to_string(literal_value.size() + 1));
    SageBuilder::initializeSemanticExpressionSourceProvenance(bound);
    SgArrayType *literal_type =
        SageBuilder::buildArrayType(element_type, bound);
    if (literal_type == NULL || literal_type->get_base_type() != element_type ||
        literal_type->get_index() != bound || bound->get_parent() != literal_type) {
      std::cerr << "REX_OMP_AST_INVARIANT[string-literal-type]: C/C++ "
                   "ordinary literal did not retain one exact array type\n";
      ROSE_ABORT();
    }
    return literal_type;
  }

  enum class OpenMPCxxArithmetic { add, subtract, multiply, divide };

  static SgType *deriveOpenMPCxxArithmeticResultType(
      OpenMPCxxArithmetic operation, SgExpression * lhs, SgExpression * rhs) {
    const SgTypePtrList types = requireOpenMPSageOperandTypes(
        operation == OpenMPCxxArithmetic::add ? BuiltInOperator::add
        : operation == OpenMPCxxArithmetic::subtract
            ? BuiltInOperator::subtract
            : BuiltInOperator::multiply_or_divide,
        lhs, rhs);
    SgType *lhs_type = types.front();
    SgType *rhs_type = types.back();
    SgPointerType *lhs_pointer = decayedOpenMPCxxPointerType(lhs_type);
    SgPointerType *rhs_pointer = decayedOpenMPCxxPointerType(rhs_type);
    if (operation == OpenMPCxxArithmetic::add) {
      if (lhs_pointer != NULL && isOpenMPCxxIntegerType(rhs_type)) {
        return lhs_pointer;
      }
      if (rhs_pointer != NULL && isOpenMPCxxIntegerType(lhs_type)) {
        return rhs_pointer;
      }
    }
    if (operation == OpenMPCxxArithmetic::subtract) {
      if (lhs_pointer != NULL && isOpenMPCxxIntegerType(rhs_type)) {
        return lhs_pointer;
      }
      if (lhs_pointer != NULL && rhs_pointer != NULL) {
        return pointerDifferenceType(omp_directive_node);
      }
    }
    return SageInterface::usualArithmeticConversionType(
        lhs_type, rhs_type, omp_directive_node);
  }

  // The operation is an order or an equality.
  static SgType *deriveOpenMPCxxComparisonResultType(
      BuiltInOperator operation, SgExpression * lhs, SgExpression * rhs) {
    const SgTypePtrList types =
        requireOpenMPSageOperandTypes(operation, lhs, rhs);
    SgType *lhs_type = types.front();
    SgType *rhs_type = types.back();
    // Scoped enumerations are only compared with their own type.
    const bool same_types = SageInterface::isEquivalentType(
        stripOpenMPCxxValueType(lhs_type), stripOpenMPCxxValueType(rhs_type));
    const bool arithmetic_operands =
        isOpenMPCxxArithmeticType(lhs_type) &&
        isOpenMPCxxArithmeticType(rhs_type);
    // A pointer is compared with a pointer or with a null pointer constant.
    if (!same_types &&
        !(isOpenMPCxxScalarType(lhs_type) && isOpenMPCxxScalarType(rhs_type))) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: "
                   "C/C++ OpenMP comparison does not have two compatible "
                   "exact Sage operand types\n";
      ROSE_ABORT();
    }
    if (arithmetic_operands && !same_types) {
      (void)SageInterface::usualArithmeticConversionType(
          lhs_type, rhs_type, omp_directive_node);
    }
    return SageInterface::is_C_language()
               ? static_cast<SgType *>(SageBuilder::buildIntType())
               : static_cast<SgType *>(SageBuilder::buildBoolType());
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

  void omp_exprparser_add_context_name_expression(const std::string &name) {
    requireIdleOpenMPExpressionParser("context-name installation");
    if (name.empty()) {
      std::cerr << "REX_OMP_AST_INVARIANT[context-name]: empty "
                   "directive-local name\n";
      ROSE_ABORT();
    }
    omp_exprparser_context_name_expressions.insert(name);
  }

  static SgExpression *buildOpenMPMemberReference(
      SgExpression * base, const std::string &name, bool through_pointer) {
    ROSE_ASSERT(base != NULL);
    if (name.empty()) {
      std::cerr
          << "REX_OMP_AST_INVARIANT[member-reference]: empty member name\n";
      ROSE_ABORT();
    }

    SgType *owner_type = stripOpenMPCxxValueType(base->get_type());
    if (through_pointer) {
      SgPointerType *pointer_type = decayedOpenMPCxxPointerType(owner_type);
      if (pointer_type == NULL) {
        std::cerr << "REX_OMP_AST_INVARIANT[member-reference]: '" << name
                  << "' uses -> with a non-pointer base\n";
        ROSE_ABORT();
      }
      owner_type = stripOpenMPCxxValueType(pointer_type->get_base_type());
    }

    SgClassType *class_type = isSgClassType(owner_type);
    SgClassDeclaration *class_decl =
        class_type != NULL ? isSgClassDeclaration(class_type->get_declaration())
                           : NULL;
    if (class_decl != NULL && class_decl->get_definingDeclaration() != NULL) {
      class_decl = isSgClassDeclaration(class_decl->get_definingDeclaration());
    }
    SgClassDefinition *class_def =
        class_decl != NULL ? class_decl->get_definition() : NULL;
    if (class_def == NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[member-reference]: exact base for '"
                << name << "' has no class definition\n";
      ROSE_ABORT();
    }
    return DirectiveNames(omp_directive_node).buildMember(class_def, name);
  }

  // The object is the base of ".", or what the base of "->" points to.
  static SgType *deriveOpenMPCxxMemberResultType(SgType * object_type,
                                                 SgExpression * member) {
    SgType *member_type = member != NULL ? member->get_type() : NULL;
    if (member_type == NULL || isSgTypeUnknown(member_type) != NULL ||
        isSgTypeDefault(member_type) != NULL ||
        (isSgVarRefExp(member) == NULL &&
         isSgMemberFunctionRefExp(member) == NULL &&
         isSgTemplateMemberFunctionRefExp(member) == NULL)) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                   "OpenMP member access has no exact typed member\n";
      ROSE_ABORT();
    }
    SgVarRefExp *variable = isSgVarRefExp(member);
    if (variable == NULL || SageInterface::isReferenceType(member_type)) {
      return member_type;
    }
    const SgStorageModifier &storage = variable->get_symbol()
                                           ->get_declaration()
                                           ->get_declaration()
                                           ->get_declarationModifier()
                                           .get_storageModifier();
    if (storage.isStatic()) {
      return member_type;
    }
    object_type = Rose::AST::referencedType(object_type);
    return SageInterface::addQualifiers(
        member_type,
        SageInterface::isConstType(object_type) && !storage.isMutable(),
        SageInterface::isVolatileType(object_type));
  }

  static SgExpression *buildPostfixParenExpression(SgExpression * base,
                                                   SgExprListExp * args) {
    if (base == NULL || args == NULL) {
      return NULL;
    }

    arraySection = false;
    if (isSgClassType(stripOpenMPCxxValueType(base->get_type())) != NULL) {
      return DirectiveOperators(DirectiveNames(omp_directive_node))
          .buildCall(base, args);
    }
    SgType *function_type = stripOpenMPCxxValueType(base->get_type());
    if (SgPointerType *pointer = isSgPointerType(function_type)) {
      function_type = stripOpenMPCxxValueType(pointer->get_base_type());
    }
    SgFunctionType *function = isSgFunctionType(function_type);
    SgType *result_type =
        function != NULL ? function->get_return_type() : NULL;
    if (result_type == NULL || isSgTypeUnknown(result_type) != NULL ||
        isSgTypeDefault(result_type) != NULL) {
      std::cerr << "REX_OMP_AST_INVARIANT[sage-expression-type]: C/C++ "
                   "OpenMP call target has no exact Sage function result "
                   "type\n";
      ROSE_ABORT();
    }
    return SageBuilder::buildFunctionCallExp(base, result_type, args);
  }

  // The call of the function that a class or an enumeration defines for an
  // operator.  Null if the operator has its built-in meaning.
  static SgExpression *buildOpenMPOperatorCall(
      DirectiveOperators::Surface surface, SgExpression * left,
      SgExpression *right = NULL) {
    return DirectiveOperators(DirectiveNames(omp_directive_node))
        .build(surface, left, right);
  }

  // add ompparser var
  static bool addOmpVariableExpr(SgExpression *);

  static bool isKnownVariableSymbolType(SgVariableSymbol * symbol) {
    if (symbol == NULL) {
      return false;
    }
    SgType *type = stripOpenMPCxxValueType(symbol->get_type());
    return type != NULL && isSgTypeUnknown(type) == NULL;
  }

  static SgExpression *buildOpenMPIdentifierExpression(
      const std::string &name) {
    const DirectiveNames names(omp_directive_node);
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

    std::vector<std::string> components;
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
      components.push_back(name.substr(begin, end - begin));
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
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_assign, $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxAssignmentResultType($1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr RIGHT_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_right_shift_assign,
      $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildRshiftAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::integer_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr LEFT_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_left_shift_assign,
      $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildLshiftAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::integer_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr ADD_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_plus_assign, $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildPlusAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::add_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr SUB_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_minus_assign, $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildMinusAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::add_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr MUL_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_multiply_assign,
      $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildMultAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::multiply_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr DIV_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_divide_assign, $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildDivAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::multiply_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr MOD_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_remainder_assign,
      $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildModAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::integer_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr AND_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_and_assign, $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildAndAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::integer_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr XOR_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_xor_assign, $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildXorAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::integer_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| unary_expr OR_ASSIGN2 assignment_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_or_assign, $1.node, (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildIorAssignOp(
        $1.node, (SgExpression *)($3),
        deriveOpenMPCxxCompoundAssignmentResultType(
            BuiltInOperator::integer_assign, $1.node, (SgExpression *)($3)));
  }
  $$ = current_exp;
};

conditional_expr : logical_or_expr '?' assignment_expr ':' assignment_expr {
  SgExpression *condition = (SgExpression *)($1);
  SgExpression *true_expression = (SgExpression *)($3);
  SgExpression *false_expression = (SgExpression *)($5);
  SgType *type = deriveOpenMPCxxConditionalResultType(
      condition, true_expression, false_expression);
  current_exp = SageBuilder::buildConditionalExp(condition, true_expression,
                                                 false_expression, type);
  $$ = current_exp;
};

logical_or_expr : logical_and_expr | logical_or_expr LOGOR logical_and_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_logical_or,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildOrOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxLogicalBinaryResultType((SgExpression *)($1),
                                               (SgExpression *)($3)));
  }
  $$ = current_exp;
};

logical_and_expr : inclusive_or_expr |
                   logical_and_expr LOGAND inclusive_or_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_logical_and,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildAndOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxLogicalBinaryResultType((SgExpression *)($1),
                                               (SgExpression *)($3)));
  }
  $$ = current_exp;
};

inclusive_or_expr : exclusive_or_expr |
                    inclusive_or_expr '|' exclusive_or_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_or,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildBitOrOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxIntegerBinaryResultType(
            (SgExpression *)($1), (SgExpression *)($3), false));
  }
  $$ = current_exp;
};

exclusive_or_expr : and_expr | exclusive_or_expr '^' and_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_xor,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildBitXorOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxIntegerBinaryResultType(
            (SgExpression *)($1), (SgExpression *)($3), false));
  }
  $$ = current_exp;
};

and_expr : equality_expr | and_expr '&' equality_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_and,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildBitAndOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxIntegerBinaryResultType(
            (SgExpression *)($1), (SgExpression *)($3), false));
  }
  $$ = current_exp;
};

equality_expr : relational_expr | equality_expr EQ_OP2 relational_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_equal,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildEqualityOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxComparisonResultType(
            BuiltInOperator::equality, (SgExpression *)($1),
            (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| equality_expr NE_OP2 relational_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_not_equal,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildNotEqualOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxComparisonResultType(
            BuiltInOperator::equality, (SgExpression *)($1),
            (SgExpression *)($3)));
  }
  $$ = current_exp;
};

relational_expr : shift_expr | relational_expr '<' shift_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_less,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildLessThanOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxComparisonResultType(
            BuiltInOperator::order, (SgExpression *)($1),
            (SgExpression *)($3)));
  }
  $$ = current_exp;
  // std::cout<<"debug:
  // buildLessThanOp():\n"<<current_exp->unparseToString()<<std::endl;
}
| relational_expr '>' shift_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_greater,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildGreaterThanOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxComparisonResultType(
            BuiltInOperator::order, (SgExpression *)($1),
            (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| relational_expr LE_OP2 shift_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_less_equal,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildLessOrEqualOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxComparisonResultType(
            BuiltInOperator::order, (SgExpression *)($1),
            (SgExpression *)($3)));
  }
  $$ = current_exp;
}
| relational_expr GE_OP2 shift_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_greater_equal,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildGreaterOrEqualOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxComparisonResultType(
            BuiltInOperator::order, (SgExpression *)($1),
            (SgExpression *)($3)));
  }
  $$ = current_exp;
};

shift_expr : additive_expr | shift_expr SHRIGHT additive_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_right_shift,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildRshiftOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxIntegerBinaryResultType(
            (SgExpression *)($1), (SgExpression *)($3), true));
  }
  $$ = current_exp;
}
| shift_expr SHLEFT additive_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_left_shift,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildLshiftOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxIntegerBinaryResultType(
            (SgExpression *)($1), (SgExpression *)($3), true));
  }
  $$ = current_exp;
};

additive_expr : multiplicative_expr | additive_expr '+' multiplicative_expr {
  SgExpression *lhs = (SgExpression *)($1);
  SgExpression *rhs = (SgExpression *)($3);
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_plus, lhs, rhs);
  if (current_exp == NULL) {
    current_exp =
        SageBuilder::buildAddOp(lhs, rhs,
                                deriveOpenMPCxxArithmeticResultType(
                                    OpenMPCxxArithmetic::add, lhs, rhs));
  }
  $$ = current_exp;
}
| additive_expr '-' multiplicative_expr {
  SgExpression *lhs = (SgExpression *)($1);
  SgExpression *rhs = (SgExpression *)($3);
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_minus, lhs, rhs);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildSubtractOp(
        lhs, rhs,
        deriveOpenMPCxxArithmeticResultType(
            OpenMPCxxArithmetic::subtract, lhs, rhs));
  }
  $$ = current_exp;
};

multiplicative_expr : cast_expr | multiplicative_expr '*' cast_expr {
  SgExpression *lhs = (SgExpression *)($1);
  SgExpression *rhs = (SgExpression *)($3);
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_multiply, lhs, rhs);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildMultiplyOp(
        lhs, rhs,
        deriveOpenMPCxxArithmeticResultType(
            OpenMPCxxArithmetic::multiply, lhs, rhs));
  }
  $$ = current_exp;
}
| multiplicative_expr '/' cast_expr {
  SgExpression *lhs = (SgExpression *)($1);
  SgExpression *rhs = (SgExpression *)($3);
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_divide, lhs, rhs);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildDivideOp(
        lhs, rhs,
        deriveOpenMPCxxArithmeticResultType(
            OpenMPCxxArithmetic::divide, lhs, rhs));
  }
  $$ = current_exp;
}
| multiplicative_expr '%' cast_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_binary_remainder,
      (SgExpression *)($1), (SgExpression *)($3));
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildModOp(
        (SgExpression *)($1), (SgExpression *)($3),
        deriveOpenMPCxxIntegerBinaryResultType(
            (SgExpression *)($1), (SgExpression *)($3), false));
  }
  $$ = current_exp;
};

primary_expr : ICONSTANT {
  SgValueExp *int_val = buildOpenMPIntegerLiteral((const char *)($1), false);
  free(const_cast<char *>($1));
  current_exp = int_val;
  $$ = {current_exp, false};
}
| HEXCONSTANT {
  SgValueExp *int_val = buildOpenMPIntegerLiteral((const char *)($1), true);
  free(const_cast<char *>($1));
  current_exp = int_val;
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
  SgType *literal_type = deriveOpenMPCxxStringLiteralType(value);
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
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_prefix_increment, $2.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildPlusPlusOp(
        $2.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::step, $2.node),
        SgUnaryOp::prefix);
  }
  $$ = {current_exp, false};
}
| '+' unary_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_prefix_plus, $2.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildUnaryAddOp(
        $2.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::plus, $2.node));
  }
  $$ = {current_exp, false};
}
| '-' unary_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_prefix_minus, $2.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildMinusOp(
        $2.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::minus, $2.node));
  }
  $$ = {current_exp, false};
}
| '!' unary_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_logical_not, $2.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildNotOp(
        $2.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::logical_not, $2.node));
  }
  $$ = {current_exp, false};
}
| '~' unary_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_bitwise_not, $2.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildBitComplementOp(
        $2.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::bit_complement,
                                       $2.node));
  }
  $$ = {current_exp, false};
}
| '&' unary_expr {
  // A pointer to a member doesn't call anything.
  SgType *type =
      $2.qualified_id ? deriveOpenMPCxxMemberPointerType($2.node) : NULL;
  current_exp = type == NULL ? buildOpenMPOperatorCall(
                                   SgFunctionCallExp::e_address_of, $2.node)
                             : NULL;
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildAddressOfOp(
        $2.node, type != NULL ? type : deriveOpenMPCxxAddressType($2.node),
        $2.qualified_id ? SgAddressOfOp::e_address_operand_qualified_id
                        : SgAddressOfOp::e_address_operand_object);
  }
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
  current_exp = buildOpenMPOperatorCall(SgFunctionCallExp::e_dereference,
                                        $2.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildPointerDerefExp(
        $2.node, deriveOpenMPCxxDereferenceResultType($2.node));
  }
  $$ = {current_exp, false};
}
| MINUSMINUS unary_expr {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_prefix_decrement, $2.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildMinusMinusOp(
        $2.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::step, $2.node),
        SgUnaryOp::prefix);
  }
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
  arraySection = false;
  current_exp = $1.node;
  $$ = $1;
}
| postfix_expr '(' parenthesized_argument_list_opt ')' {
  current_exp =
      buildPostfixParenExpression($1.node, (SgExprListExp *)($3));
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ']' {
  arraySection = false;
  SgExpression *base = $1.node;
  SgExpression *index = (SgExpression *)($3);
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_subscript_operator_surface, base, index);
  if (current_exp == NULL) {
    SgType *type = deriveOpenMPCxxSubscriptResultType(base, index);
    current_exp = SageBuilder::buildPntrArrRefExp(base, index, type);
  }
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' expression ']' {
  arraySection = true; // array section expression
                       // postfix_expr should be ID_EXPRESSION
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = (SgExpression *)($3);
  length_exp = (SgExpression *)($5);
  assert(lower_exp && length_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' expression ':' expression ']' {
  arraySection = true; // array section expression with explicit stride
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = (SgExpression *)($3);
  length_exp = (SgExpression *)($5);
  SgExpression *stride_exp = (SgExpression *)($7);
  assert(lower_exp && length_exp && stride_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp, stride_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' expression ']' {
  arraySection = true; // array section expression with omitted lower bound
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = buildOpenMPSyntacticAbsence();
  length_exp = (SgExpression *)($4);
  assert(lower_exp && length_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' ']' {
  arraySection =
      true; // array section expression with omitted lower bound and length
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = buildOpenMPSyntacticAbsence();
  length_exp = buildOpenMPSyntacticAbsence();
  assert(lower_exp && length_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' expression ':' expression ']' {
  arraySection = true; // array section expression with omitted lower bound
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = buildOpenMPSyntacticAbsence();
  length_exp = (SgExpression *)($4);
  SgExpression *stride_exp = (SgExpression *)($6);
  assert(lower_exp && length_exp && stride_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp, stride_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '[' ':' ':' expression ']' {
  arraySection = true; // array section expression with omitted lower bound and
                       // length, explicit stride
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = buildOpenMPSyntacticAbsence();
  length_exp = buildOpenMPSyntacticAbsence();
  SgExpression *stride_exp = (SgExpression *)($5);
  assert(lower_exp && length_exp && stride_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp, stride_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' ']' {
  arraySection = true; // array section expression with omitted length
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = (SgExpression *)($3);
  length_exp = buildOpenMPSyntacticAbsence();
  assert(lower_exp && length_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '[' expression ':' ':' expression ']' {
  arraySection =
      true; // array section expression with omitted length and explicit stride
  if (array_symbol == NULL) {
    if (SgVarRefExp *vref = isSgVarRefExp($1.node)) {
      array_symbol = isSgVariableSymbol(vref->get_symbol());
    }
  }
  lower_exp = (SgExpression *)($3);
  length_exp = buildOpenMPSyntacticAbsence();
  SgExpression *stride_exp = (SgExpression *)($6);
  assert(lower_exp && length_exp && stride_exp);
  SgSubscriptExpression *subscript =
      buildOpenMPArraySectionSubscript(lower_exp, length_exp, stride_exp);
  current_exp = SageBuilder::buildPntrArrRefExp(
      $1.node, subscript,
      deriveOpenMPArraySectionResultType($1.node));
  $$ = {current_exp, false};
}
| postfix_expr '.' ID_EXPRESSION {
  SgExpression *base = $1.node;
  SgExpression *member =
      buildOpenMPMemberReference(base, $3.spelling, false);
  free(const_cast<char *>($3.spelling));
  current_exp = SageBuilder::buildDotExp(
      base, member,
      deriveOpenMPCxxMemberResultType(base->get_type(), member));
  $$ = {current_exp, false};
}
| postfix_expr PTR_TO ID_EXPRESSION {
  SgExpression *base =
      DirectiveOperators(DirectiveNames(omp_directive_node))
          .buildArrowBase($1.node);
  SgExpression *member =
      buildOpenMPMemberReference(base, $3.spelling, true);
  free(const_cast<char *>($3.spelling));
  current_exp = SageBuilder::buildArrowExp(
      base, member,
      deriveOpenMPCxxMemberResultType(
          decayedOpenMPCxxPointerType(base->get_type())->get_base_type(),
          member));
  $$ = {current_exp, false};
}
| postfix_expr PLUSPLUS {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_postfix_increment, $1.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildPlusPlusOp(
        $1.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::step, $1.node),
        SgUnaryOp::postfix);
  }
  $$ = {current_exp, false};
}
| postfix_expr MINUSMINUS {
  current_exp = buildOpenMPOperatorCall(
      SgFunctionCallExp::e_postfix_decrement, $1.node);
  if (current_exp == NULL) {
    current_exp = SageBuilder::buildMinusMinusOp(
        $1.node,
        deriveOpenMPCxxUnaryResultType(OpenMPCxxUnary::step, $1.node),
        SgUnaryOp::postfix);
  }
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
    array_symbol = NULL;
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
      array_symbol = sym;
      return true;
    }
  }

  if (SgFunctionRefExp *fref = isSgFunctionRefExp(expr)) {
    if (SgFunctionSymbol *sym = fref->get_symbol()) {
      std::string name = sym->get_name().getString();
      if (!name.empty()) {
        OmpSupport::openMPExpressionVariables().push_back(expr);
        array_symbol = NULL;
        return true;
      }
    }
  }

  OmpSupport::openMPExpressionVariables().push_back(expr);
  array_symbol = NULL;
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
