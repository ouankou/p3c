// The attributes that the source writes on declarations.

#include "sage3basic.h"

#include "clang-frontend-private.hpp"

#include "clang/AST/ASTLambda.h"
#include "clang/AST/Attr.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Lex/LiteralSupport.h"

#include <optional>
#include <string>
#include <vector>

namespace {

// The expressions and types that Clang keeps for the arguments of an attribute
struct AttributeOperands : clang::RecursiveASTVisitor<AttributeOperands> {
  std::vector<clang::Expr *> expressions;
  std::vector<clang::TypeLoc> types;

  bool TraverseStmt(clang::Stmt *statement) {
    if (auto *expression = llvm::dyn_cast_or_null<clang::Expr>(statement))
      expressions.push_back(expression);
    return true;
  }
  bool TraverseTypeLoc(clang::TypeLoc type, bool = true) {
    types.push_back(type);
    return true;
  }
};

bool isOpeningBracket(clang::tok::TokenKind kind) {
  return kind == clang::tok::l_paren || kind == clang::tok::l_square ||
         kind == clang::tok::l_brace;
}

bool isClosingBracket(clang::tok::TokenKind kind) {
  return kind == clang::tok::r_paren || kind == clang::tok::r_square ||
         kind == clang::tok::r_brace;
}

// Whether the AST has a field or a node of another kind for the attribute.
bool hasOwnRepresentation(const clang::Attr *attribute) {
  switch (attribute->getKind()) {
  case clang::attr::Aligned:
  case clang::attr::Visibility:
  case clang::attr::TypeVisibility:
  case clang::attr::NoUniqueAddress:
  case clang::attr::CUDAConstant:
  case clang::attr::CUDADevice:
  case clang::attr::CUDAGlobal:
  case clang::attr::CUDAHost:
  case clang::attr::CUDALaunchBounds:
  case clang::attr::CUDAShared:
  case clang::attr::DeviceKernel:
  case clang::attr::ReqdWorkGroupSize:
  case clang::attr::VecTypeHint:
  case clang::attr::WorkGroupSizeHint:
    return true;
  default:
    return false;
  }
}

// The declaration that Clang copied to make an instance of a template
const clang::Decl *copiedDeclaration(const clang::Decl *decl) {
  if (auto *function = llvm::dyn_cast<clang::FunctionDecl>(decl))
    return function->getTemplateInstantiationPattern();
  if (auto *variable = llvm::dyn_cast<clang::VarDecl>(decl))
    return variable->getTemplateInstantiationPattern();
  if (auto *record = llvm::dyn_cast<clang::CXXRecordDecl>(decl))
    return record->getTemplateInstantiationPattern();
  if (auto *enumeration = llvm::dyn_cast<clang::EnumDecl>(decl))
    return enumeration->getTemplateInstantiationPattern();
  return nullptr;
}

// Clang copies everything inside of a template to make an instance of it.
bool isPartOfInstance(const clang::Decl *decl) {
  for (const clang::DeclContext *context = decl->getLexicalDeclContext();
       context != nullptr; context = context->getLexicalParent()) {
    clang::TemplateSpecializationKind kind = clang::TSK_Undeclared;
    if (auto *function = llvm::dyn_cast<clang::FunctionDecl>(context))
      kind = function->getTemplateSpecializationKind();
    else if (auto *record = llvm::dyn_cast<clang::CXXRecordDecl>(context))
      kind = record->getTemplateSpecializationKind();
    if (clang::isTemplateInstantiation(kind))
      return true;
  }
  return false;
}

clang::TypeSourceInfo *writtenType(const clang::Decl *decl) {
  if (auto *declarator = llvm::dyn_cast<clang::DeclaratorDecl>(decl))
    return declarator->getTypeSourceInfo();
  if (auto *alias = llvm::dyn_cast<clang::TypedefNameDecl>(decl))
    return alias->getTypeSourceInfo();
  return nullptr;
}

// Attributes such as calling conventions belong to the type of a function, but
// the source writes them like all others, also for a pointer to a function.
clang::FunctionTypeLoc
findFunctionType(const clang::Decl *decl,
                 std::vector<const clang::Attr *> &attributes) {
  const clang::TypeSourceInfo *info = writtenType(decl);
  if (info == nullptr)
    return {};
  std::vector<const clang::Attr *> found;
  clang::TypeLoc type = info->getTypeLoc();
  while (!type.isNull() && !type.getAs<clang::FunctionTypeLoc>()) {
    if (auto attributed = type.getAs<clang::AttributedTypeLoc>();
        attributed && attributed.getAttr() != nullptr)
      found.push_back(attributed.getAttr());
    type = type.getNextTypeLoc();
  }
  if (type.isNull())
    return {};
  attributes.insert(attributes.end(), found.begin(), found.end());
  return type.castAs<clang::FunctionTypeLoc>();
}

// Clang sorts the parameters that these list.
bool hasSortedParameters(const clang::Attr *attribute) {
  return llvm::isa<clang::NonNullAttr, clang::OwnershipAttr>(attribute);
}

// Clang only keeps the value of some constant expressions.
std::optional<unsigned> foldedArgument(const clang::Attr *attribute,
                                       size_t index) {
  constexpr int64_t other = -1; // not a number
  std::vector<int64_t> values;
  const auto add = [&](clang::ParamIdx parameter) {
    values.push_back(parameter.isValid() ? parameter.getSourceIndex() : other);
  };
  if (auto *init = llvm::dyn_cast<clang::InitPriorityAttr>(attribute)) {
    values = {init->getPriority()};
  } else if (auto *format = llvm::dyn_cast<clang::FormatAttr>(attribute)) {
    values = {other, format->getFormatIdx(), format->getFirstArg()};
  } else if (auto *matches =
                 llvm::dyn_cast<clang::FormatMatchesAttr>(attribute)) {
    values = {other, matches->getFormatIdx()};
  } else if (auto *sentinel = llvm::dyn_cast<clang::SentinelAttr>(attribute)) {
    values = {sentinel->getSentinel(), sentinel->getNullPos()};
  } else if (auto *size =
                 llvm::dyn_cast<clang::PassObjectSizeAttr>(attribute)) {
    values = {size->getType()};
  } else if (auto *entry =
                 llvm::dyn_cast<clang::PatchableFunctionEntryAttr>(attribute)) {
    values = {entry->getCount(), entry->getOffset()};
  } else if (auto *width =
                 llvm::dyn_cast<clang::MinVectorWidthAttr>(attribute)) {
    values = {width->getVectorWidth()};
  } else if (auto *log = llvm::dyn_cast<clang::XRayLogArgsAttr>(attribute)) {
    values = {log->getArgumentCount()};
  } else if (auto *callback = llvm::dyn_cast<clang::CallbackAttr>(attribute)) {
    values.assign(callback->encoding_begin(), callback->encoding_end());
  } else if (auto *builtin =
                 llvm::dyn_cast<clang::DiagnoseAsBuiltinAttr>(attribute)) {
    values = {other};
    values.insert(values.end(), builtin->argIndices_begin(),
                  builtin->argIndices_end());
  } else if (auto *argument = llvm::dyn_cast<clang::FormatArgAttr>(attribute)) {
    add(argument->getFormatIdx());
  } else if (auto *alignment =
                 llvm::dyn_cast<clang::AllocAlignAttr>(attribute)) {
    add(alignment->getParamIndex());
  } else if (auto *allocation =
                 llvm::dyn_cast<clang::AllocSizeAttr>(attribute)) {
    add(allocation->getElemSizeParam());
    add(allocation->getNumElemsParam());
  } else if (auto *restricted =
                 llvm::dyn_cast<clang::RestrictAttr>(attribute)) {
    values = {other};
    add(restricted->getDeallocatorPtrArgIndex());
  } else if (auto *tag =
                 llvm::dyn_cast<clang::ArgumentWithTypeTagAttr>(attribute)) {
    values = {other};
    add(tag->getArgumentIdx());
    add(tag->getTypeTagIdx());
  } else if (auto *non_null = llvm::dyn_cast<clang::NonNullAttr>(attribute)) {
    for (clang::ParamIdx parameter : non_null->args())
      add(parameter);
  } else if (auto *ownership =
                 llvm::dyn_cast<clang::OwnershipAttr>(attribute)) {
    values = {other};
    for (clang::ParamIdx parameter : ownership->args())
      add(parameter);
  }
  if (index >= values.size() || values[index] < 0)
    return std::nullopt;
  return static_cast<unsigned>(values[index]);
}

} // namespace

