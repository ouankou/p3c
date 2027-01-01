# Sage AST JSON Checkpoints

The format requires initialized names' brace-initialization and assignment-copy
syntax flags. Both readers preserve direct-list versus copy initialization;
missing or malformed flags are rejected.

OpenMP attributes have a typed C/C++ pragma payload kind. Attribute directives
remain opaque through frontend construction and JSON reconstruction until the
REX OpenMP constructor consumes them.

The format requires the typed `expression_list_source_form` field on expression
lists. Plain lists and dependent braced source lists have no standalone value
type. Both readers preserve their source form; absent or invalid values are
rejected.

The format retains the typed `source_form_is_attribute` flag on OpenMP
executable directives. Readers require it before construction; the backend emits
attribute syntax from typed directive/clauses instead of saved text.

The format retains each executable task's typed semantic firstprivate/private
declaration references separately from written clauses. Readers require its
completed environment and preserve exact copied or external declaration
identity.

The format requires `aliased_type` on every `SgNonrealDecl`. Dependent alias
template uses retain their exact computed type alongside the written primary and
arguments. A `decltype(...)` ahead of `::` is a declaration without a name whose
aliased type is the `SgDeclType`. Other uses record an absent type. Readers
construct this borrowed projection once, before the declaration-owned type. Type
references resolve that owned type; missing, contradictory or cyclic projections
are rejected.

The format retains the exact origin of member class templates instantiated with
their enclosing class, independently of partial-specialization identity.

The format retains typed default-argument availability on implicit
deduction-guide parameters. These markers contain no initializer expression;
constructors own the actual default values.

The format retains the owned converted `condition_value` of declaration
conditions in IF, WHILE, FOR and SWITCH. Readers require that exact expression
and its control-statement parent; expression conditions have no separate value.
CFG execution evaluates the declaration, then this predicate, then branches.

The format requires the typed `c_implicit_declaration` reference ID (zero when
absent). Both readers preserve the temporal binding selected before a later
declaration; its dependency must exist before constructing the reference.

The format retains function prototype kind independently of an empty parameter
list, and ordinary function references retain their exact per-use type instead
of following later declaration changes. Readers require `has_prototype` on
function types and reconstruct references with their serialized type before
publication. Unprototyped signatures reject parameters, member qualifiers and
exception metadata.

The format preserves Clang's ineligible/not-selected result for constructors and
copy/move assignments in the function modifier vector. Builders require this
fact explicitly; readers reject it on unrelated functions.

The format requires typed triviality for copy/move assignments as well as
constructors. Function modifier bits41/42 now classify these special members;
the vector width is unchanged. Both readers reject missing or conflicting facts
before construction. Constructor defaultness remains separate from triviality.

The format requires `structured_binding_scope` on initialized names. A
decomposition owns this private declaration scope, its aliases and their holding
storage; lexical visibility uses alias symbols. The scope's outer context comes
from its owning initialized name. Ordinary names record zero. Readers reject
conflicting scope, pattern and alias ownership before construction.

The format preserves structured-binding aliases as typed initialized-name data:
their decomposition owner, binding expression and optional tuple holding
variable. Aliases have no variable initializer; holding variables retain their
own initialized reference storage and lifetime. Anonymous decomposition
references name their exact storage node. Both readers require these
relationships during construction and reject conflicting kinds, identities and
ownership before allocation.

The format requires initialized-name records to include
`structured_binding_pattern`: zero records absence; otherwise it must identify
the exact owned expression list. Both readers reject malformed ownership and
binding references before allocation. Source reconstruction binds each pattern
before publishing its initialized name.

The format requires materialized temporaries to retain
`materialized_storage_duration` and `materialized_lifetime_owner`.
Full-expression storage has no extending declaration; extended lifetimes borrow
the exact initialized name. Field defaults retain containing-object duration
until their concrete expansion is constructed.

The format requires `bound_temporary_destructor` on expressions marked as bound
temporaries. The field borrows Clang's selected destructor declaration; readers
reject missing, non-destructor and incompatible class bindings before
constructing the expression. Ordinary expressions must omit the property.

The format requires inline OpenMP init modifiers, modifier lists and append_args
operations to retain their typed children. Readers reject missing child fields,
invalid payloads and conflicting ownership before constructing their owners.

The format requires `SgTypeRequirement`'s explicit source qualification fields.
Both readers validate them before constructing the requirement. Checkpoints
preserve the written dependent qualifier rather than emitting its semantic
owner.

