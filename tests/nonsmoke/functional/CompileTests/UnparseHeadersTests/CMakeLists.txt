set(TestUnparseHeaders_SRCS
    TestUnparseHeaders.C
    UnparseHeadersTransformVisitor.C)
add_executable(TestUnparseHeaders ${TestUnparseHeaders_SRCS})
target_link_libraries(TestUnparseHeaders ROSE_DLL ${link_with_libraries} )
add_executable(rex_compiler_headers_translator
  rex_compiler_headers_translator.cpp)
target_link_libraries(rex_compiler_headers_translator
  ROSE_DLL ${link_with_libraries})

set(_rth ${CMAKE_SOURCE_DIR}/scripts/rth_run.pl)

set(_rose_switches_base "-w -rose:verbose 0 -rose:unparseHeaderFiles -c")
set(_hdr_root_switches "-rose:unparseHeaderFilesRootFolder unparsedHeaders")

function(rex_get_unparse_headers_source out_var spec)
  file(GLOB_RECURSE _source_candidates
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/${spec}"
    "${CMAKE_CURRENT_SOURCE_DIR}/${spec}/*.C"
    "${CMAKE_CURRENT_SOURCE_DIR}/${spec}/*.cxx"
    "${CMAKE_CURRENT_SOURCE_DIR}/${spec}/*.cpp")
  list(LENGTH _source_candidates _source_candidate_count)
  if(_source_candidate_count EQUAL 0)
    message(FATAL_ERROR
      "UnparseHeaders test '${spec}' does not contain a C++ source file")
  elseif(_source_candidate_count GREATER 1)
    message(FATAL_ERROR
      "UnparseHeaders test '${spec}' contains multiple C++ source files: "
      "${_source_candidates}")
  endif()
  list(GET _source_candidates 0 _source_rel)
  set(${out_var} "${_source_rel}" PARENT_SCOPE)
endfunction()

set(_test_specs
  test0 test1 test2 test3 test4 test5 test6 test7 test8 test9 test10 test11
  test12 test13 test14 test15 test18 test20 test21 test22 test23 test24
  rex_implicit_control_flow_header_plan
  rex_system_header_directive_ownership)

rex_add_clang_frontend_negative_test(
  unparse_headers_test19_frontend_negative
  UNPARSEHEADERTEST
  ${CMAKE_CURRENT_BINARY_DIR}
  test19.frontend-negative.log
  "error: template specialization requires 'template<>'"
  $<TARGET_FILE:TestUnparseHeaders>
  -w
  -rose:verbose 0
  -rose:unparseHeaderFiles
  -rose:applicationRootDirectory
  ${CMAKE_CURRENT_SOURCE_DIR}/test19
  -rose:unparseHeaderFilesRootFolder unparsedHeaders
  -c ${CMAKE_CURRENT_SOURCE_DIR}/test19/Simple19.C)

foreach(spec IN LISTS _test_specs)
  rex_get_unparse_headers_source(_source_rel ${spec})
  get_filename_component(_source_name "${_source_rel}" NAME)
  rex_get_cxx_specimen_extra_flags(_extra_frontend_flags ${_source_name})
  if(spec STREQUAL "rex_system_header_directive_ownership")
    list(APPEND _extra_frontend_flags
      -isystem ${CMAKE_CURRENT_SOURCE_DIR}/${spec}/system)
  endif()
  string(JOIN " " _extra_frontend_switches ${_extra_frontend_flags})
  set(_rose_switches
    "${_rose_switches_base} ${_extra_frontend_switches} -rose:applicationRootDirectory ${CMAKE_CURRENT_SOURCE_DIR}/${spec}")
  set(_fixture "unparse_headers_${spec}_clean_tree")

  add_test(
    NAME unparse_headers_prepare_${spec}
    COMMAND /bin/sh -c
      "rm -rf \"${CMAKE_CURRENT_BINARY_DIR}/${spec}\" \"${CMAKE_CURRENT_BINARY_DIR}/_rose_unparsed_headers_\" && \
       mkdir -p \"${CMAKE_CURRENT_BINARY_DIR}/${spec}\""
  )

  add_test(
    NAME unparse_headers_${spec}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${_rth}
      srcdir=${CMAKE_CURRENT_SOURCE_DIR}
      blddir=${CMAKE_CURRENT_BINARY_DIR}
      "ROSE_SWITCHES=${_rose_switches}"
      "HDR_ROOT_SWITCHES=${_hdr_root_switches}"
      "CXX=${CMAKE_CXX_COMPILER}"
      "TEST_UNPARSE_HEADERS=$<TARGET_FILE:TestUnparseHeaders>"
      ${CMAKE_CURRENT_SOURCE_DIR}/${spec}/config
      ${spec}.passed
  )

  set_tests_properties(unparse_headers_prepare_${spec}
    PROPERTIES
      FIXTURES_SETUP ${_fixture}
      LABELS UNPARSEHEADERTEST)
  set_tests_properties(unparse_headers_${spec}
    PROPERTIES
      DEPENDS unparse_headers_prepare_${spec}
      FIXTURES_REQUIRED ${_fixture}
      LABELS UNPARSEHEADERTEST)
  if(spec STREQUAL "test22")
    set_property(TEST unparse_headers_${spec}
      APPEND PROPERTY LABELS "rex")
  elseif(spec STREQUAL "test23")
    set_property(TEST unparse_headers_${spec}
      APPEND PROPERTY LABELS "rex;death")
  elseif(spec STREQUAL "test24")
    set_property(TEST unparse_headers_${spec}
      APPEND PROPERTY LABELS "rex")
  elseif(spec STREQUAL "rex_implicit_control_flow_header_plan")
    set_property(TEST unparse_headers_${spec}
      APPEND PROPERTY LABELS "rex;CFE;UNPARSER;headers")
  elseif(spec STREQUAL "rex_system_header_directive_ownership")
    set_property(TEST unparse_headers_${spec}
      APPEND PROPERTY LABELS "rex;CFE;UNPARSER;headers")
  endif()