bool ClangToSageTranslator::isWrittenAttribute(
    const clang::Decl *decl, const clang::Attr *attribute,
    const ExplicitInstantiationSource *directive) const {
  if (attribute->isImplicit() || attribute->isInherited() ||
      isPragmaAttribute(attribute))
    return false;
  if (directive != nullptr) {
    // The instance has the attributes of its template and of all directives.
    const unsigned index =
        requireExpandedTokenSourceOrder(attribute->getRange().getBegin(),
                                        "attribute of an instantiation",
                                        ExpandedTokenBoundary::first) -
        1;
    return index >= directive->declaration_begin_index &&
           index < directive->semicolon_index;
  }
  const clang::Decl *copied = copiedDeclaration(decl);
  return copied == nullptr ||
         llvm::none_of(copied->attrs(), [&](const clang::Attr *original) {
           return original->getRange() == attribute->getRange();
         });
}

SgAttributeSpecifier::place_enum ClangToSageTranslator::placeOfAttribute(
    const clang::Decl *decl, const clang::Attr *attribute,
    const ExplicitInstantiationSource *directive) const {
  // The locations of an instance are those of its template, but only one place
  // of an explicit instantiation can have attributes.
  if (directive != nullptr)
    return llvm::isa<clang::TagDecl>(decl) ? SgAttributeSpecifier::e_tag
                                           : SgAttributeSpecifier::e_prefix;
  auto order = [&](clang::SourceLocation location) {
    return requireExpandedTokenSourceOrder(location, "attribute place",
                                           ExpandedTokenBoundary::first);
  };
  const unsigned position = order(attribute->getRange().getBegin());
  if (auto *tag = llvm::dyn_cast<clang::TagDecl>(decl)) {
    const clang::SourceRange braces = tag->getBraceRange();
    if (tag->isThisDeclarationADefinition() && braces.isValid() &&
        position > order(braces.getEnd()))
      return SgAttributeSpecifier::e_declarator;
    return position < order(tag->getInnerLocStart())
               ? SgAttributeSpecifier::e_prefix
               : SgAttributeSpecifier::e_tag;
  }
  auto *named = llvm::cast<clang::NamedDecl>(decl);
  if (position < order(named->getLocation())) {
    if (llvm::isa<clang::NamespaceDecl>(decl))
      return SgAttributeSpecifier::e_tag;
    // Behind the comma of a group, it belongs to only one of the declarators.
    bool behind_comma = false;
    unsigned depth = 0;
    for (unsigned index = position; index-- > order(decl->getBeginLoc());) {
      const clang::tok::TokenKind kind = p_expanded_tokens[index].kind;
      if (isClosingBracket(kind))
        ++depth;
      else if (depth != 0)
        depth -= isOpeningBracket(kind);
      else if (kind == clang::tok::comma)
        behind_comma = true;
      else if (isOpeningBracket(kind)) // Those commas separated attributes.
        behind_comma = false;
    }
    return behind_comma ? SgAttributeSpecifier::e_declarator
                        : SgAttributeSpecifier::e_prefix;
  }
  if (llvm::isa<clang::TypeAliasDecl>(decl))
    return SgAttributeSpecifier::e_name;
  if (auto *function = llvm::dyn_cast<clang::FunctionDecl>(decl))
    if (const clang::FunctionTypeLoc type = function->getFunctionTypeLoc())
      return position < order(type.getLParenLoc())
                 ? SgAttributeSpecifier::e_name
                 : SgAttributeSpecifier::e_declarator;
  return attribute->isGNUAttribute() ? SgAttributeSpecifier::e_declarator
                                     : SgAttributeSpecifier::e_name;
}

