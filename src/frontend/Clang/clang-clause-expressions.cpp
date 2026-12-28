// Clang parses the expressions of OpenMP clauses.
//
// p3c hides OpenMP directives from Clang. Before the statement of a directive,
// it writes an attribute that has the expressions of the directive's clauses:
//
//   #pragma omp parallel num_threads(count()) if (n > 1)
//   { ... }
//
// Clang reads
//
//   [[p3c_clauses(0, (count()), (n > 1))]] { ... }
//
// and finds names, types, conversions and the captures of lambdas as in any
// other expression. The number is the position of the directive among the
// pragmas. The attribute leaves no trace in Clang's AST.
//
// A directive without a statement, such as `cancel`, gets an empty statement
// for the attribute, which the translation leaves out.

#include "clang-frontend-private.hpp"

#include <clang/Basic/DiagnosticParse.h>
#include <clang/Sema/ParsedAttr.h>
#include <llvm/ADT/STLExtras.h>

namespace {

constexpr const char *kAttributeName = "p3c_clauses";

struct ClauseAttribute : clang::ParsedAttrInfo {
  ClauseAttribute() {
    // Clang takes the largest number for any number of arguments.
    OptArgs = 15;
    static constexpr Spelling spellings[] = {
        {clang::AttributeCommonInfo::AS_CXX11, kAttributeName},
        {clang::AttributeCommonInfo::AS_C23, kAttributeName}};
    Spellings = spellings;
  }

  AttrHandling handleStmtAttribute(clang::Sema &sema, clang::Stmt *statement,
                                   const clang::ParsedAttr &attribute,
                                   clang::Attr *&) const override {
    std::vector<clang::Expr *> expressions;
    for (unsigned index = 1; index < attribute.getNumArgs(); ++index) {
      const clang::ExprResult expression =
          sema.CheckPlaceholderExpr(attribute.getArgAsExpr(index));
      if (expression.isInvalid())
        return AttributeNotApplied;
      expressions.push_back(expression.get()->IgnoreParens());
    }
    const auto *pragma =
        llvm::cast<clang::IntegerLiteral>(attribute.getArgAsExpr(0));
    static_cast<ClangToSageTranslator &>(sema.getASTConsumer())
        .recordClauseExpressions(pragma->getValue().getZExtValue(), statement,
                                 std::move(expressions));
    return AttributeApplied;
  }
};

clang::ParsedAttrInfoRegistry::Add<ClauseAttribute>
    clause_attribute(kAttributeName, "the expressions of OpenMP clauses");

// The name of an executable directive that has no statement
const char *standaloneDirectiveName(OpenMPDirectiveKind kind) {
  switch (kind) {
  case OMPD_barrier:
    return "barrier";
  case OMPD_cancel:
    return "cancel";
  case OMPD_cancellation_point:
    return "cancellation point";
  case OMPD_depobj:
    return "depobj";
  case OMPD_flush:
    return "flush";
  case OMPD_interop:
    return "interop";
  case OMPD_scan:
    return "scan";
  case OMPD_target_enter_data:
    return "target enter data";
  case OMPD_target_exit_data:
    return "target exit data";
  case OMPD_target_update:
    return "target update";
  case OMPD_taskwait:
    return "taskwait";
  case OMPD_taskyield:
    return "taskyield";
  default:
    return nullptr;
  }
}

// The program doesn't have the attribute that p3c writes at this location, so
// Clang must not say that the language doesn't have attributes.
void ignoreAttributeSyntax(clang::Preprocessor &preprocessor,
                           clang::SourceLocation location) {
  const clang::LangOptions &language = preprocessor.getLangOpts();
  const unsigned diagnostic =
      language.CPlusPlus11 ? clang::diag::warn_cxx98_compat_attribute
      : language.CPlusPlus ? clang::diag::warn_ext_cxx11_attributes
      : language.C23       ? clang::diag::warn_pre_c23_compat_attributes
                           : clang::diag::warn_ext_c23_attributes;
  clang::DiagnosticsEngine &diagnostics = preprocessor.getDiagnostics();
  if (diagnostics.isIgnored(diagnostic, location))
    return;
  diagnostics.pushMappings(location);
  diagnostics.setSeverity(diagnostic, clang::diag::Severity::Ignored, location);
  diagnostics.popMappings(location.getLocWithOffset(1));
}

} // namespace