endforeach()

# Headers that are found on the search path and not written keep their names.
set(_rex_include_names ${CMAKE_CURRENT_SOURCE_DIR}/rex_system_include_names)
add_test(
  NAME unparse_headers_rex_system_include_names
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; rm -rf system_names; mkdir system_names; cd system_names; \
     \"$@\"; ./program; \
     for name in rex_next.hpp stdlib.h; do \
       grep -Fx \"#include <$name>\" rose_rex_system_include_names.cpp; \
     done"
    dummy
    $<TARGET_FILE:testTranslator> -w -rose:verbose 0 -rose:unparseHeaderFiles
    -rose:applicationRootDirectory ${_rex_include_names}
    -iquote ${_rex_include_names}/application
    -isystem ${_rex_include_names}/first -isystem ${_rex_include_names}/second
    ${_rex_include_names}/rex_system_include_names.cpp -o program)
set_tests_properties(unparse_headers_rex_system_include_names
  PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")

# A condition with __has_embed has its answer in the output, because it would
# find other files from there.
set(_rex_embedded_data ${CMAKE_CURRENT_SOURCE_DIR}/rex_embedded_data)
set(_mode_tokens -rose:unparse_tokens)
set(_mode_headers -rose:unparseHeaderFiles
  -rose:applicationRootDirectory ${_rex_embedded_data})
set(_mode_header_tokens ${_mode_headers} ${_mode_tokens})
foreach(_mode ast tokens headers header_tokens)
  add_test(
    NAME unparse_headers_rex_embedded_answer_${_mode}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; rm -rf answer_${_mode}; mkdir -p answer_${_mode}/out; \
       cd answer_${_mode}; : > out/source.txt; \
       echo 9 > out/only.txt; echo 9 > out/empty.txt; \
       \"$@\"; ./program; ! grep -r __has_embed ."
      dummy
      $<TARGET_FILE:testTranslator> -std=c2x -w -rose:verbose 0
      -isystem ${_rex_embedded_data}/system
      ${_mode_${_mode}} -rose:output out/rose_rex_embedded_answer.c
      ${_rex_embedded_data}/rex_embedded_answer.c -o program)
  set_tests_properties(unparse_headers_rex_embedded_answer_${_mode}
    PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")
endforeach()

# Statements that a lambda includes are in the output only by their #include.
set(_rex_lambda_includes ${CMAKE_CURRENT_SOURCE_DIR}/rex_lambda_includes)
set(_flags_ast)
set(_flags_tokens -rose:unparse_tokens)
set(_flags_headers -rose:unparseHeaderFiles
  -rose:applicationRootDirectory ${_rex_lambda_includes})
set(_flags_json -rex:ast-json-checkpoint=all -rex:ast-json-dir=json)
foreach(_mode ast tokens headers json)
  add_test(
    NAME unparse_headers_rex_lambda_includes_${_mode}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; rm -rf lambda_${_mode}; mkdir lambda_${_mode}; \
       cd lambda_${_mode}; \"$@\"; ./program"
      dummy
      $<TARGET_FILE:testTranslator> -std=c++17 -w -rose:verbose 0
      ${_flags_${_mode}} ${_rex_lambda_includes}/rex_lambda_includes.cpp
      -o program)
  set_tests_properties(unparse_headers_rex_lambda_includes_${_mode}
    PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")
endforeach()

# The output has the data itself, because the directory of the output can have
# other files with the same names.
foreach(_mode ast tokens headers header_tokens)
  add_test(
    NAME unparse_headers_rex_embedded_data_${_mode}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; rm -rf embedded_${_mode}; mkdir embedded_${_mode}; \
       cd embedded_${_mode}; echo 9 > data.txt; echo 9 > empty.txt; \
       \"$@\"; ./program; ! grep -r '#embed' ."
      dummy
      $<TARGET_FILE:testTranslator> -std=c2x -w -rose:verbose 0
      ${_mode_${_mode}} ${_rex_embedded_data}/rex_embedded_data.c
      ${_rex_embedded_data}/other/rex_embedded_other.c -o program)
  set_tests_properties(unparse_headers_rex_embedded_data_${_mode}
    PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")
endforeach()

# Headers of one name get files of their own.  Include directives can also lead
# out of the folder for headers.
function(add_rex_planned_headers_test name source mode)
  set(_folders ${ARGN})
  list(TRANSFORM _folders PREPEND -I${CMAKE_CURRENT_SOURCE_DIR}/${name}/)
  add_test(
    NAME unparse_headers_${name}_${mode}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; rm -rf ${name}_${mode}; mkdir ${name}_${mode}; \
       cd ${name}_${mode}; \"$@\"; ./program"
      dummy
      $<TARGET_FILE:TestUnparseHeaders> -std=c++17 -w -rose:verbose 0
      -rose:unparseHeaderFiles -rose:unparseHeaderFilesRootFolder headers
      ${_flags_${mode}} ${_folders}
      ${CMAKE_CURRENT_SOURCE_DIR}/${name}/${source} -o program)
  set_tests_properties(unparse_headers_${name}_${mode}
    PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")
endfunction()
foreach(_mode ast tokens)
  add_rex_planned_headers_test(
    rex_equal_header_names rex_equal_header_names.cpp ${_mode}
    first second third)
  add_rex_planned_headers_test(
    rex_header_places project/rex_header_places.cpp ${_mode}
    search/first search/second)
  add_rex_planned_headers_test(
    rex_specializations rex_specializations.cpp ${_mode})
endforeach()

# The output includes the written headers, although it stands next to the
# original ones.
set(_rex_written_includes ${CMAKE_CURRENT_SOURCE_DIR}/rex_written_includes)
foreach(_mode ast tokens)
  add_test(
    NAME unparse_headers_rex_written_includes_${_mode}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; rm -rf written_${_mode}; \
       cp -r ${_rex_written_includes} written_${_mode}; \
       cd written_${_mode}; \"$@\"; ./program"
      dummy
      $<TARGET_FILE:TestUnparseHeaders> -std=c++17 -w -rose:verbose 0
      -rose:unparseHeaderFiles -rose:unparseHeaderFilesRootFolder headers
      ${_flags_${_mode}} rex_written_includes.cpp -o program)
  set_tests_properties(unparse_headers_rex_written_includes_${_mode}
    PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")
endforeach()

# A header of a library must not find a generated header with the same name.
set(_rex_library_flags -std=c++17 -w -rose:verbose 0
  -rose:unparseHeaderFiles -rose:unparseHeaderFilesRootFolder headers
  -isystem ${CMAKE_CURRENT_SOURCE_DIR}/rex_library_names/library)
function(add_rex_library_headers_test name mode)
  add_test(
    NAME unparse_headers_${name}_${mode}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; rm -rf ${name}_${mode}; mkdir ${name}_${mode}; \
       cd ${name}_${mode}; \"$@\"; ./program"
      dummy
      $<TARGET_FILE:TestUnparseHeaders> ${_rex_library_flags}
      ${_flags_${mode}} ${CMAKE_CURRENT_SOURCE_DIR}/${name}/${name}.cpp
      -o program)
  set_tests_properties(unparse_headers_${name}_${mode}
    PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")
endfunction()
foreach(_mode ast tokens)
  add_rex_library_headers_test(rex_library_names ${_mode})
endforeach()

# The headers of the compiler are only translated on demand, so they can't be
# written.
foreach(_mode ast tokens)
  add_rex_library_headers_test(rex_compiler_headers ${_mode})
endforeach()
add_test(
  NAME unparse_headers_rex_compiler_headers_translated
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND rex_compiler_headers_translator translated ${_rex_library_flags}
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_compiler_headers/rex_compiler_headers.cpp)
add_test(
  NAME unparse_headers_rex_compiler_headers_changed_is_rejected
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${BASH_EXECUTABLE} -c
    "ulimit -c 0; rm -rf compiler_headers_changed; \
     mkdir compiler_headers_changed; cd compiler_headers_changed; \
     status=0; \"$@\" > log 2>&1 || status=$?; test $status -eq 134; \
     grep -F 'REX_UNPARSE_UNSUPPORTED[compiler-header]: ' log"
    dummy
    $<TARGET_FILE:rex_compiler_headers_translator> changed
    ${_rex_library_flags}
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_compiler_headers/rex_compiler_headers.cpp)
foreach(_name translated changed_is_rejected)
  set_tests_properties(unparse_headers_rex_compiler_headers_${_name}
    PROPERTIES LABELS "UNPARSEHEADERTEST;rex;UNPARSER;headers")
endforeach()
