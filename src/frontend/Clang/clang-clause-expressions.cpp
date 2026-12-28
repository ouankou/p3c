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

  AttrHandling handleStmtAttribute(clang::Sema &sema, clang::Stmt *,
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
        .recordClauseExpressions(pragma->getValue().getZExtValue(),
                                 std::move(expressions));
    return AttributeApplied;
  }
};

clang::ParsedAttrInfoRegistry::Add<ClauseAttribute>
    clause_attribute(kAttributeName, "the expressions of OpenMP clauses");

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
  lexPragmaTokens("[[" + std::string(kAttributeName) + "(" +
                      std::to_string(pragma) + arguments + ")]]",
                  &tokens, pragmas.at(pragma).location);
  return tokens;
}

void RoseOpenMPPragmaCallback::enterClauseAttribute(
    std::vector<clang::Token> attribute) {
  if (attribute.empty())
    return;
  // Clang accepts the attributes of a loop only after the loop's own pragmas.
  std::vector<clang::Token> loop_pragmas;
  clang::Token next;
  while (p_preprocessor.Lex(next), next.is(clang::tok::annot_pragma_loop_hint))
    loop_pragmas.push_back(next);
  auto enter = [&](llvm::ArrayRef<clang::Token> tokens, bool is_attribute) {
    auto stream = std::make_unique<clang::Token[]>(tokens.size());
    llvm::copy(tokens, stream.get());
    p_preprocessor.EnterTokenStream(std::move(stream), tokens.size(),
                                    /*DisableMacroExpansion=*/!is_attribute,
                                    /*IsReinject=*/is_attribute);
  };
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
    PragmaIndex pragma, std::vector<clang::Expr *> expressions) {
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
  for (clang::Expr *expression : found->second)
    expressions->append_expression(prepareExpressionForAttachment(
        translateSemanticExpressionSubtree(expression, context)));
  pragma->set_clause_expressions(expressions);
  expressions->set_parent(pragma);
}
