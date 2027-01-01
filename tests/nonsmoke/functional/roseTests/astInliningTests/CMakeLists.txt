include_directories(${ROSE_INCLUDES})

add_executable(inlineEverything inlineEverything.C)
target_link_libraries(inlineEverything ROSE_DLL ${link_with_libraries})

add_executable(rex_inliner_volatile_cleanup rex_inliner_volatile_cleanup.cpp)
target_link_libraries(rex_inliner_volatile_cleanup ROSE_DLL ${link_with_libraries})
add_test(NAME rex_inliner_volatile_cleanup
  COMMAND rex_inliner_volatile_cleanup -rose:skipfinalCompileStep -c
    ${CMAKE_CURRENT_SOURCE_DIR}/specimen01_1.C)
set_tests_properties(rex_inliner_volatile_cleanup PROPERTIES LABELS "rex;CFE")

add_test(
  NAME inlineEverything_rex_inliner_primary_header
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND inlineEverything -main-only -expect-inlined-count 1 -std=c++17 -x c++
    -c ${CMAKE_CURRENT_SOURCE_DIR}/rex_inliner_primary_header.hpp
    -rose:output rose_rex_inliner_primary_header.cpp
)

set(_rex_inliner_reference_directory
  ${CMAKE_CURRENT_BINARY_DIR}/rex_inliner_reference_result)
file(MAKE_DIRECTORY ${_rex_inliner_reference_directory})
add_test(NAME rex_inliner_reference_result_compile
  WORKING_DIRECTORY ${_rex_inliner_reference_directory}
  COMMAND inlineEverything -main-only -expect-inlined-count 3
    ${CMAKE_CURRENT_SOURCE_DIR}/rex_inliner_reference_result.cpp
    -o rex_inliner_reference_result)
add_test(NAME rex_inliner_reference_result_runtime
  WORKING_DIRECTORY ${_rex_inliner_reference_directory}
  COMMAND ${_rex_inliner_reference_directory}/rex_inliner_reference_result)
set_tests_properties(rex_inliner_reference_result_compile
  rex_inliner_reference_result_runtime PROPERTIES LABELS "rex;CFE")
set_tests_properties(rex_inliner_reference_result_compile
  PROPERTIES FIXTURES_SETUP rex_inliner_reference_result)
set_tests_properties(rex_inliner_reference_result_runtime
  PROPERTIES FIXTURES_REQUIRED rex_inliner_reference_result)
unset(_rex_inliner_reference_directory)

set(INLINE_EVERYTHING_SPECIMENS
  specimen01_1.C
  specimen02_1.C
  specimen03_1.C
  specimen04_1.C
  specimen05_1.C
  specimen06_1.C
  specimen07_1.C
  specimen08_1.C
  specimen09_1.C
  specimen10_1.C
  specimen11_3.C
  specimen12_3.C
  specimen13_1.C
  specimen14_1.C
  specimen15_1.C
  specimen16_4.C
  specimen17_10.C
  specimen18_1.C
  specimen19_1.C
  specimen20_1.C
  specimen21_1.C
  specimen22_1.C
  specimen25_1.C
)

set(INLINE_EVERYTHING_ADDITIONAL_SPECIMENS
  specimen23_1.C
  specimen24_1.C
  specimen26_1.C
  operatorPlusOverloading.C
)

set(INLINE_EVERYTHING_CPP11_SPECIMENS
  simplest_raja.C
  simplest_raja_v2.C
  lambda_001.C
  rex_inliner_copied_scope_contract.cpp
)

set(INLINE_EVERYTHING_TOKEN_SPECIMENS
  testWithTokenStreamUnparsing_01.C
  testWithTokenStreamUnparsing_02.C
)

set(_inline_everything_all_specimens
  ${INLINE_EVERYTHING_SPECIMENS}
  ${INLINE_EVERYTHING_ADDITIONAL_SPECIMENS}
)

foreach(specimen IN LISTS _inline_everything_all_specimens)
  string(REPLACE "." "_" _inline_name ${specimen})
  add_test(
    NAME inlineEverything_v1_${_inline_name}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND inlineEverything -c ${CMAKE_CURRENT_SOURCE_DIR}/${specimen}
      -rose:output rose_v1_${specimen}
  )
  add_test(
    NAME inlineEverything_v2_${_inline_name}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND inlineEverything -skip-postprocessing
      -c ${CMAKE_CURRENT_SOURCE_DIR}/${specimen}
      -rose:output rose_v2_${specimen}
  )
  set_tests_properties(inlineEverything_v2_${_inline_name} PROPERTIES DEPENDS inlineEverything_v1_${_inline_name})