The format requires `original_expression` on inline expressions and type-owned
expression lists. It stores an exclusively owned typed source tree or an
explicit null reference; missing fields, borrowed owned trees and provenance
chains reject.

`astJson` is an opt-in REX tool for serializing one complete `SgSourceFile`
subtree to a deterministic JSON file, reading that file back, reconstructing a
fresh Sage AST, replacing the original file in the active `SgProject`, and
continuing the normal compiler path with the reconstructed file.

The tool is intentionally strict. If a Sage relationship needed by the active
checkpoint cannot be represented or reconstructed, serialization,
deserialization, or round-trip validation fails immediately. Later compiler
passes must not repair incomplete JSON.

The format retains default uses as `SgCxxDefaultInitExp` nodes. Each use owns
its expansion, references its exact initialized-name declaration and requires a
typed parameter/member kind. Graph declaration references require matching node
IDs and edges; external references require a complete function header, a
parameter-list role and an exact ordinal. Readers reject conflicting identities,
ownership, value categories and types before constructing the use. Source
argument lists omit these typed nodes; CFG retains their evaluation and bypasses
trailing parameter defaults on permitted copy elision. Member uses require a
collected field with an exact class owner; external field codecs and omitted
initializer producers remain under audit.

The format stores `SgNewExp`'s exact result pointer independently of its
specified source type. Its owned `array_bound` and required
`array_bound_source_form` distinguish scalar allocation, written bounds,
initializer-inferred bounds and bounds supplied by an array type. Both readers
require these construction inputs.

The format retains C++ array initialization as an owned common-source binding,
an element initializer and references to that exact binding. Graph references
use node IDs; inline references use an enclosing binding depth or an external
graph ID, never both. The unsigned 64-bit element count uses the existing
integer word encoding. Readers reject contradictory counts, types, categories,
ownership and binding scope before committing the completed loop. Every lambda
capture also requires its owned `capture_initializer` and the typed
`is_init_capture` flag, preserving initialization independently of whether the
source writes an init-capture.  The typed `is_direct_initialized` flag tells an
init-capture written as `x(value)` or `x{value}` from `x = value`.

The format requires `is_elidable` and `elision_permitted` on constructor
initializers, preserving eligibility separately from the frontend's elision
policy. Elidable initializers retain their selected constructor, owned argument
and written delimiter form. Readers reject permission without eligibility,
independent constructor names, contradictory delimiters and incomplete elidable
operands before publication. Source files also require their typed `standard`
and `gnu_standard` fields; replacement files preserve the frontend's language
mode independently of the stored driver arguments.

The format requires `allocation_implicit_argument_count` and
`array_bound_is_implicit` on `SgNewExp`. Allocation calls retain their exact
operator declaration independently of constructor initialization; placement
arguments follow the exact implicit argument count (1 through 3): the size,
optional type identity and optional alignment arguments.

Source-syntax, `SgAutoType` and `typeof(type)` descriptors carry positive `source_type_identity` values:
repeated identities restore the same type and owned selectors, while distinct
identities remain distinct even when their descriptors otherwise match.
Contradictory descriptors for one identity are rejected before publication.

The format stores `SgOmpUsesAllocatorsClause` definitions solely through the
`uses_allocators_defination` edges. Reconstruction validates the recorded child
ownership.

The format requires `SgTemplateType.is_pack_substitution`, distinguishing an
empty replacement pack from an ordinary parameter use. A substitution has exact
parameter coordinates and source identity and cannot also be a source pack
expansion. `substitution_arguments` records distinct owned type-argument node
IDs; their typed dependencies are reconstructed before the substitution is
published.

This is a text interchange format for Sage AST state. It is not a DOT graph
dump, an inspection-only summary, or a best-effort cache.

## Enabling Checkpoints

Use either command-line options or environment variables:

```text
-rex:ast-json-checkpoint=<checkpoint>
-rex:ast-json-dir=<directory>
-rex:ast-json-threads=<number>
```

```text
REX_AST_JSON_CHECKPOINT=<checkpoint>
REX_AST_JSON_DIR=<directory>
REX_AST_JSON_THREADS=<number>
```

Supported checkpoint names are:

- `pre-omp-construction`
- `post-omp-construction`
- `post-omp-lowering`
- `all`

`all` runs every checkpoint that is reached by the current compiler invocation.
The JSON files are written under the selected directory with names based on the
checkpoint, input basename, source-path hash, compiler process id, and
checkpoint sequence number. Files are first written to a per-process temporary
file and then published with `rename`, so concurrent compiler invocations
sharing one checkpoint directory cannot observe partial JSON or overwrite each
other's active checkpoint files.

