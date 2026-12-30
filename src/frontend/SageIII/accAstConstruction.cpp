#include "sage3basic.h"

#include "accAstConstruction.h"
#include "roupExpressions.h"

#include "sageBuilder.h"

#include <iostream>
#include <string>

extern void copyStartFileInfo(SgNode *, SgNode *);
extern void copyEndFileInfo(SgNode *, SgNode *);

namespace {

[[noreturn]] void fail(const char *category, const std::string &detail) {
  std::cerr << "REX_ACC_AST_INVARIANT[" << category << "]: " << detail << '\n';
  ROSE_ABORT();
}

RoupHostStandard hostStandard(const SgSourceFile &file) {
  switch (file.get_standard()) {
  case SgFile::e_c89_standard:
  case SgFile::e_c90_standard:
    return ROUP_HOST_STANDARD_C89;
  case SgFile::e_c99_standard:
    return ROUP_HOST_STANDARD_C99;
  case SgFile::e_c11_standard:
    return ROUP_HOST_STANDARD_C11;
  case SgFile::e_c17_standard:
    return ROUP_HOST_STANDARD_C18;
  case SgFile::e_c23_standard:
  case SgFile::e_c2y_standard:
    return ROUP_HOST_STANDARD_C23;
  case SgFile::e_cxx98_standard:
  case SgFile::e_cxx03_standard:
    return ROUP_HOST_STANDARD_CPP98;
  case SgFile::e_cxx11_standard:
    return ROUP_HOST_STANDARD_CPP11;
  case SgFile::e_cxx14_standard:
    return ROUP_HOST_STANDARD_CPP14;
  case SgFile::e_cxx17_standard:
    return ROUP_HOST_STANDARD_CPP17;
  case SgFile::e_cxx20_standard:
    return ROUP_HOST_STANDARD_CPP20;
  case SgFile::e_cxx23_standard:
  case SgFile::e_cxx26_standard:
    return ROUP_HOST_STANDARD_CPP23;
  case SgFile::e_default_standard:
    // What Clang chooses
    return file.get_C_only() || file.get_OpenCL_only()
               ? ROUP_HOST_STANDARD_C18
               : ROUP_HOST_STANDARD_CPP17;
  }
  ROSE_ABORT();
}

// Builds the clauses of a directive.
class Clauses {
public:
  Clauses(SgPragmaDeclaration *pragma, const std::string &source)
      : expressions_(pragma, source) {}

  void append(SgStatement *directive, SgAccClausePtrList &clauses,
              const RoupAccClauseList &trees) const {
    for (size_t index = 0; index < trees.count; ++index) {
      SgAccClause *clause = build(trees.items[index].payload);
      SageInterface::setOneSourcePositionForTransformation(clause);
      clauses.push_back(clause);
      clause->set_parent(directive);
    }
  }

  const RoupExpressions &expressions() const { return expressions_; }

private:
  template <typename Clause>
  SgAccClause *withExpression(const RoupExpr *tree) const {
    SgExpression *expression =
        tree != nullptr ? expressions_.build(*tree) : nullptr;
    auto *clause = new Clause(expression);
    if (expression != nullptr)
      expression->set_parent(clause);
    return clause;
  }

  template <typename Clause, typename... Rest>
  SgAccClause *withVariables(const RoupClauseItemList &items,
                             Rest... rest) const {
    SgExprListExp *variables = expressions_.buildList(items);
    auto *clause = new Clause(variables, rest...);
    variables->set_parent(clause);
    return clause;
  }

  SgAccClause *build(const RoupAccClausePayload &payload) const;
  SgAccClause *buildBare(RoupAccClauseKind kind) const;
  SgAccClause *buildWithExpression(RoupAccClauseKind kind,
                                   const RoupExpr &expression) const;
  SgAccClause *buildWithItems(RoupAccClauseKind kind,
                              const RoupClauseItemList &items) const;
  SgAccClause *buildData(const RoupAccDataClause &data) const;
  SgAccClause *buildCopy(const RoupAccCopyClause &copy) const;