endforeach()

foreach(specimen IN LISTS INLINE_EVERYTHING_TOKEN_SPECIMENS)
  string(REPLACE "." "_" _inline_name ${specimen})
  add_test(
    NAME inlineEverything_v3_${_inline_name}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND inlineEverything -rose:unparse_tokens
      -c ${CMAKE_CURRENT_SOURCE_DIR}/${specimen}
      -rose:output rose_v3_${specimen}
  )
endforeach()

foreach(specimen IN LISTS INLINE_EVERYTHING_CPP11_SPECIMENS)
  string(REPLACE "." "_" _inline_name ${specimen})
  set(_inline_count_arguments)
  if(specimen STREQUAL "rex_inliner_copied_scope_contract.cpp")
    set(_inline_count_arguments -expect-inlined-count 5)
  endif()
  add_test(
    NAME inlineEverything_cpp11_v1_${_inline_name}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMAND inlineEverything -main-only ${_inline_count_arguments} -std=c++11
      -c ${CMAKE_CURRENT_SOURCE_DIR}/${specimen}
      -rose:output rose_cpp11_v1_${specimen}
  )
endforeach()

# Inline into main, then compile and run the result.  Further arguments are
# options of inlineEverything.
function(rex_add_inliner_run_test specimen standard)
  set(_directory ${CMAKE_CURRENT_BINARY_DIR}/${specimen})
  file(MAKE_DIRECTORY ${_directory})
  add_test(NAME ${specimen}_compile
    WORKING_DIRECTORY ${_directory}
    COMMAND inlineEverything -main-only ${ARGN} -std=${standard}
      ${CMAKE_CURRENT_SOURCE_DIR}/${specimen}.cpp
      -o ${specimen})
  add_test(NAME ${specimen}_runtime
    WORKING_DIRECTORY ${_directory}
    COMMAND ${_directory}/${specimen})
  set_tests_properties(${specimen}_compile ${specimen}_runtime
    PROPERTIES LABELS "rex;CFE")
  set_tests_properties(${specimen}_compile
    PROPERTIES FIXTURES_SETUP ${specimen})
  set_tests_properties(${specimen}_runtime
    PROPERTIES FIXTURES_REQUIRED ${specimen})
endfunction()

rex_add_inliner_run_test(rex_inliner_dependent_function_object c++11)
rex_add_inliner_run_test(rex_inliner_template_id_lambda_call c++11)
rex_add_inliner_run_test(rex_inliner_members c++11 -expect-inlined-count 29)
rex_add_inliner_run_test(rex_inliner_captures c++17 -expect-inlined-count 10)
rex_add_inliner_run_test(rex_inliner_results c++11 -expect-inlined-count 11)
rex_add_inliner_run_test(rex_inliner_references c++20 -expect-inlined-count 18)
rex_add_inliner_run_test(rex_inliner_evaluation_order c++17
  -expect-inlined-count 78)
rex_add_inliner_run_test(rex_inliner_labels c++17 -expect-inlined-count 7)
rex_add_inliner_run_test(rex_inliner_names c++17 -expect-inlined-count 15)
rex_add_inliner_run_test(rex_inliner_function_declarations c++17
  -expect-inlined-count 23)
rex_add_inliner_run_test(rex_inliner_declaration_groups c++11 -expect-inlined-count 47)
rex_add_inliner_run_test(rex_inliner_directives c++11 -expect-inlined-count 26)
rex_add_inliner_run_test(rex_inliner_temporary_objects c++17
  -expect-inlined-count 33)

set(_rth ${CMAKE_SOURCE_DIR}/scripts/rth_run.pl)
set(_test1_conf ${CMAKE_CURRENT_SOURCE_DIR}/test1.conf)
add_test(
  NAME inlineEverything_test1_conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${_rth}
    srcdir=${CMAKE_CURRENT_SOURCE_DIR}
    EXE=$<TARGET_FILE:inlineEverything>
    "CXX=${CMAKE_CXX_COMPILER}"
    ${_test1_conf}
    test1.passed
)