## Threads

Checkpoints use as many threads as the computer has processors, but at most
eight, unless the options select another number. The result doesn't depend on
it: the same JSON, the same AST, and for a broken file the same diagnostic.

Threads share these steps, each with its own part of the nodes:

- writing nodes as JSON, after one thread has collected and numbered them;
- reading the records of nodes and checking the fields of each one.

Sage's memory pools, type tables, symbol tables and caches are made for one
thread, so one thread collects the nodes, creates the restored ones and connects
them. While several threads work the AST is read-only: `SgNode::ReadOnlyScope`
stops the compiler, also with a single thread, if a node is created or deleted
or a computed name or type is stored in a cache. A function that is called for a
part may write only to objects of its own.

## File Contract

Explicit `roundTripSourceFile` calls always reconstruct the graph. Automatic
compiler checkpoints consult `checkpointEnabled` before calling it.

The format preserves the owned include tree, materialized header wrappers and
resolved directive references. Each directive reference names its exact located
owner and attachment index. Missing records, wrong node types and conflicting
ownership are rejected while constructing the private checkpoint graph. Header
wrappers borrow their translation unit's global scope; readers and native
copying preserve that reference without changing the scope's structural owner.

The format requires is_non_odr_use on SgNonrealRefExp. The flag preserves
Clang's per-use storage classification for explicit variable-template
references; true requires an exact resolved variable target. Both readers reject
absent, mistyped or inconsistent state before reference allocation.

Both readers construct case range bounds from their typed operands, including
explicit syntactic-absence expressions.

IF statements require the integer `if_statement_kind`: 0 ordinary, 1 constexpr,
2 consteval and 3 negated consteval. Consteval IF owns compound bodies and no
condition statement. Only constexpr IF may have a known stored constexpr
selection.

Functions require the integer `constexpr_specifier`: 0 unspecified, 1 constexpr
and 2 consteval. This field also applies to external function records.

The format has typed value payloads for signed/wide/UTF character literals and
half/bfloat/float32/float64 literals. Character values use range-checked
integers; floating values preserve their native storage bits. Spelling remains a
separate source field.

The value domain of SgCharVal is int64_t, preserving multicharacter and unsigned
UTF8 values. Its literal_type remains the exact semantic type.

The format preserves the frontend's typed enum promotion_type separately from
the written/semantic underlying type. Both readers require the property before
enum allocation; null denotes a declaration without a resolved promotion type.
Arithmetic consumers reject missing or scoped enum promotions instead of using
the storage type.

The value domain of SgWcharVal is int64_t; the format requires is_unsigned in
each target ABI scalar layout. Wide/UTF character and half/bfloat layouts come
from the frontend's target. Source-file construction validates ABI data before
allocation.

Checkpoint files have this top-level shape:

```json
{
  "format": "rex-sage-ast-json",
  "root_id": 1,
  "project_files_id": 0,
  "root_kind": "SgSourceFile",
  "node_count": 0,
  "metadata": {},
  "nodes": []
}
```

Required top-level fields:

- `format`: format marker. Readers reject anything except
  `rex-sage-ast-json`.
- `root_id`: node id of the reconstructed root.
- `root_kind`: must be `SgSourceFile`.
- `node_count`: must equal the number of entries in `nodes`.
- `metadata`: source-file and checkpoint state.
- `nodes`: deterministic node table.

File-info records carry both the stored `raw_file_id` and the classified
`file_id`. The reader requires both and checks them against the registered
filename and classification flags.

`metadata` records the checkpoint name, root source and output file names, and
the dense `Sg_File_Info` file-id table. Each `SgSourceFile` node owns its command
line, include/dependency ownership paths, language and backend settings, OpenMP
and OpenACC flags, preprocessing completion, and token state in `properties`.

The format includes the exact `frontendExternalFileList` graph of imported
module ASTs, including nested module dependencies. These files remain
non-lexical, non-output children. Native copying preserves their exact
source-file ownership and independent module trees. Component symbols and their
class types refer to collected node identities. Reconstruction creates fresh
module ASTs; replacement never substitutes the old files or summary declarations
for the reconstructed graph. An absent or empty source command line is invalid.

Each `nodes` entry has this required shape:

```json
{
  "id": 1,
  "kind": "SgSourceFile",
  "variant": 0,
  "flags": {},
  "location": {},
  "properties": {},
  "edges": []
}
```

