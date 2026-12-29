# Programs with features of C23. Each one is also split into a system header and
# main(), and compiled from another directory. It returns 0 if its values are
# right.
set(C23_TESTCODES
  rex_frontend_constexpr_arrays.c
  rex_frontend_embed.c
)

rex_register_compile_source_set(REX_C23_TESTS_SOURCES ${C23_TESTCODES})

foreach(file_to_test ${C23_TESTCODES})
  get_filename_component(_name ${file_to_test} NAME_WE)
  add_test(
    NAME C23_tests_${_name}_roundtrip
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; rm -rf ${_name}; mkdir ${_name}; cd ${_name}; \
       cp ${CMAKE_CURRENT_SOURCE_DIR}/${_name}.* .; \
       mkdir elsewhere; cp ${_name}.* elsewhere; mv ${_name}.c source.c; \
       sed '/^int main/,\$d' source.c > library.h; \
       echo '#include <library.h>' > user.c; \
       sed -n '/^int main/,\$p' source.c >> user.c; \
       for input in source user elsewhere/${_name}; do \
         for mode in '' -rose:unparse_tokens -rose:unparseHeaderFiles \
             '-rex:ast-json-checkpoint=all -rex:ast-json-dir=json'; do \
           $<TARGET_FILE:testTranslator> -std=c2x -w -rose:verbose 0 \
             -isystem . \$mode \$input.c -o program; \
           ./program; \
           rm -rf program json; \
         done; \
       done"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  )
  set_tests_properties(C23_tests_${_name}_roundtrip PROPERTIES
    LABELS "rex;CFE;UNPARSER;ASTJSON;C23_tests")
endforeach()

rex_verify_compile_test_source_coverage(
  DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  PROPERTIES REX_C23_TESTS_SOURCES
)