// `#define packed __attribute__((packed))` names the attribute, not the macro.
// The output has the attribute without the macro around it, where only the
// spelling with underscores is safe.
std::string
ClangToSageTranslator::nameApartFromMacros(const std::string &name) const {
  const clang::IdentifierInfo *identifier =
      p_compiler_instance->getPreprocessor().getIdentifierInfo(name);
  return identifier->hadMacroDefinition() && name.front() != '_'
             ? "__" + name + "__"
             : name;
}

bool ClangToSageTranslator::translateAttributeArguments(
    const clang::Attr *attribute, SgName &keyword, SgExprListExp *&arguments) {
  const unsigned end = requireExpandedTokenSourceOrder(
                           attribute->getRange().getEnd(), "attribute end",
                           ExpandedTokenBoundary::last) -
                       1;
  ROSE_ASSERT(end < p_expanded_tokens.size());
  arguments = nullptr;
  if (p_expanded_tokens[end].kind != clang::tok::r_paren)
    return true;

  // The arguments, each with the index of its first and of its last token
  std::vector<std::pair<unsigned, unsigned>> written;
  unsigned depth = 0;
  unsigned last = end;
  unsigned index = end;
  do {
    const clang::tok::TokenKind kind = p_expanded_tokens[index].kind;
    if (isClosingBracket(kind)) {
      if (depth++ == 0)
        last = index - 1;
    } else if (isOpeningBracket(kind)) {
      if (--depth == 0 && last > index)
        written.insert(written.begin(), {index + 1, last});
    } else if (kind == clang::tok::comma && depth == 1) {
      written.insert(written.begin(), {index + 1, last});
      last = index - 1;
    }
  } while (depth != 0 && index-- != 0);
  ROSE_ASSERT(depth == 0);

  AttributeOperands operands;
  operands.TraverseAttr(const_cast<clang::Attr *>(attribute));
  auto startsAt = [&](clang::SourceLocation location, unsigned token) {
    return location.isValid() && requireExpandedTokenSourceOrder(
                                     location, "attribute argument",
                                     ExpandedTokenBoundary::first) == token + 1;
  };

  clang::Preprocessor &preprocessor = p_compiler_instance->getPreprocessor();
  clang::ASTContext &context = p_compiler_instance->getASTContext();
  // Nothing is translated if an argument isn't supported.
  struct Argument {
    clang::Expr *expression = nullptr;
    clang::TypeLoc type;
    std::optional<unsigned> number;
    clang::SourceRange range;
  };
  std::vector<Argument> known;
  for (size_t position = 0; position < written.size(); ++position) {
    const auto [first_token, last_token] = written[position];
    const ExpandedTokenRecord &first = p_expanded_tokens[first_token];
    const bool single = first_token == last_token;
    Argument argument;
    clang::Expr *&expression = argument.expression;
    argument.range = clang::SourceRange(first.location,
                                        p_expanded_tokens[last_token].location);
    for (clang::Expr *operand : operands.expressions)
      if (startsAt(operand->getBeginLoc(), first_token))
        expression = operand;
    for (clang::TypeLoc type : operands.types)
      if (startsAt(type.getBeginLoc(), first_token))
        argument.type = type;
    if (expression == nullptr && argument.type.isNull()) {
      argument.number = foldedArgument(attribute, position);
      if (first.kind == clang::tok::string_literal) {
        std::vector<clang::Token> tokens;
        std::vector<clang::SourceLocation> locations;
        for (unsigned token = first_token; token <= last_token; ++token) {
          tokens.push_back(p_expanded_tokens[token].token);
          locations.push_back(p_expanded_tokens[token].location);
        }
        clang::StringLiteralParser parser(
            tokens, preprocessor, clang::StringLiteralEvalMethod::Unevaluated);
        if (!parser.hadError)
          expression = clang::StringLiteral::Create(
              context, parser.GetString(),
              clang::StringLiteralKind::Unevaluated, false, clang::QualType(),
              locations);
      } else if (single && first.kind == clang::tok::numeric_constant &&
                 !hasSortedParameters(attribute)) {
        llvm::APInt number(context.getIntWidth(context.IntTy), 0);
        clang::NumericLiteralParser parser(
            preprocessor.getSpelling(first.token), first.location,
            preprocessor.getSourceManager(), preprocessor.getLangOpts(),
            preprocessor.getTargetInfo(), preprocessor.getDiagnostics());
        if (!parser.hadError && parser.isIntegerLiteral() &&
            !parser.GetIntegerValue(number))
          expression = clang::IntegerLiteral::Create(
              context, number, context.IntTy, first.location);
      } else if (argument.number) {
        // The number stands for the expression.
      } else if (auto *cleanup = llvm::dyn_cast<clang::CleanupAttr>(attribute);
                 cleanup != nullptr && single) {
        clang::FunctionDecl *function = cleanup->getFunctionDecl();
        expression = clang::DeclRefExpr::Create(
            context, clang::NestedNameSpecifierLoc(), clang::SourceLocation(),
            function, false, first.location, function->getType(),
            clang::VK_LValue);
      } else if (single && !first.identifier_spelling.empty() &&
                 known.empty() && keyword.is_null()) {
        keyword = llvm::isa<clang::FormatAttr>(attribute)
                      ? nameApartFromMacros(first.identifier_spelling)
                      : first.identifier_spelling;
        continue;
      }
    }
    if (expression == nullptr && argument.type.isNull() && !argument.number)
      return false;
    known.push_back(argument);
  }
  std::vector<SgExpression *> values;
  for (const Argument &argument : known) {
    if (argument.expression != nullptr) {
      values.push_back(prepareExpressionForAttachment(
          isSgExpression(Traverse(argument.expression))));
      continue;
    }
    SgExpression *value =
        argument.type.isNull()
            ? static_cast<SgExpression *>(SageBuilder::buildIntVal_nfi(
                  *argument.number, std::to_string(*argument.number)))
            : SageBuilder::buildTypeExpression_nfi(
                  buildTypeFromTypeLoc(argument.type));
    applySourceRange(value, argument.type.isNull()
                                ? argument.range
                                : argument.type.getSourceRange());
    values.push_back(value);
  }
  arguments = SageBuilder::buildExprListExp_nfi(values);
  applySourceRange(arguments, attribute->getRange());
  return true;
}