Node ids are stable within one JSON file. When a reconstructed node is
serialized again during validation, preserved ids are reused so the canonical
comparison can detect real AST drift instead of allocator-order drift.

Function declarations require an exact serialized parameter-list edge,
function type, return type, and semantic scope. External redeclaration records
also state whether their scope and parent come from a collected node or from
the in-boundary redeclaration owner; readers reject a missing or contradictory
context instead of attaching a detached peer heuristically. Auxiliary
declarations must have one exact auxiliary-list parent and lexical scope and
must not also occur in the scope's source-emission statement list.

Function type descriptions require `source_argument_list` (zero when absent)
and `source_trailing_return`. Written prototypes retain their argument-list
container as a node record owning the exact parameter list and parameter scope.
Canonical function types cannot own source prototypes or trailing-return syntax.

`SgStringVal` records require the semantic `value` plus the complete literal
surface contract: lexical `literal_encoding` (`ordinary`, `wide`, `utf8`,
`utf16`, or `utf32` by enum value), `cxx_unevaluated`, `string_delimiter`,
`is_raw_string`, `raw_string_delimiter`, and `raw_string_payload`. The lexical
encoding remains exact even when Clang normalizes an unevaluated literal to its
ordinary semantic kind. Raw delimiter and payload fields must be present even
for a non-raw literal, where both must be empty. Readers reject missing fields,
invalid encodings, and inconsistent raw-string state instead of guessing a
source spelling.

## Node Records

`kind` is the Sage class name used by the deserializer to construct the node.
Unsupported node kinds are hard errors.

`variant` stores the Sage variant tag as a consistency check.

`flags` records transformation state and surrounding-whitespace transformation
state.

`location` contains `start` and `end` source positions. A present file-info
object records filename, raw and physical filenames, file ids, line and column
coordinates, source sequence number, physical file occurrence identity,
physical/source file-id relationships, and
the Sage file-info classification flags, including compiler-generated,
transformation, output-in-code-generation, shared, frontend-specific,
source-position-unavailable, comment/directive, token, default-argument, and
implicit-cast state.

`properties` contains node-specific scalar state and structured references,
including:

- source-file language and backend fields;
- declaration modifiers, nested declaration type modifiers, linkage, storage,
  access, GNU extension fields, and name-qualification state;
- using-declaration source identity, including the exact terminal token
  sequence and whether the declaration inherits constructors;
- expression values, lvalue/parenthesization state, expression types, symbol
  references, operator syntax, and type syntax;
- `SgSourceFile::token_list` as explicit `SgToken` nodes, including token
  lexeme text and classification codes, because token-list entries are not
  guaranteed to appear through ordinary Sage subtree traversal;
- scope symbol tables, including lookup-preferred symbol entries;
- type records for pointer, reference, array, modifier, class, typedef, enum,
  label, function, member-function, template, decltype, and related Sage types;
- AST attributes selected by the serializer;
- preprocessing attachment records, including full structured file-info objects
  for each attached comment/directive;
- typed structural OpenMP/OpenACC payloads for array sections, iterator
  definitions, mapper clauses, uses-allocators clauses, target-data policies,
  and lowering.

Structured references use node ids for in-file Sage nodes. References to
required nodes that were not collected are serialization errors unless the
relationship is represented by one of the explicit external-record contracts
below.

`edges` is the child/reference edge table for the node. Each edge has:

```json
{
  "field": "declarations",
  "index": 0,
  "target": 2
}
```

The deserializer restores these edges by field name and index, then rebuilds
parent links, scopes, declarations, symbol tables, type links, source-file
state, and checkpoint-specific auxiliary state.

## External Records

Some required Sage relationships point to declarations that are intentionally
outside the serialized source-file subtree. These are represented as structured
external records, not pointer text.

External declaration records currently cover runtime functions and
class declarations used by required Sage state. Function records require a
non-empty `source_file`. Detached external function peers use the active
checkpoint source file as their source domain when no explicit external-source
marker or enclosing `SgSourceFile` exists. Function records include:

- declaration source position;
- parameter-list source position;
- function type and return type;
- nested parameter-scope declarations such as initialized names;
- parameter-scope symbol tables, including variable and alias symbol entries.

The records of external declarations have identity references for uncollected
`firstNondefiningDeclaration` and `definingDeclaration` peers.

The format preserves external functions' typed CUDA launch-bounds expressions.
The inline reader attaches them before publishing the declaration and rejects
missing fields, unknown types and borrowed operands that already have an owner.
Loaded declarations must retain the exact recorded expression.