  const RoupExpressions expressions_;
};

[[noreturn]] void unsupportedClause(const char *clause) {
  fail("unsupported-clause", std::string("Sage has no node for ") + clause);
}

SgAccClause::acc_reduction_operator_enum
reductionOperator(RoupAccReductionOperator operation) {
  switch (operation) {
  case ROUP_ACC_REDUCTION_OPERATOR_ADD:
    return SgAccClause::e_acc_reduction_plus;
  case ROUP_ACC_REDUCTION_OPERATOR_MUL:
    return SgAccClause::e_acc_reduction_mul;
  case ROUP_ACC_REDUCTION_OPERATOR_MAX:
    return SgAccClause::e_acc_reduction_max;
  case ROUP_ACC_REDUCTION_OPERATOR_MIN:
    return SgAccClause::e_acc_reduction_min;
  case ROUP_ACC_REDUCTION_OPERATOR_BIT_AND:
    return SgAccClause::e_acc_reduction_bitand;
  case ROUP_ACC_REDUCTION_OPERATOR_BIT_OR:
    return SgAccClause::e_acc_reduction_bitor;
  case ROUP_ACC_REDUCTION_OPERATOR_BIT_XOR:
    return SgAccClause::e_acc_reduction_bitxor;
  case ROUP_ACC_REDUCTION_OPERATOR_LOG_AND:
    return SgAccClause::e_acc_reduction_logand;
  case ROUP_ACC_REDUCTION_OPERATOR_LOG_OR:
    return SgAccClause::e_acc_reduction_logor;
  default:
    fail("reduction-operator", "an operator of Fortran in C or C++");
  }
}

SgAccClause *Clauses::build(const RoupAccClausePayload &payload) const {
  switch (payload.tag) {
  case ROUP_ACC_CLAUSE_PAYLOAD_BARE:
    return buildBare(payload.bare);
  case ROUP_ACC_CLAUSE_PAYLOAD_EXPRESSION:
    return buildWithExpression(payload.expression.kind,
                               payload.expression.value);
  case ROUP_ACC_CLAUSE_PAYLOAD_NUM_GANGS:
    if (payload.num_gangs.count != 1)
      unsupportedClause("num_gangs with more than one value");
    return withExpression<SgAccNumGangsClause>(payload.num_gangs.items);
  case ROUP_ACC_CLAUSE_PAYLOAD_ITEM_LIST:
    return buildWithItems(payload.item_list.kind, payload.item_list.items);
  case ROUP_ACC_CLAUSE_PAYLOAD_COLLAPSE:
    if (payload.collapse.force)
      unsupportedClause("collapse with force");
    return withExpression<SgAccCollapseClause>(&payload.collapse.count);
  case ROUP_ACC_CLAUSE_PAYLOAD_DEFAULT:
    return new SgAccDefaultClause(payload.default_ == ROUP_ACC_DEFAULT_KIND_NONE
                                      ? SgAccClause::e_acc_default_none
                                      : SgAccClause::e_acc_default_present);
  case ROUP_ACC_CLAUSE_PAYLOAD_COPY:
    return buildCopy(payload.copy);
  case ROUP_ACC_CLAUSE_PAYLOAD_CREATE:
    if (payload.create.modifiers.count != 0)
      fail("unsupported-data-modifier",
           "SgAccCreateClause cannot represent typed create modifiers");
    return withVariables<SgAccCreateClause>(payload.create.variables);
  case ROUP_ACC_CLAUSE_PAYLOAD_DATA:
    return buildData(payload.data);
  case ROUP_ACC_CLAUSE_PAYLOAD_GANG:
    if (payload.gang.count != 0)
      unsupportedClause("gang with arguments");
    return new SgAccGangClause();
  case ROUP_ACC_CLAUSE_PAYLOAD_VECTOR:
    switch (payload.vector.tag) {
    case ROUP_ACC_VECTOR_CLAUSE_BARE:
      return withExpression<SgAccVectorClause>(nullptr);
    case ROUP_ACC_VECTOR_CLAUSE_LENGTH:
      return withExpression<SgAccVectorClause>(payload.vector.length);
    case ROUP_ACC_VECTOR_CLAUSE_EXPRESSION:
      return withExpression<SgAccVectorClause>(payload.vector.expression);
    }
    break;
  case ROUP_ACC_CLAUSE_PAYLOAD_REDUCTION:
    return withVariables<SgAccReductionClause>(
        payload.reduction.variables,
        reductionOperator(payload.reduction.operator_));
  case ROUP_ACC_CLAUSE_PAYLOAD_TILE:
    unsupportedClause("tile");
  case ROUP_ACC_CLAUSE_PAYLOAD_BIND:
    unsupportedClause("bind");
  case ROUP_ACC_CLAUSE_PAYLOAD_DEVICE_TYPE:
    unsupportedClause("device_type");
  case ROUP_ACC_CLAUSE_PAYLOAD_WORKER:
    unsupportedClause("worker");
  case ROUP_ACC_CLAUSE_PAYLOAD_WAIT:
    unsupportedClause("wait");
  }
  ROSE_ABORT();
}

SgAccClause *Clauses::buildBare(RoupAccClauseKind kind) const {
  switch (kind) {
  case ROUP_ACC_CLAUSE_KIND_ASYNC:
    return withExpression<SgAccAsyncClause>(nullptr);
  case ROUP_ACC_CLAUSE_KIND_CAPTURE:
    return new SgAccCaptureClause();
  case ROUP_ACC_CLAUSE_KIND_READ:
    return new SgAccReadClause();
  case ROUP_ACC_CLAUSE_KIND_SEQ:
    return new SgAccSeqClause();
  case ROUP_ACC_CLAUSE_KIND_UPDATE:
    return new SgAccUpdateClause();
  case ROUP_ACC_CLAUSE_KIND_WRITE:
    return new SgAccWriteClause();
  case ROUP_ACC_CLAUSE_KIND_AUTO:
    unsupportedClause("auto");
  case ROUP_ACC_CLAUSE_KIND_FINALIZE:
    unsupportedClause("finalize");
  case ROUP_ACC_CLAUSE_KIND_IF_PRESENT:
    unsupportedClause("if_present");
  case ROUP_ACC_CLAUSE_KIND_INDEPENDENT:
    unsupportedClause("independent");
  case ROUP_ACC_CLAUSE_KIND_NO_HOST:
    unsupportedClause("nohost");
  case ROUP_ACC_CLAUSE_KIND_SELF_CLAUSE:
    unsupportedClause("self");
  default:
    fail("clause", "a clause without its argument");
  }
}

SgAccClause *Clauses::buildWithExpression(RoupAccClauseKind kind,
                                          const RoupExpr &expression) const {
  switch (kind) {
  case ROUP_ACC_CLAUSE_KIND_ASYNC:
    return withExpression<SgAccAsyncClause>(&expression);
  case ROUP_ACC_CLAUSE_KIND_IF:
    return withExpression<SgAccIfClause>(&expression);
  case ROUP_ACC_CLAUSE_KIND_NUM_WORKERS:
    return withExpression<SgAccNumWorkersClause>(&expression);
  case ROUP_ACC_CLAUSE_KIND_VECTOR_LENGTH:
    return withExpression<SgAccVectorLengthClause>(&expression);
  case ROUP_ACC_CLAUSE_KIND_DEFAULT_ASYNC:
    unsupportedClause("default_async");
  case ROUP_ACC_CLAUSE_KIND_DEVICE_NUM:
    unsupportedClause("device_num");
  case ROUP_ACC_CLAUSE_KIND_SELF_CLAUSE:
    unsupportedClause("self");
  default:
    fail("clause", "an expression in a clause that has none");
  }
}

SgAccClause *Clauses::buildWithItems(RoupAccClauseKind kind,
                                     const RoupClauseItemList &items) const {
  switch (kind) {
  case ROUP_ACC_CLAUSE_KIND_DEVICE_PTR:
    return withVariables<SgAccDeviceptrClause>(items);
  case ROUP_ACC_CLAUSE_KIND_PRESENT:
    return withVariables<SgAccPresentClause>(items);
  case ROUP_ACC_CLAUSE_KIND_PRIVATE:
    return withVariables<SgAccPrivateClause>(items);
  case ROUP_ACC_CLAUSE_KIND_FIRSTPRIVATE:
    unsupportedClause("firstprivate");
  case ROUP_ACC_CLAUSE_KIND_NO_CREATE:
    unsupportedClause("no_create");
  case ROUP_ACC_CLAUSE_KIND_SELF_CLAUSE:
    unsupportedClause("self");
  default:
    fail("clause", "a list in a clause that has none");
  }
}

SgAccClause *Clauses::buildData(const RoupAccDataClause &data) const {
  switch (data.kind) {
  case ROUP_ACC_DATA_KIND_DELETE:
    return withVariables<SgAccDeleteClause>(data.variables);
  case ROUP_ACC_DATA_KIND_ATTACH:
    unsupportedClause("attach");
  case ROUP_ACC_DATA_KIND_DETACH:
    unsupportedClause("detach");
  case ROUP_ACC_DATA_KIND_USE_DEVICE:
    unsupportedClause("use_device");
  case ROUP_ACC_DATA_KIND_LINK:
    unsupportedClause("link");
  case ROUP_ACC_DATA_KIND_DEVICE_RESIDENT:
    unsupportedClause("device_resident");
  case ROUP_ACC_DATA_KIND_DEVICE:
    unsupportedClause("device");
  }
  ROSE_ABORT();
}

SgAccClause *Clauses::buildCopy(const RoupAccCopyClause &copy) const {
  const bool has_modifiers = copy.modifiers.count != 0;
  switch (copy.kind) {
  case ROUP_ACC_COPY_KIND_COPY:
    if (has_modifiers)
      fail("unsupported-data-modifier",
           "SgAccCopyClause cannot represent typed copy modifiers");
    return withVariables<SgAccCopyClause>(copy.variables);
  case ROUP_ACC_COPY_KIND_COPY_IN:
    if (has_modifiers)
      fail("unsupported-data-modifier",
           "SgAccCopyinClause cannot represent typed copyin modifiers");
    return withVariables<SgAccCopyinClause>(copy.variables);
  case ROUP_ACC_COPY_KIND_COPY_OUT:
    if (has_modifiers)
      fail("unsupported-data-modifier",
           "SgAccCopyoutClause cannot represent typed copyout modifiers");
    return withVariables<SgAccCopyoutClause>(copy.variables);
  }
  ROSE_ABORT();
}

template <typename Directive>
SgStatement *buildBodyDirective(SgPragmaDeclaration *pragma,
                                const RoupAccDirective &tree,
                                const Clauses &clauses) {
  SgStatement *body = SageInterface::getNextStatement(pragma);
  if (body == nullptr)
    fail("directive-body", "no statement follows the directive");
  auto *directive = new Directive(nullptr, body);
  clauses.append(directive, directive->get_clauses(), tree.clauses);
  SageInterface::detachUnchangedStatement(body);
  body->set_parent(directive);
  return directive;
}

template <typename Directive>
SgStatement *withClauses(Directive *directive, const RoupAccDirective &tree,
                         const Clauses &clauses) {
  clauses.append(directive, directive->get_clauses(), tree.clauses);
  return directive;
}

SgStatement *buildWait(const RoupAccDirective &tree, const Clauses &clauses) {
  SgExprListExp *queues = nullptr;
  SgExpression *device_number = nullptr;
  bool has_queues_keyword = false;
  if (tree.parameter != nullptr) {
    const RoupAccWaitDirective &wait = *tree.parameter->wait;
    if (wait.devnum != nullptr)
      device_number = clauses.expressions().build(*wait.devnum);
    if (wait.queues.count != 0)
      queues = clauses.expressions().buildList(wait.queues);
    has_queues_keyword = wait.queues_keyword;
  }
  auto *directive =
      new SgAccWaitStatement(queues, device_number, has_queues_keyword);
  if (queues != nullptr)
    queues->set_parent(directive);
  if (device_number != nullptr)
    device_number->set_parent(directive);
  return withClauses(directive, tree, clauses);
}

SgStatement *buildCache(const RoupAccDirective &tree, const Clauses &clauses) {
  const RoupAccCacheDirective &cache = tree.parameter->cache;
  SgExprListExp *variables = SageBuilder::buildExprListExp();
  for (size_t index = 0; index < cache.items.count; ++index) {
    const RoupAccCacheItem &item = cache.items.items[index];
    variables->append_expression(clauses.expressions().build(
        item.tag == ROUP_ACC_CACHE_ITEM_ARRAY_ELEMENT
            ? item.array_element
            : item.contiguous_subarray));
  }
  auto *directive = new SgAccCacheStatement(variables, cache.readonly ? 1 : 0);
  variables->set_parent(directive);
  return directive;
}

SgStatement *buildRoutine(const RoupAccDirective &tree,
                          const Clauses &clauses) {
  SgExpression *routine =
      tree.parameter != nullptr
          ? clauses.expressions().buildName(tree.parameter->routine)
          : nullptr;
  auto *directive = new SgAccRoutineStatement(routine);
  directive->set_firstNondefiningDeclaration(directive);
  // It can stand between the members of a class, but isn't one of them.
  SgAccessModifier &access =
      directive->get_declarationModifier().get_accessModifier();
  access.setNotApplicable();
  access.set_is_explicit(false);
  if (routine != nullptr)
    routine->set_parent(directive);
  return withClauses(directive, tree, clauses);
}

SgStatement *buildDirective(SgPragmaDeclaration *pragma,
                            const RoupAccDirective &tree,
                            const Clauses &clauses) {
  switch (tree.kind) {
  case ROUP_ACC_DIRECTIVE_KIND_ATOMIC:
    return buildBodyDirective<SgAccAtomicStatement>(pragma, tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_DATA:
    return buildBodyDirective<SgAccDataStatement>(pragma, tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_KERNELS:
    return buildBodyDirective<SgAccKernelsStatement>(pragma, tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_PARALLEL:
    return buildBodyDirective<SgAccParallelStatement>(pragma, tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_PARALLEL_LOOP:
    return buildBodyDirective<SgAccParallelLoopStatement>(pragma, tree,
                                                          clauses);
  case ROUP_ACC_DIRECTIVE_KIND_ENTER_DATA:
    return withClauses(new SgAccEnterDataStatement(), tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_EXIT_DATA:
    return withClauses(new SgAccExitDataStatement(), tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_ROUTINE:
    return buildRoutine(tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_WAIT:
    return buildWait(tree, clauses);
  case ROUP_ACC_DIRECTIVE_KIND_CACHE:
    return buildCache(tree, clauses);
  default:
    ROSE_ABORT();
  }
}

// Stops the compiler if Sage has no node for the directive.
void requireNode(RoupAccDirectiveKind kind) {
  const auto unsupported = [](const char *directive) {
    fail("unsupported-directive",
         std::string("Sage has no node for ") + directive);
  };
  switch (kind) {
  case ROUP_ACC_DIRECTIVE_KIND_ATOMIC:
  case ROUP_ACC_DIRECTIVE_KIND_CACHE:
  case ROUP_ACC_DIRECTIVE_KIND_DATA:
  case ROUP_ACC_DIRECTIVE_KIND_ENTER_DATA:
  case ROUP_ACC_DIRECTIVE_KIND_EXIT_DATA:
  case ROUP_ACC_DIRECTIVE_KIND_KERNELS:
  case ROUP_ACC_DIRECTIVE_KIND_PARALLEL:
  case ROUP_ACC_DIRECTIVE_KIND_PARALLEL_LOOP:
  case ROUP_ACC_DIRECTIVE_KIND_ROUTINE:
  case ROUP_ACC_DIRECTIVE_KIND_WAIT:
    return;
  case ROUP_ACC_DIRECTIVE_KIND_END:
    fail("end-directive", "C and C++ have no end directives");
  case ROUP_ACC_DIRECTIVE_KIND_DECLARE:
    unsupported("declare");
  case ROUP_ACC_DIRECTIVE_KIND_HOST_DATA:
    unsupported("host_data");
  case ROUP_ACC_DIRECTIVE_KIND_INIT:
    unsupported("init");
  case ROUP_ACC_DIRECTIVE_KIND_KERNELS_LOOP:
    unsupported("kernels loop");
  case ROUP_ACC_DIRECTIVE_KIND_LOOP:
    unsupported("loop");
  case ROUP_ACC_DIRECTIVE_KIND_SERIAL:
    unsupported("serial");
  case ROUP_ACC_DIRECTIVE_KIND_SERIAL_LOOP:
    unsupported("serial loop");
  case ROUP_ACC_DIRECTIVE_KIND_SET:
    unsupported("set");
  case ROUP_ACC_DIRECTIVE_KIND_SHUTDOWN:
    unsupported("shutdown");
  case ROUP_ACC_DIRECTIVE_KIND_UPDATE:
    unsupported("update");
  }
}

} // namespace

void OpenACCDirective::Free::operator()(const RoupParseResult *result) const {
  roup_free(result);
}

const RoupAccDirective &OpenACCDirective::tree() const {
  return result_->openacc->directive;
}

OpenACCDirective::OpenACCDirective(SgPragmaDeclaration *pragma)
    : pragma_(pragma),
      source_("#pragma " + pragma->get_pragma()->get_pragma()) {
  const SgSourceFile *file = SageInterface::getEnclosingSourceFile(pragma);
  ROSE_ASSERT(file != nullptr);
  result_.reset(roup_parse_openacc(source_.data(), source_.size(),
                                   hostStandard(*file), ROUP_SOURCE_FORM_PRAGMA,
                                   nullptr));
  const RoupDiagnostic *problem =
      result_->error != nullptr ? result_->error : result_->openacc->violation;
  if (problem != nullptr) {
    std::cerr << pragma->get_file_info()->get_filenameString() << ':'
              << pragma->get_file_info()->get_line() << ": in '" << source_
              << "'\n";
    const RoupSourceLocation &start = problem->primary.start;
    fail("parse", std::to_string(start.line) + ':' +
                      std::to_string(start.column) + ": " +
                      stringOf(problem->message));
  }
  requireNode(tree().kind);
}

void OpenACCDirective::convert() const {
  SgStatement *directive =
      buildDirective(pragma_, tree(), Clauses(pragma_, source_));
  SageInterface::setOneSourcePositionForTransformation(directive);
  copyStartFileInfo(pragma_, directive);
  copyEndFileInfo(pragma_, directive);

  // The directive needs its place in the tree before it can take over the
  // comments.
  SageInterface::replaceStatement(pragma_, directive);
  SageInterface::movePreprocessingInfo(pragma_, directive);
}
