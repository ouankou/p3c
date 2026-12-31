add_executable(rex_openacc_typed_integration
  rex_openacc_typed_integration.cpp)
target_link_libraries(rex_openacc_typed_integration
  ROSE_DLL ${link_with_libraries})

set(_rex_openacc_flags
  -rose:openacc:ast_only
  -rose:verbose 0
  -rose:skipfinalCompileStep)
add_test(
  NAME OpenACC_rex_typed_supported_conversion_session_isolation
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND $<TARGET_FILE:rex_openacc_typed_integration>
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_session_first.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_session_second.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_wait_forms.c)
set_tests_properties(OpenACC_rex_typed_supported_conversion_session_isolation
  PROPERTIES LABELS "OpenACC;rex;typed")

add_test(
  NAME OpenACC_rex_ast_json_roundtrip
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND $<TARGET_FILE:rex_openacc_typed_integration>
    --roundtrip
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_session_first.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_session_second.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_wait_forms.c)
set_tests_properties(OpenACC_rex_ast_json_roundtrip
  PROPERTIES LABELS "OpenACC;ASTJSON;rex;typed")

add_executable(rex_openacc_expressions_translator
  rex_openacc_expressions_translator.cpp)
target_link_libraries(rex_openacc_expressions_translator
  ROSE_DLL ${link_with_libraries})
foreach(_rex_openacc_language IN ITEMS c cpp)
  if(_rex_openacc_language STREQUAL "c")
    set(_rex_openacc_standard -std=c23)
  else()
    set(_rex_openacc_standard -std=c++17)
  endif()
  foreach(_rex_openacc_input IN ITEMS expressions types)
    set(_rex_openacc_test
      OpenACC_rex_${_rex_openacc_input}_${_rex_openacc_language})
    add_test(
      NAME ${_rex_openacc_test}
      WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
      COMMAND $<TARGET_FILE:rex_openacc_expressions_translator>
        ${_rex_openacc_flags}
        ${_rex_openacc_standard}
        -c
        ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_${_rex_openacc_input}.${_rex_openacc_language})
    set_tests_properties(${_rex_openacc_test}
      PROPERTIES LABELS "OpenACC;rex;typed")
  endforeach()
endforeach()
unset(_rex_openacc_input)
unset(_rex_openacc_test)
unset(_rex_openacc_language)
unset(_rex_openacc_standard)
add_test(
  NAME OpenACC_rex_macros
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND $<TARGET_FILE:rex_openacc_expressions_translator>
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_macros.c)
set_tests_properties(OpenACC_rex_macros
  PROPERTIES LABELS "OpenACC;rex;typed")
add_test(
  NAME OpenACC_rex_three_way_comparisons
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND $<TARGET_FILE:rex_openacc_expressions_translator>
    ${_rex_openacc_flags}
    -std=c++20
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_three_way_comparisons.cpp)
set_tests_properties(OpenACC_rex_three_way_comparisons
  PROPERTIES LABELS "OpenACC;rex;typed")

add_executable(rex_openacc_routine_translator
  rex_openacc_routine_translator.cpp)
target_link_libraries(rex_openacc_routine_translator
  ROSE_DLL ${link_with_libraries})
foreach(_rex_openacc_language IN ITEMS c cpp)
  foreach(_rex_openacc_output IN ITEMS ast tokens)
    set(_rex_openacc_directory
      ${CMAKE_CURRENT_BINARY_DIR}/routine_${_rex_openacc_language}_${_rex_openacc_output})
    file(MAKE_DIRECTORY ${_rex_openacc_directory})
    set(_rex_openacc_options -rose:openacc:ast_only -rose:verbose 0)
    if(_rex_openacc_output STREQUAL "tokens")
      list(APPEND _rex_openacc_options -rose:unparse_tokens)
    endif()
    add_test(
      NAME OpenACC_rex_routine_${_rex_openacc_language}_${_rex_openacc_output}
      WORKING_DIRECTORY ${_rex_openacc_directory}
      COMMAND $<TARGET_FILE:rex_openacc_routine_translator>
        ${_rex_openacc_options}
        -c
        ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_routine.${_rex_openacc_language})
    set_tests_properties(
      OpenACC_rex_routine_${_rex_openacc_language}_${_rex_openacc_output}
      PROPERTIES LABELS "OpenACC;ASTJSON;rex;typed")
  endforeach()
endforeach()
unset(_rex_openacc_directory)
unset(_rex_openacc_language)
unset(_rex_openacc_options)
unset(_rex_openacc_output)

find_program(BASH_EXECUTABLE bash)
if(NOT BASH_EXECUTABLE)
  message(FATAL_ERROR "bash not found; OpenACC hard-error tests require bash")
endif()
set(_rex_openacc_hard_error
  ${CMAKE_CURRENT_SOURCE_DIR}/run_rex_openacc_hard_error.sh)