void ClangToSageTranslator::addAttributeSpecifiers(
    const clang::Decl *decl, SgNode *node,
    const ExplicitInstantiationSource *directive) {
  const clang::Decl *copied = copiedDeclaration(decl);
  if (node == nullptr || decl->isFromASTFile())
    return;
  // Only the directives of an instance are written.  Class templates have a
  // declaration for each of them.
  if (directive == nullptr &&
      (copied != nullptr
           ? !llvm::isa<clang::ClassTemplateSpecializationDecl>(decl)
           : isPartOfInstance(decl)))
    return;
  if (auto *variable = isSgVariableDeclaration(node)) {
    ROSE_ASSERT(variable->get_variables().size() == 1);
    node = variable->get_variables().front();
  }
  // The attributes of semantic declarations have semantic positions, like all
  // parts of a lambda's signature.
  const clang::DeclContext *function =
      llvm::isa<clang::ParmVarDecl>(decl)
          ? decl->getDeclContext()
          : llvm::dyn_cast<clang::DeclContext>(decl);
  std::optional<SemanticExpressionConstruction> semantic_positions;
  const auto *located = isSgLocatedNode(node);
  if (clang::isLambdaCallOperator(function) ||
      (located != nullptr &&
       SageInterface::hasExactSemanticFrontendSourcePosition(
           located, located->get_file_info())))
    semantic_positions.emplace(p_semantic_expression_subtree_depth,
                               "addAttributeSpecifiers");
  auto *name = isSgInitializedName(node);
  auto *declaration = isSgDeclarationStatement(node);
  std::vector<const clang::Attr *> attributes(decl->attr_begin(),
                                              decl->attr_end());
  clang::FunctionTypeLoc function_type;
  if (copied == nullptr)
    function_type = findFunctionType(decl, attributes);
  SgAttributeSpecifierPtrList specifiers;
  auto add = [&](SgAttributeSpecifier *specifier, clang::SourceRange range) {
    applySourceRange(specifier, range);
    specifier->set_parent(node);
    specifiers.push_back(specifier);
  };
  clang::SourceRange previous;
  for (const clang::Attr *attribute : attributes) {
    // Clang makes two attributes of `weakref("name")`.
    if (attribute->getRange() == previous)
      continue;
    previous = attribute->getRange();
    if (!isWrittenAttribute(decl, attribute, directive) ||
        hasOwnRepresentation(attribute) ||
        !(attribute->isGNUAttribute() ||
          attribute->isStandardAttributeSyntax() ||
          attribute->isDeclspecAttribute()))
      continue;
    const bool has_owner = name != nullptr || declaration != nullptr;
    SgName keyword;
    SgExprListExp *arguments = nullptr;
    if (!has_owner ||
        !translateAttributeArguments(attribute, keyword, arguments)) {
      fprintf(stderr,
              "Warning: the attribute '%s' at %s is lost, because %s "
              "supported yet\n",
              attribute->getSpelling(),
              attribute->getLocation()
                  .printToString(p_compiler_instance->getSourceManager())
                  .c_str(),
              has_owner ? "such arguments aren't"
                        : "attributes of labels aren't");
      continue;
    }
    add(new SgAttributeSpecifier(
            attribute->isGNUAttribute() ? SgAttributeSpecifier::e_gnu
            : attribute->isDeclspecAttribute()
                ? SgAttributeSpecifier::e_declspec
                : SgAttributeSpecifier::e_standard,
            placeOfAttribute(decl, attribute, directive),
            attribute->getScopeName() != nullptr
                ? SgName(attribute->getScopeName()->getName().str())
                : SgName(),
            attribute->isGNUAttribute() || attribute->isGNUScope()
                ? nameApartFromMacros(attribute->getAttrName()->getName().str())
                : attribute->getAttrName()->getName().str(),
            keyword, arguments),
        attribute->getRange());
  }
  if (function_type) {
    // Clang doesn't record where the source writes these two.  GCC doesn't
    // accept them between the declarator and the body of a function.
    const clang::SourceRange range(
        llvm::cast<clang::NamedDecl>(decl)->getLocation());
    auto *function_decl = llvm::dyn_cast<clang::FunctionDecl>(decl);
    const auto place = function_decl != nullptr &&
                               function_decl->isThisDeclarationADefinition() &&
                               !clang::isLambdaCallOperator(function_decl)
                           ? SgAttributeSpecifier::e_prefix
                           : SgAttributeSpecifier::e_declarator;
    auto add_property = [&](const char *property, SgExprListExp *arguments) {
      add(new SgAttributeSpecifier(SgAttributeSpecifier::e_gnu, place, SgName(),
                                   SgName(property), SgName(), arguments),
          range);
    };
    const clang::FunctionType::ExtInfo properties =
        function_type.getTypePtr()->getExtInfo();
    if (properties.getNoReturn())
      add_property("noreturn", nullptr);
    if (properties.getHasRegParm()) {
      SgExpression *count = SageBuilder::buildIntVal_nfi(
          properties.getRegParm(), std::to_string(properties.getRegParm()));
      applySourceRange(count, range);
      SgExprListExp *arguments = SageBuilder::buildExprListExp_nfi({count});
      applySourceRange(arguments, range);
      add_property("regparm", arguments);
    }
  }
  if (specifiers.empty())
    return;
  SgAttributeSpecifierPtrList &owned =
      name != nullptr ? name->get_attribute_specifiers()
                      : declaration->get_attribute_specifiers();
  ROSE_ASSERT(owned.empty());
  owned.swap(specifiers);
}
