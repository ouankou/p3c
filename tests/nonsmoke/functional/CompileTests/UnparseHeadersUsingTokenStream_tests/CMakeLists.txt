set(TestUnparseHeadersUsingTokens_SRCS
    TestUnparseHeadersUsingTokens.C
    UnparseHeadersTransformVisitorUsingTokens.C)

set(whiteSpaceTransformation_SRCS
    whiteSpaceTransformation.C)

add_executable(TestUnparseHeadersUsingTokens ${TestUnparseHeadersUsingTokens_SRCS})
target_link_libraries(TestUnparseHeadersUsingTokens ROSE_DLL ${link_with_libraries} )

add_executable(whiteSpaceTransformation ${whiteSpaceTransformation_SRCS})
target_link_libraries(whiteSpaceTransformation ROSE_DLL ${link_with_libraries} )

add_executable(transformVariable transformVariable.C)
target_link_libraries(transformVariable ROSE_DLL ${link_with_libraries})

add_executable(rex_unparser_token_new_statements_translator
  rex_unparser_token_new_statements_translator.C)
target_link_libraries(rex_unparser_token_new_statements_translator
  ROSE_DLL ${link_with_libraries})

set(_rth ${CMAKE_SOURCE_DIR}/scripts/rth_run.pl)
set(_rose_switches "-w -rose:verbose 0 -rose:unparseHeaderFiles -rose:unparse_tokens")
set(_hdr_root_switches "-rose:unparseHeaderFilesRootFolder unparsedHeaders")

set(_specimens
  test0 test1 test2 test3 test4 test5 test6 test7 test8 test9 test10 test11
  test12 test13 test14 test15 test16 test17 test18 test19 test21 test22)

foreach(spec IN LISTS _specimens)
  set(_fixture "unparse_tokens_${spec}_clean_tree")

  add_test(
    NAME unparse_tokens_prepare_${spec}
    COMMAND /bin/sh -c
      "rm -rf \"${CMAKE_CURRENT_BINARY_DIR}/${spec}\" && mkdir -p \"${CMAKE_CURRENT_BINARY_DIR}/${spec}\""
  )

  add_test(
    NAME unparse_tokens_${spec}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${_rth}
      srcdir=${CMAKE_CURRENT_SOURCE_DIR}
      blddir=${CMAKE_CURRENT_BINARY_DIR}
      "ROSE_SWITCHES=${_rose_switches}"
      "HDR_ROOT_SWITCHES=${_hdr_root_switches}"
      "TEST_UNPARSE_HEADERS_USING_TOKENS=$<TARGET_FILE:TestUnparseHeadersUsingTokens>"
      "WHITE_SPACE_TRANSFORMATION=$<TARGET_FILE:whiteSpaceTransformation>"
      ${CMAKE_CURRENT_SOURCE_DIR}/${spec}/config
      ${spec}.passed
  )

  set_tests_properties(unparse_tokens_prepare_${spec}
    PROPERTIES
      FIXTURES_SETUP ${_fixture}
      LABELS UNPARSEHEADERTOKEN)
  set_tests_properties(unparse_tokens_${spec}
    PROPERTIES
      DEPENDS unparse_tokens_prepare_${spec}
      FIXTURES_REQUIRED ${_fixture}
      LABELS UNPARSEHEADERTOKEN)
endforeach()

add_test(
  NAME unparse_tokens_transformVariable
  COMMAND transformVariable -rose:unparse_tokens -c ${CMAKE_CURRENT_SOURCE_DIR}/badInput.c
)

add_test(
  NAME unparse_tokens_transformVariable2
  COMMAND transformVariable -rose:unparse_tokens -c ${CMAKE_CURRENT_SOURCE_DIR}/badInput2.c
)