The format preserves GNU asm statements and operands during owned construction.
`asm_constraint` carries Clang-validated capabilities, immediate restrictions,
output bounds and the exact tied-output index. `asm_modifiers` carries the
operand role; `name` and constraint spelling preserve written syntax. Both
expression readers require the complete typed payload before allocating an
operand. The graph reader constructs statements only after their exclusive
operands exist, rejecting invalid output order and ties before statement
allocation. No constraint is inferred from source strings during reconstruction.

The format represents external function parameter-scope ownership once. A
collected `SgFunctionDeclaration` may have `functionParameterScope` owned by an
external first-nondefining or defining declaration peer. In that case, the
generated `functionParameterScope` edge is omitted only with the checked
`external_function_parameter_scope_owner` enum: 1 selects the first-nondefining
peer and 2 the defining peer. The scope payload belongs to that external
declaration alone. The reader rejects conflicting local/external owners before
AST allocation. A private external scope exists before its parameters are
constructed.

Serialized symbol lookup preference is a strict reconstruction contract for
duplicate symbol-table lookup groups. For each supported Sage lookup category,
such as variable, class, typedef, label, namespace, or function, deserialization
must construct the `SgSymbolTable` so that Sage's own lookup API returns the
entry marked `lookup_preferred`. Duplicate groups are enforced during
symbol-table reconstruction and then validated; a mismatch is a hard
deserialization error.

`SgSourceFile::token_list` entries are serialized as `SgToken` nodes with stable
`token_list` edges from the owning source file. External function records with
an empty `source_file` are rejected while writing or reading JSON.

The format stores the source file's exact token-to-node map, including
whitespace intervals, shared mapping identity, and associated-node order. The
reader rejects missing nodes, invalid intervals, duplicate entries, and broken
mapping aliases instead of regenerating this state heuristically.

Every serialized scalar field is mandatory. The reader rejects missing or null
state instead of substituting defaults from constructors.

Type identity and reconstruction are defined only by explicit type structure and
declaration edges. The canonical round-trip comparison includes declaration
identities, parent and scope edges, and preprocessing order.

The format requires `is_braced_initialized` on every `SgInitializer`, preserving
the semantic distinction between brace- and parenthesis-initialization across
checkpoint reconstruction.

Comma-separated source-declaration identity and declarator index are required
properties of every `SgDeclarationStatement`. Readers and writers reject an
index without a group identity, and checkpoint round trips preserve the metadata
used by token mapping and structural unparsing.

OpenMP clause and variable-list ownership is structural. `SgOmpClauseStatement`,
`SgOmpClauseBodyStatement`, and `SgOmpGroupprivateStatement` records require one
`clause_list` edge to an `SgOmpClauseList`; clause edges belong only to that
wrapper. `SgOmpFlushStatement` and `SgOmpAllocateStatement` records require one
`variable_list` edge to an `SgExprListExp`; expression edges belong only to that
wrapper. Each wrapper's required parent edge must identify the owning statement,
and each contained clause or expression is parented to the wrapper. Flattened
statement-level `clauses` or `variables` edges are not accepted.

Every `token_mappings` record carries required nonnegative half-open
`*_begin`/`*_end` boundaries; the leading and trailing intervals must be
adjacent to the required core interval, and an empty else interval is anchored
at the core end. Template and OpenMP source identity is explicit:

- every `SgTemplateArgument` record requires nullable `source_spelled_type`
  alongside its canonical semantic `type`; a present source type is the exact
  alias/qualification surface emitted by the unparser;
- every type and template-template `SgTemplateParameter` requires an explicit
  `class` or `typename` keyword value, while non-type parameters require the
  no-keyword value;
- source-spelled class and variable template declaration surfaces persist their
  ordered `source_spelled_template_headers`, and variable surfaces additionally
  require nullable `source_spelled_template_owner_type`;
- every `SgRequiresExpr` owns its optional local parameter list and a required
  ordered requirement list containing only typed `SgSimpleRequirement`,
  `SgTypeRequirement`, `SgCompoundRequirement`, or `SgNestedRequirement`
  nodes; no source-text requires-expression representation is accepted;
- every `SgOmpDeclareSimdStatement` requires its exact function-reference edge
  and nonnegative semantic variant ordinal; and
- every `SgOmpDeclareVariantStatement` requires distinct exact base- and
  variant-function-reference edges plus its nonnegative semantic variant
  ordinal.

The format requires every `SgUsingDeclarationStatement` to carry its exact
`source_terminal_name` and `is_inheriting_constructor` state. The terminal may
be empty only for a synthesized declaration without a source surface; readers
never derive it from a semantic declaration or template-specialization name.
The `named_scope` edge leads to the class or namespace that the source names,
unless it depends on a template parameter.