# The output has to do the same as the source.
foreach(_rex_openacc_output IN ITEMS ast tokens)
  set(_rex_openacc_directory
    ${CMAKE_CURRENT_BINARY_DIR}/statements_${_rex_openacc_output})
  file(MAKE_DIRECTORY ${_rex_openacc_directory})
  set(_rex_openacc_options ${_rex_openacc_flags})
  if(_rex_openacc_output STREQUAL "tokens")
    list(APPEND _rex_openacc_options -rose:unparse_tokens)
  endif()
  add_test(
    NAME OpenACC_rex_statements_${_rex_openacc_output}
    WORKING_DIRECTORY ${_rex_openacc_directory}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; source=\"$1\"; shift; \"$@\" -rose:output written.c -c \"$source\"; ${ROSE_LLVM_CLANG_C_DRIVER} -w \"$source\" -o expected; ${ROSE_LLVM_CLANG_C_DRIVER} -w written.c -o actual; ./expected > expected.txt; ./actual > actual.txt; cmp expected.txt actual.txt"
      dummy ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_token_statements.c
      $<TARGET_FILE:testTranslator> ${_rex_openacc_options})
  set_tests_properties(OpenACC_rex_statements_${_rex_openacc_output}
    PROPERTIES LABELS "OpenACC;rex;typed")
endforeach()
unset(_rex_openacc_directory)
unset(_rex_openacc_options)
unset(_rex_openacc_output)

add_test(
  NAME OpenACC_rex_exact_parse_failure
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${BASH_EXECUTABLE} ${_rex_openacc_hard_error}
    rex_openacc_parse_failure.log
    "REX_ACC_AST_INVARIANT[parse]: 1:22: expected clause, found `unknown_clause`"
    --
    $<TARGET_FILE:testTranslator>
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_parse_failure.c)
set_tests_properties(OpenACC_rex_exact_parse_failure
  PROPERTIES LABELS "OpenACC;rex;typed;death")

add_test(
  NAME OpenACC_rex_clause_not_allowed_is_rejected
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${BASH_EXECUTABLE} ${_rex_openacc_hard_error}
    rex_openacc_clause_not_allowed.log
    "REX_ACC_AST_INVARIANT[parse]: 1:22: OpenACC clause Tile is not allowed on directive Parallel"
    --
    $<TARGET_FILE:testTranslator>
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_clause_not_allowed.c)
set_tests_properties(OpenACC_rex_clause_not_allowed_is_rejected
  PROPERTIES LABELS "OpenACC;rex;typed;death")

add_test(
  NAME OpenACC_rex_repeated_clause_is_rejected
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${BASH_EXECUTABLE} ${_rex_openacc_hard_error}
    rex_openacc_repeated_clause.log
    "REX_ACC_AST_INVARIANT[parse]: 1:36: OpenACC permits at most one default clause on this construct"
    --
    $<TARGET_FILE:testTranslator>
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_repeated_clause.c)
set_tests_properties(OpenACC_rex_repeated_clause_is_rejected
  PROPERTIES LABELS "OpenACC;rex;typed;death")

add_test(
  NAME OpenACC_rex_broken_rule_is_rejected
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${BASH_EXECUTABLE} ${_rex_openacc_hard_error}
    rex_openacc_broken_rule.log
    "REX_ACC_AST_INVARIANT[parse]: 1:1: OpenACC enter data and exit data require a nonempty clause list"
    --
    $<TARGET_FILE:testTranslator>
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_broken_rule.c)
set_tests_properties(OpenACC_rex_broken_rule_is_rejected
  PROPERTIES LABELS "OpenACC;rex;typed;death")

add_test(
  NAME OpenACC_rex_unsupported_semantic_payload
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${BASH_EXECUTABLE} ${_rex_openacc_hard_error}
    rex_openacc_unsupported_data_modifier.log
    "REX_ACC_AST_INVARIANT[unsupported-data-modifier]: SgAccCopyinClause cannot represent typed copyin modifiers"
    --
    $<TARGET_FILE:testTranslator>
    ${_rex_openacc_flags}
    -c
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_unsupported_data_modifier.c)
set_tests_properties(OpenACC_rex_unsupported_semantic_payload
  PROPERTIES LABELS "OpenACC;rex;typed;death")

foreach(_rex_openacc_wait_mode IN ITEMS
    queues-without-list
    empty-wait-list)
  if(_rex_openacc_wait_mode STREQUAL "queues-without-list")
    set(_rex_openacc_wait_option --reject-queues-without-list)
    set(_rex_openacc_wait_diagnostic
      "REX_UNPARSE_INVARIANT[openacc-wait]: queues keyword requires a non-empty wait list")
  else()
    set(_rex_openacc_wait_option --reject-empty-wait-list)
    set(_rex_openacc_wait_diagnostic
      "REX_UNPARSE_INVARIANT[openacc-wait]: wait list must be non-empty and owned by its SgAccWaitStatement")
  endif()
  add_test(
    NAME OpenACC_rex_reject_${_rex_openacc_wait_mode}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${BASH_EXECUTABLE} ${_rex_openacc_hard_error}
      rex_openacc_${_rex_openacc_wait_mode}.log
      "${_rex_openacc_wait_diagnostic}"
      --
      $<TARGET_FILE:rex_openacc_typed_integration>
      ${_rex_openacc_wait_option}
      ${_rex_openacc_flags}
      -c
      ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_session_first.c
      ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_session_second.c
      ${CMAKE_CURRENT_SOURCE_DIR}/rex_openacc_wait_forms.c)
  set_tests_properties(OpenACC_rex_reject_${_rex_openacc_wait_mode}
    PROPERTIES LABELS "OpenACC;rex;typed;death")
endforeach()
unset(_rex_openacc_wait_diagnostic)
unset(_rex_openacc_wait_mode)
unset(_rex_openacc_wait_option)