# The text after a scope's last statement, up to the scope's end, is emitted
# exactly once when the AST prints that statement, in the source file and in an
# unparsed header, with and without header unparsing.
set(_trailing_boundary_name rex_unparser_token_trailing_boundary)
set(_trailing_boundary_dir ${CMAKE_CURRENT_BINARY_DIR}/${_trailing_boundary_name})
add_test(
  NAME ${_trailing_boundary_name}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; rm -rf ${_trailing_boundary_dir}; mkdir -p ${_trailing_boundary_dir}; cd ${_trailing_boundary_dir}; \
     check() { test \"\$(grep -Fc \"\$2\" \"\$1\")\" -eq \"\$3\" || { echo \"\$1: expected \$3 of '\$2'\"; exit 1; }; }; \
     \"$<TARGET_FILE:TestUnparseHeadersUsingTokens>\" -w -rose:verbose 0 -rose:unparse_tokens -rose:output source_only.C -c ${CMAKE_CURRENT_SOURCE_DIR}/${_trailing_boundary_name}.C; \
     \"$<TARGET_FILE:TestUnparseHeadersUsingTokens>\" ${_rose_switches} -rose:unparseHeaderFilesRootFolder headers -rose:output with_headers.C -c ${CMAKE_CURRENT_SOURCE_DIR}/${_trailing_boundary_name}.C; \
     for output in source_only.C with_headers.C; do \
       check \$output _rename_me_renamed 3; \
       for marker in 'namespace tail marker' 'empty namespace marker' 'block same-line marker' '#if 0' g_dead_marker '#endif' 'file tail marker'; do \
         check \$output \"\$marker\" 1; \
       done; \
     done; \
     check headers/${_trailing_boundary_name}.h _rename_me_renamed 1; \
     check headers/${_trailing_boundary_name}.h 'header tail marker' 1"
)
set_tests_properties(${_trailing_boundary_name} PROPERTIES
  LABELS "rex;UNPARSER;TOKEN_STREAM")

# A change inside a lambda is printed from the AST, in the main file and in a
# header, and the statements around it keep their tokens.
set(_lambda_name rex_unparser_lambda_token_frontier)
set(_lambda_dir ${CMAKE_CURRENT_BINARY_DIR}/${_lambda_name})
add_test(
  NAME ${_lambda_name}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; rm -rf ${_lambda_dir}; mkdir -p ${_lambda_dir}; cd ${_lambda_dir}; \
     check() { test \"\$(grep -Fc \"\$2\" \"\$1\")\" -eq \"\$3\" || { echo \"\$1: expected \$3 of '\$2'\"; exit 1; }; }; \
     tool=\"$<TARGET_FILE:TestUnparseHeadersUsingTokens>\"; input=${CMAKE_CURRENT_SOURCE_DIR}/${_lambda_name}.C; \
     \$tool -w -rose:verbose 0 -rose:unparse_tokens -rose:output source_only.C -c \$input; \
     \$tool ${_rose_switches} -rose:unparseHeaderFilesRootFolder headers -rose:output with_headers.C -c \$input; \
     \$tool -w -rose:verbose 0 -rose:unparseHeaderFiles -rose:unparseHeaderFilesRootFolder ast_headers -rose:output ast_only.C -c \$input; \
     for output in source_only.C with_headers.C ast_only.C; do \
       for name in b n i g; do check \$output \"int \${name}_rename_me_renamed\" 1; done; \
     done; \
     for output in source_only.C with_headers.C; do \
       check \$output 'int   k' 1; check \$output 'int   g' 1; check \$output 'int   before' 1; check \$output 'return   change' 2; \
       for marker in unchanged before global; do check \$output \"// \$marker marker\" 1; done; \
     done; \
     for header in headers ast_headers; do check \$header/${_lambda_name}.h 'int h_rename_me_renamed' 1; done; \
     for text in 'int   h_kept' 'int   h_before' 'return   change' 'header unchanged marker' 'header before marker'; do \
       check headers/${_lambda_name}.h \"\$text\" 1; \
     done"
)
set_tests_properties(${_lambda_name} PROPERTIES
  LABELS "rex;UNPARSER;TOKEN_STREAM")

# Declarations in front of changed statements keep their semicolons.
set(_semicolons_name rex_unparser_declaration_semicolons)
set(_semicolons_dir ${CMAKE_CURRENT_BINARY_DIR}/${_semicolons_name})
add_test(
  NAME ${_semicolons_name}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; rm -rf ${_semicolons_dir}; mkdir -p ${_semicolons_dir}; cd ${_semicolons_dir}; \
     input=${CMAKE_CURRENT_SOURCE_DIR}/${_semicolons_name}; \
     tool=\"$<TARGET_FILE:TestUnparseHeadersUsingTokens>\"; \
     for suffix in C h; do sed 's/[a-z]_rename_me/&_renamed/g' \$input.\$suffix > expected.\$suffix; done; \
     \$tool -w -rose:verbose 0 -rose:unparse_tokens -rose:output source_only.C -c \$input.C; \
     \$tool ${_rose_switches} -rose:unparseHeaderFilesRootFolder headers -rose:output with_headers.C -c \$input.C; \
     diff -bB expected.C source_only.C; \
     sed 's@#include \"@&headers/@' expected.C | diff -bB - with_headers.C; \
     diff -bB expected.h headers/${_semicolons_name}.h"
)
set_tests_properties(${_semicolons_name} PROPERTIES
  LABELS "rex;UNPARSER;TOKEN_STREAM")

# A changed header with implicit nodes and explicit instantiations.
set(_implicit_name rex_unparser_implicit_header_nodes)
set(_implicit_dir ${CMAKE_CURRENT_BINARY_DIR}/${_implicit_name})
add_test(
  NAME ${_implicit_name}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; rm -rf ${_implicit_dir}; mkdir -p ${_implicit_dir}; cd ${_implicit_dir}; \
     check() { test \"\$(grep -Fc \"\$2\" \"\$1\")\" -eq \"\$3\" || { echo \"\$1: expected \$3 of '\$2'\"; exit 1; }; }; \
     tool=\"$<TARGET_FILE:TestUnparseHeadersUsingTokens>\"; input=${CMAKE_CURRENT_SOURCE_DIR}/${_implicit_name}.C; \
     \$tool ${_rose_switches} -rose:unparseHeaderFilesRootFolder headers -rose:output with_headers.C -c \$input; \
     \$tool -w -rose:verbose 0 -rose:unparseHeaderFiles -rose:unparseHeaderFilesRootFolder ast_headers -rose:output ast_only.C -c \$input; \
     for header in headers ast_headers; do \
       for text in 'int h_rename_me_renamed' 'template int g(int' 'template int v<char>;' 'header marker'; do \
         check \$header/${_implicit_name}.h \"\$text\" 1; \
       done; \
     done; \
     for text in 'extern template struct S<int>;' 'template struct S<long>;' 'int   operator()()' 'int   before'; do \
       check headers/${_implicit_name}.h \"\$text\" 1; \
     done"
)
set_tests_properties(${_implicit_name} PROPERTIES
  LABELS "rex;UNPARSER;TOKEN_STREAM")

# Comments, directives and white space around changed statements stay as they
# are: the output is the input with the new names, in the source file and in a
# header.
set(_gaps_name rex_unparser_token_gaps)
set(_gaps_dir ${CMAKE_CURRENT_BINARY_DIR}/${_gaps_name})
add_test(
  NAME ${_gaps_name}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; rm -rf ${_gaps_dir}; mkdir -p ${_gaps_dir}; cd ${_gaps_dir}; \
     input=${CMAKE_CURRENT_SOURCE_DIR}/${_gaps_name}; \
     tool=\"$<TARGET_FILE:TestUnparseHeadersUsingTokens>\"; \
     for suffix in C h; do sed 's/_rename_me/&_renamed/' \$input.\$suffix > expected.\$suffix; done; \
     \$tool -w -rose:verbose 0 -rose:unparse_tokens -rose:output source_only.C -c \$input.C; \
     \$tool ${_rose_switches} -rose:unparseHeaderFilesRootFolder headers -rose:output with_headers.C -c \$input.C; \
     diff expected.C source_only.C; \
     sed 's@#include \"@&headers/@' expected.C | diff - with_headers.C; \
     diff expected.h headers/${_gaps_name}.h"
)
set_tests_properties(${_gaps_name} PROPERTIES
  LABELS "rex;UNPARSER;TOKEN_STREAM")

# New statements at the begin and the end of scopes that keep their tokens
set(_new_name rex_unparser_token_new_statements)
set(_new_dir ${CMAKE_CURRENT_BINARY_DIR}/${_new_name})
add_test(
  NAME ${_new_name}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; rm -rf ${_new_dir}; mkdir -p ${_new_dir}; cd ${_new_dir}; \
     input=${CMAKE_CURRENT_SOURCE_DIR}/${_new_name}; \
     \"$<TARGET_FILE:rex_unparser_token_new_statements_translator>\" -w -rose:verbose 0 -rose:unparse_tokens -rose:output output.C -c \$input.C; \
     diff \${input}_reference.C output.C"
)
set_tests_properties(${_new_name} PROPERTIES
  LABELS "rex;UNPARSER;TOKEN_STREAM")