Function and auxiliary-declaration ownership is exact: function records require
their parameter list, function and return types, and semantic scope; external
redeclarations record their collected or in-boundary owner; and auxiliary
declarations have one structural auxiliary-list parent. It also requires the
complete `SgStringVal` encoding, delimiter, raw-delimiter, and raw-payload
surface instead of reconstructing literal spelling.

Every expression requires `semantic_wrapper_mask`, every `SgArrowExp` requires
`arrow_emission_role`, and every `SgFunctionCallExp` requires `source_syntax` to
distinguish a source call from a semantic implicit-conversion wrapper.

The format requires each namespace source fragment to identify whether it is
source-spelled or canonical-generated, and every literal value to identify
source-spelled versus canonical-generated spelling. It also preserves
function-name macro parenthesization and typed source/generated C++ pragma
payloads. Function calls additionally require the exact operator surface,
member/nonmember callee form, per-argument source/semantic roles, and
user-defined-literal suffix. UDL lexical operands and per-token suffix
occurrences are serialized separately from the literal-operator's semantic
argument list, including concatenated string literals; readers reject missing,
out-of-range, contradictory, or cross-owned operator metadata. Every
`SgEmptyDeclaration` also requires its immutable lexical role: a source-owned
semicolon, a preprocessing-only anchor, or a zero-width source replacement.
Readers never infer that role from output flags, attached directives, or token
mappings.

The format requires every `SgDeclarationStatement` to carry a nullable
`translation_unit_source_order`: `null` means that no ordered token producer
exists, while a positive integer no greater than `UINT_MAX` is the producer's
exact final-expanded-token ordinal. The field accepts at most one producer
initialization and is then immutable; it is the single ordering authority for
mixed declaration lists across physical files. External function and class
objects are semantic surrogate records rather than collected lexical
declarations, so their required order is exactly `null` even when the referenced
declaration originated in source.

`SgOmpAbsentClause` and `SgOmpContainsClause` are no expression clauses. Each
requires a nonempty immutable `directive_kinds` array containing only typed
OpenMP directive grammar terminals in source order. Readers and writers reject
unknown, empty, or duplicate entries; no expression list or directive-name
string is accepted.

The format requires every `SgSourceFile` to identify the translation unit's
exact canonical target `size_t` type. C and C++ `sizeof` and `alignof`
expressions retain their frontend-provided result types, while detached
transformation builders must receive an explicit result type. Readers reject a
missing or noncanonical target-size contract instead of reconstructing it from
process-global language or address-size modes.

The format requires every `SgOmpClause` to carry a nullable
`combined_source_order`. Clauses attached to a combined directive receive one
unique nonnegative ordinal across all constituent directive clause lists;
ordinary clauses use `null`. Readers reject missing, negative, out-of-range,
duplicate, or partially reconstructed ordering state rather than inferring an
order from list grouping. OpenMP declare-simd and declare-variant targets are
reconstructed atomically from their exact declaration references and typed
`size_t` ordinals; unresolved or inconsistent target records are rejected.

A class definition has a list `source_member_roles`. It is empty, or it tells
for each member whether the class itself (0) or an `#include` in its body (1)
writes it. Readers reject other values and lists of another length.

The format requires every `SgInitializedName` to carry a typed
`enum_constant_source_ownership` role. Enum constants identify whether their
spelling belongs to the enum body, an included physical source, or a
semantic-only auxiliary declaration; all other initialized names use the
unclassified role. Every `SgEnumDeclaration` also records independently whether
its semantic `field_type` was written as an enum base. Readers reject missing,
out-of-range, or structurally inconsistent roles and reject a source-spelled
enum base without its exact semantic type. The format also requires
`enum_constant_value`: a signed 64-bit storage value for enumerators (unsigned
values preserve their bits), and `null` for other initialized names. It stores
the frontend's evaluated value independently of whether an initializer was
written. Readers bind it before publication and reject disagreement with the
enum role. The format records each enum declaration's canonical type owner as a
node ID. The reader binds that typed identity before decoding dependent types.

Every cast records its exact source cast form, semantic conversion kind, value
category, and ordered base-conversion path. Readers reject unsupported cast
forms, invalid enum values, unknown base types, and combinations that do not
satisfy the cast's semantic invariants instead of reconstructing conversion
meaning during unparsing or analysis.