// An `if`, a loop or a label would get the statement behind the directive.
void RoseOpenMPPragmaCallback::requireStatementPosition(
    PragmaIndex pragma) const {
  const char *name = standaloneDirectiveName(pragmas.at(pragma).openmp_kind);
  if (name == nullptr || p_expanded_tokens->empty())
    return;
  const clang::tok::TokenKind previous = p_expanded_tokens->back().kind;
  if (previous == clang::tok::r_paren || previous == clang::tok::colon ||
      previous == clang::tok::kw_else || previous == clang::tok::kw_do)
    p_preprocessor.Diag(pragmas.at(pragma).location,
                        clang::diag::err_omp_immediate_directive)
        << name << 0;
}

std::vector<clang::Token>
RoseOpenMPPragmaCallback::buildClauseAttribute(PragmaIndex pragma,
                                               OpenMPDirective &directive) {
  std::string arguments;
  directive.visitHostFragments([&](ompparser::HostFragment &fragment) {
    if (OmpSupport::isParsedByClang(directive, fragment))
      arguments += ", (" + fragment.spelling + ")";
  });
  std::vector<clang::Token> tokens;
  if (arguments.empty())
    return tokens;
  const bool is_standalone = standaloneDirectiveName(directive.getKind());
  lexPragmaTokens("[[" + std::string(kAttributeName) + "(" +
                      std::to_string(pragma) + arguments + ")]]" +
                      (is_standalone ? ";" : ""),
                  &tokens, pragmas.at(pragma).location);
  // Without the brackets, which would look like an attribute of the source
  p_clause_tokens.insert(p_clause_tokens.end(), tokens.begin() + 2,
                         tokens.end() - (is_standalone ? 3 : 2));
  return tokens;
}

void RoseOpenMPPragmaCallback::enterClauseAttribute(
    std::vector<clang::Token> attribute) {
  if (attribute.empty())
    return;
  auto enter = [&](llvm::ArrayRef<clang::Token> tokens, bool is_attribute) {
    auto stream = std::make_unique<clang::Token[]>(tokens.size());
    llvm::copy(tokens, stream.get());
    p_preprocessor.EnterTokenStream(std::move(stream), tokens.size(),
                                    /*DisableMacroExpansion=*/!is_attribute,
                                    /*IsReinject=*/is_attribute);
  };
  if (attribute.back().is(clang::tok::semi)) {
    ignoreAttributeSyntax(p_preprocessor, attribute.front().getLocation());
    enter(attribute, true);
    return;
  }
  // Clang accepts the attributes of a loop only after the loop's own pragmas.
  std::vector<clang::Token> loop_pragmas;
  clang::Token next;
  while (p_preprocessor.Lex(next), next.is(clang::tok::annot_pragma_loop_hint))
    loop_pragmas.push_back(next);
  enter(next, false);
  // A statement that keeps other attributes starts where the source has them.
  const clang::SourceLocation begin = loop_pragmas.empty()
                                          ? next.getLocation()
                                          : loop_pragmas.front().getLocation();
  attribute[0].setLocation(begin);
  attribute[1].setLocation(begin);
  ignoreAttributeSyntax(p_preprocessor, begin);
  enter(attribute, true);
  if (!loop_pragmas.empty())
    enter(loop_pragmas, false);
}

void ClangToSageTranslator::recordClauseExpressions(
    PragmaIndex pragma, clang::Stmt *statement,
    std::vector<clang::Expr *> expressions) {
  if (standaloneDirectiveName(
          p_openmp_pragma_callback->getPragmas().at(pragma).openmp_kind))
    p_clause_statements.insert(statement);
  const bool inserted =
      p_clause_expressions.emplace(pragma, std::move(expressions)).second;
  ROSE_ASSERT(inserted);
}

void ClangToSageTranslator::translateClauseExpressions(
    PragmaIndex index, SgPragmaDeclaration *pragma) {
  if (!p_openmp_pragma_callback->getPragmas().at(index).has_clause_attribute)
    return;
  const auto found = p_clause_expressions.find(index);
  ROSE_ASSERT(found != p_clause_expressions.end());
  const char *context = "clause-expression";
  SgExprListExp *expressions = SageBuilder::buildExprListExp_nfi();
  {
    SemanticExpressionConstruction construction(
        p_semantic_expression_subtree_depth, context);
    publishSemanticExpressionSourceProvenance(
        expressions, found->second.front()->getSourceRange(), context);
  }
  if (p_semantic_function_body_traversal_depth == 0)
    p_clause_expression_depth = p_semantic_expression_subtree_depth + 1;
  for (clang::Expr *expression : found->second)
    expressions->append_expression(prepareExpressionForAttachment(
        translateSemanticExpressionSubtree(expression, context)));
  p_clause_expression_depth = 0;
  pragma->set_clause_expressions(expressions);
  expressions->set_parent(pragma);
}