The format requires every `SgInitializedName` to carry its typed
`preinitialization` role. Entries structurally owned by an
`SgCtorInitializerList` must identify a virtual base, nonvirtual base, data
member, or delegating constructor; every other initialized name must use the
unknown/non-preinitializer role. Readers reject missing, out-of-range, and
structurally inconsistent roles instead of reconstructing them from names or
types during unparsing.

The format requires both `is_parameter_pack` and `is_pack_element` booleans on
ordinary and external `SgInitializedName` records. Construction restores the
exact pack roles used by C++ emission. The parameter's display name and
enclosing template parameter record are not substitutes for either required
field. Variable declarations also record the required `is_constexpr` bit
independently of the explicit source type, including external variable
declarations.

The format requires every `SgSourceFile` to preserve `skip_unparse`. Semantic
input files therefore remain non-emitting after checkpoint reconstruction
instead of entering the backend file list as source outputs.

The format preserves the exact source qualification of every base-type-specifier
through required `SgBaseClass` provenance, global-qualification, and ordered
qualifier-token fields. Reconstruction rejects qualifier components without
source provenance instead of recomputing a different name from auxiliary
semantic scopes during unparsing.

The format requires every class, function, and variable declaration to preserve
its specialization category. Reconstruction validates the complete redeclaration
family before creating declaration-owned types and again after identity
restoration, so a malformed specialization cannot collide with an unrelated
canonical type or be repaired during unparsing.

The format requires every coordinate-identified `SgTemplateType` to preserve one
canonical source identity.  The identity records the exact macro-aware expansion
and spelling coordinates of the owning template parameter; the reader rejects a
missing, invalid, or conflicting identity instead of merging unrelated
parameters that happen to share a name or semantic position.

External function declaration symbol bases belong to an isolated semantic
scope through `SgAuxiliaryDeclarationList`; they are never attached to a live
source scope. This keeps lookup ownership exact without making an external
declaration a structural child of a user source subtree.

## Determinism And Validation

Serialization is deterministic for the supported checkpoint surface. The
writer orders ordinary AST nodes by traversal and auxiliary nodes by stable
semantic keys. Symbol-table entries carry `lookup_preferred` state for Sage
lookup categories where duplicate names can exist. During reconstruction, the
deserializer groups entries by symbol table, entry name, and lookup category,
then orders each duplicate group so the serialized preferred entry is the one
returned by Sage lookup. The final validator re-runs the lookup checks and
fails hard if any group cannot be reconstructed exactly.

Every checkpoint performs this sequence:

1. serialize the active `SgSourceFile` to JSON;
2. parse the JSON and validate the format, checkpoint name, root kind, node
   table, and required fields;
3. reconstruct a fresh `SgSourceFile`;
4. serialize the replacement and compare its JSON with the original text;
5. replace the old file in the owning `SgProject`.

The two texts must be the same. They contain no pointer values, but everything
else: node classes, the order of edges, properties, symbol targets, type shape,
source positions, attributes, and OpenMP/OpenACC side tables.

If they differ, the tool writes the reconstructed JSON next to the original one,
and the compiler fails hard.

## Ownership Notes

JSON parser state is ordinary local C++ data. `JsonValue` trees, node records,
edge records, and temporary lookup maps are owned by automatic objects or
standard containers and are destroyed when checkpoint processing exits.

Reconstructed Sage nodes are owned by normal Sage relationships, not by JSON
records. The deserializer allocates nodes, restores their child edges, parent
links, scopes, symbol tables, type links, and source-file lists, then installs
the reconstructed `SgSourceFile` into the existing `SgProject`. After
replacement, the old source file is detached from the active project file list
and later project traversals must operate on the replacement.

Symbols created while rebuilding symbol tables are owned by their
`SgSymbolTable`. The deserializer restores duplicate lookup preference by
constructing each duplicate group in deterministic lookup order and then
validating Sage's lookup API against the serialized `lookup_preferred` entry.

External declaration records restore references to runtime declarations,
modules, classes, and declaration peers that are required by the serialized
source file but live outside its structural subtree. These records are
structured identity contracts. External function symbol bases restore lookup
scope, but runtime placeholder declarations are not parented into active source
scopes, because doing so would make them structural children of the user source
and can make later lowering or copy code emit invalid declarations.

Checkpoint files are written to per-process temporary paths and published with
`rename`. On validation failure, diagnostic JSON is written next to the
checkpoint file; it is a filesystem output, not an AST owner.

## Unsupported State

Unsupported required state must be added to the format or rejected with a
diagnostic that names the node class and missing relationship. Do not serialize
required Sage relationships as unstructured text with the expectation that a
later pass will infer or repair them.

DOT graph output elsewhere in REX is useful for visual AST inspection, traversal
debugging, and parent/child-shape comparison. It is not this interchange format.
DOT output is diagnostic, address-oriented, filtered in several modes, has no
stable format, and is not deserializable into a valid Sage AST.

## More required state

The format records `project_files_id` explicitly (zero for standalone exports).
A source-file checkpoint snapshots every project input and its shared module and
type graph. Reconstruction replaces all input files together while keeping the
project and its file-list storage stable. Callers must reacquire other file
pointers after a checkpoint.

The format requires `is_modified` in node flags, including inline type-owned
expressions. Reconstruction publishes each node's recorded edit state at its
construction boundary. An explicit construction scope prevents fresh bindings
from becoming additional source edits; mutations of existing nodes and all
structural cache invalidations remain active.

The format stores SgFloatVal/SgDoubleVal numeric values in mandatory
`value_bits`: one/two unsigned 32-bit words, respectively, least-significant
first. This is IEEE binary32/binary64 data independent of host byte order. The
separate `value_string` preserves source spelling, including C++ digit
separators, and may be empty for generated or edited values. Decoding validates
every word and never derives semantics from that spelling. Signed zero,
subnormals, infinities and NaN payloads survive checkpointing.

`SgComplexVal` has no composite spelling of its own. Its precision type and
owned real/imaginary expressions carry its semantics; scalar operands retain
their own spellings. A component edit survives copying and JSON restoration
independently of the original literal text.

The format stores SgLongDoubleVal, SgFloat80Val and SgFloat128Val numeric values
as a required typed format and four least-significant-first 32-bit words in
`value_bits`. The exact source target format is independent of the host's long
double representation. Source spelling is optional syntax, never numeric input.
Readers reject unknown formats, malformed words, excess bits, noncanonical x87
encodings and mismatched fixed-width literal formats before constructing a node.

The format requires `expansion_is_modified` on macro expansion expressions. This
boolean preserves whether the typed expansion has changed since its source
spelling was bound. Construction flags are not used to infer this state. The
reader rejects missing or non-boolean values before allocating the macro node.
The boolean `uses_temporary_macro` tells that a macro in the expansion is
defined inside of a function or class, or has another definition, or none, at
the end of the file, so that other functions can't use its name.

The lexical tokens of UDL calls are SgCxxLiteralTokenList and SgCxxLiteralToken
nodes. Tokens require token_kind (numeric, character, or string) and nonempty
spelling. Semantic call arguments remain independent.

The format requires source_user_defined_literal_is_modified on UDL calls so
restoring a transformed call cannot revive stale lexical tokens.

The format represents pseudo-objects with an owned written expression, ordered
semantic evaluations, an explicit result and typed opaque-value bindings and
references. Nested pseudo-objects explicitly capture enclosing bindings. Readers
reject references before their binding and inconsistent ownership.

The format stores each complete UDL lexical token, including its written suffix,
in SgCxxLiteralToken.spelling. The call's suffix identity remains normalized; it
must not be appended to lexical tokens during emission. Per-token suffix roles
remain explicit. This preserves UCN and UTF-8 suffix forms independently,
including mixed forms in concatenated strings. Readers do not reconstruct
stripped token spellings.

### GNU typeof operand identity

`SgTypeOfType` stores exactly one JSON operand: `base_expression` for an
expression operand, or `base_type` for a type operand. Both fields together,
neither field, and an absent operand are rejected. The expression supplies its
exact semantic result type, including typed function-parameter references. No
second serialized type is reconstructed or compared after AST construction.
Readers do not infer or discard operands.

### Typed fold operators

Fold expressions store `SgFoldExpression::operator_kind_enum`. JSON records
require `operator_kind`, a closed integer enum covering the C++ fold operators;
unspecified and out-of-range values are rejected before construction.
`operator_token` string payloads are not accepted. Operator spelling is derived
from the enum for unparsing and mangling.

The format includes the initializer list in type-owned aggregate expressions.
Aggregate readers construct exact semantic/source types and owned children
before publishing the node.

The format includes exact operands for type-owned simple, compound and nested
requirements. Both readers construct these nodes only after their exclusive
operands are available.

The format records zero-width bitfield and `[[no_unique_address]]` facts as
required typed `SgVariableDefinition` booleans.

The typed symbol basis and the key of its symbol-table entry carry the name and
the alias role of a namespace symbol.
