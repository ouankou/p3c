add_executable(generateStaticCFG generateStaticCFG.C)
target_link_libraries(generateStaticCFG ROSE_DLL ${link_with_libraries} )
install(TARGETS generateStaticCFG DESTINATION bin)

add_executable(testStaticCFG testStaticCFG.C)
target_link_libraries(testStaticCFG ROSE_DLL ${link_with_libraries} )

add_executable(testInterproceduralCFG testInterproceduralCFG.C)
target_link_libraries(testInterproceduralCFG ROSE_DLL ${link_with_libraries} )

# The C++ specimens use the native Cxx_tests classification, so they compile
# with the same include environment as compile_test (ROSE_INCLUDE_FLAGS); some
# specimens include ROSE headers.
set(TESTCODE_INCLUDES ${ROSE_INCLUDE_FLAGS})

set(ROSE_FLAGS  -w -rose:verbose 0 )
set(ROSE_TEST_CFG_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/rose_cfg_output)
file(MAKE_DIRECTORY ${ROSE_TEST_CFG_OUTPUT_DIR})

function(rex_set_cfg_output test_name)
  set_tests_properties(${test_name} PROPERTIES
    ENVIRONMENT "ROSE_TEST_OUTPUT_DIR=${ROSE_TEST_CFG_OUTPUT_DIR}")
endfunction()

# This uses the native Cxx_tests specimen classification.

set(CXX_TESTCODES_FOR_CFG ${CXX_TESTCODES})
list(REMOVE_ITEM CXX_TESTCODES_FOR_CFG test2005_42.C)

foreach(file_to_test ${CXX_TESTCODES_FOR_CFG})
  rex_get_cxx_specimen_extra_flags(extra_frontend_flags ${file_to_test})
  rex_get_cxx_specimen_standard_flag(_standard_flag ${file_to_test})
  list(APPEND extra_frontend_flags ${_standard_flag})

  add_test(
    NAME testStaticCFG_Cxx_${file_to_test}
    COMMAND testStaticCFG ${ROSE_FLAGS}
      -DTEST_STRING_MACRO="Thu Apr 14 08:18:33 PDT 2005"
      -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES} ${extra_frontend_flags}
      -c ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/${file_to_test})
  rex_lock_test_for_input(testStaticCFG_Cxx_${file_to_test} ${file_to_test})
  rex_set_cfg_output(testStaticCFG_Cxx_${file_to_test})
  set_tests_properties(testStaticCFG_Cxx_${file_to_test} PROPERTIES LABELS STATICCFGTEST)

  add_test(
    NAME testInterproceduralCFG_Cxx_${file_to_test}
    COMMAND testInterproceduralCFG ${ROSE_FLAGS}
      -DTEST_STRING_MACRO="Thu Apr 14 08:18:33 PDT 2005"
      -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES} ${extra_frontend_flags}
      -c ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/${file_to_test})
  rex_lock_test_for_input(testInterproceduralCFG_Cxx_${file_to_test} ${file_to_test})
  rex_set_cfg_output(testInterproceduralCFG_Cxx_${file_to_test})

  set_tests_properties(testInterproceduralCFG_Cxx_${file_to_test} PROPERTIES DEPENDS testStaticCFG_Cxx_${file_to_test} LABELS STATICCFGTEST)

endforeach()

set(STATICCFG_C_FROM_CXX_TESTCODES
  test_CplusplusMacro_C.C test2001_02.C test2001_03.C test2001_05.C
  test2001_07.C test2001_08.C test2001_09.C test2001_14.C test2001_17.C
  test2001_23.C test2001_24.C test2001_25.C test2001_26.C test2002_01.C
  test2003_04.C test2003_05.C test2003_06.C test2003_10.C test2003_11.C
  test2003_13.C test2003_14.C test2003_15.C test2003_16.C test2003_18.C
  test2003_19.C test2003_20.C test2003_21.C test2003_23.C test2003_24.C
  test2003_25.C test2003_26.C test2003_29.C test2003_30.C test2003_31.C
  test2003_32.C test2003_35.C test2003_36.C test2004_03.C test2004_04.C
  test2004_05.C test2004_13.C test2004_14.C test2004_19.C test2004_23.C
  test2004_28.C test2004_29.C test2004_49.C test2004_53.C test2004_60.C
  test2004_61.C test2004_72.C test2004_74.C test2004_94.C test2004_96.C
  test2004_102.C test2004_105.C test2004_107.C test2004_108.C test2004_114.C
  test2004_118.C test2004_131.C test2004_152.C test2004_153.C test2004_154.C
  test2004_163.C test2005_16.C test2005_20.C test2005_21.C test2005_22.C
  test2005_23.C test2005_26.C test2005_48.C test2005_62.C test2005_84.C
  test2005_92.C test2005_95.C test2005_100.C rex_test2026_issue213_va_start.cpp test2005_116.C
  test2005_125.C test2005_157.C test2005_159.C test2005_164.C test2005_165.C
  test2005_169.C test2005_170.C test2005_176.C test2005_180.C test2005_182.C
  test2005_184.C test2005_187.C test2005_191.C test2005_198.C test2005_202.C
  test2005_209.C test2006_07.C test2006_10.C test2006_12.C test2006_14.C
  test2006_16.C test2006_23.C test2006_34.C test2006_40.C test2006_50.C
  test2006_52.C test2006_53.C test2006_55.C test2006_56.C test2006_57.C
  test2006_62.C test2006_69.C test2006_75.C test2006_76.C test2006_82.C
  test2006_83.C test2006_88.C test2006_91.C test2006_93.C test2006_94.C
  test2006_97.C test2006_99.C test2006_103.C test2006_104.C test2006_105.C
  test2006_106.C test2006_107.C test2006_108.C test2006_109.C test2006_111.C
  test2006_113.C test2006_116.C test2006_137.C test2006_140.C test2006_142.C
  test2006_145.C test2006_146.C test2006_147.C test2006_148.C test2006_149.C
  test2006_150.C test2006_151.C test2006_152.C test2006_153.C test2006_154.C
  test2006_181.C test_int_lexemes.C test_int_lexemes_donot_pass.C
  test_simple_int.C test_wchars.C X.C)

foreach(input_file ${STATICCFG_C_FROM_CXX_TESTCODES})

  get_filename_component(base_filename "${input_file}" NAME_WE)
  set(file_to_test "${base_filename}.temp.c")

  configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/${input_file}
    ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test}
    COPYONLY)

  add_test(
    NAME testStaticCFG_C_${file_to_test}
    COMMAND testStaticCFG ${ROSE_FLAGS}
      -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES}
      -c ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test})
  rex_set_cfg_output(testStaticCFG_C_${file_to_test})
  set_tests_properties(testStaticCFG_C_${file_to_test} PROPERTIES LABELS STATICCFGTEST)

  add_test(
    NAME testInterproceduralCFG_C_${file_to_test}
    COMMAND testInterproceduralCFG ${ROSE_FLAGS}
      -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES}
      -c ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test})
  rex_set_cfg_output(testInterproceduralCFG_C_${file_to_test})

  set_tests_properties(testStaticCFG_C_${file_to_test} PROPERTIES DEPENDS testInterproceduralCFG_C_${file_to_test} LABELS STATICCFGTEST)

endforeach()

set(STATICCFG_C99_TESTCODES
  bool.c complex_01.c complex_03.c constants.c test2005_186.c test2006_127.c
  test2006_143.c test2008_01.c)

foreach(input_file ${STATICCFG_C99_TESTCODES})

  get_filename_component(base_filename "${input_file}" NAME_WE)
  set(file_to_test "${base_filename}.temp.c")

  configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/../C99_tests/${input_file}
    ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test}
    COPYONLY)

  add_test(
    NAME testStaticCFG_C99_${file_to_test}
    COMMAND testStaticCFG ${ROSE_FLAGS}
      -I${CMAKE_CURRENT_SOURCE_DIR}/../C99_tests ${TESTCODE_INCLUDES}
      -c ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test})
  rex_set_cfg_output(testStaticCFG_C99_${file_to_test})
  set_tests_properties(testStaticCFG_C99_${file_to_test} PROPERTIES LABELS STATICCFGTEST)

  add_test(
    NAME testInterproceduralCFG_C99_${file_to_test}
    COMMAND testInterproceduralCFG ${ROSE_FLAGS}
      -I${CMAKE_CURRENT_SOURCE_DIR}/../C99_tests ${TESTCODE_INCLUDES}
      -c ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test})
  rex_set_cfg_output(testInterproceduralCFG_C99_${file_to_test})

  set_tests_properties(testInterproceduralCFG_C99_${file_to_test} PROPERTIES DEPENDS testStaticCFG_C99_${file_to_test} LABELS STATICCFGTEST)

endforeach()

set(_c99_int_file test2008_01.temp.int.c)
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/../C99_tests/test2008_01.c
  ${CMAKE_CURRENT_BINARY_DIR}/${_c99_int_file}
  COPYONLY)
add_test(
  NAME test2008_01.C99-INT
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND testInterproceduralCFG ${ROSE_FLAGS}
    -I${CMAKE_CURRENT_SOURCE_DIR}/../C99_tests ${TESTCODE_INCLUDES}
    -c ${_c99_int_file})
rex_set_cfg_output(test2008_01.C99-INT)
set_tests_properties(test2008_01.C99-INT PROPERTIES LABELS STATICCFGTEST)

add_test(
  NAME testStaticCFG_Cxx_test2005_42
  COMMAND testStaticCFG ${ROSE_FLAGS}
    -DTEST_STRING_MACRO="Thu Apr 14 08:18:33 PDT 2005"
    -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES}
    -c ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/test2005_42.C)
set_tests_properties(testStaticCFG_Cxx_test2005_42 PROPERTIES LABELS STATICCFGTEST)

add_test(
  NAME testInterproceduralCFG_Cxx_test2005_42
  COMMAND testInterproceduralCFG ${ROSE_FLAGS}
    -DTEST_STRING_MACRO="Thu Apr 14 08:18:33 PDT 2005"
    -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES}
    -c ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/test2005_42.C)
set_tests_properties(testInterproceduralCFG_Cxx_test2005_42 PROPERTIES LABELS STATICCFGTEST)

# Edge labels print case labels through unparseToString inside a
# qualification session; check every reused result against the per-call one.
foreach(_cfg_check_input IN ITEMS
    unparseToString_tests/rex_unparser_qualification_session.cpp
    Cxx_tests/test2013_52.C
    Cxx_tests/test2017_90.C)
  get_filename_component(_cfg_check_file "${_cfg_check_input}" NAME)
  get_filename_component(_cfg_check_name "${_cfg_check_input}" NAME_WE)
  set(_cfg_check_test rex_static_cfg_qualification_check_${_cfg_check_name})
  add_test(
    NAME ${_cfg_check_test}
    COMMAND testStaticCFG ${ROSE_FLAGS} -std=c++17
      -c ${CMAKE_CURRENT_SOURCE_DIR}/../${_cfg_check_input})
  set_tests_properties(${_cfg_check_test} PROPERTIES
    LABELS "rex;STATICCFGTEST"
    ENVIRONMENT
      "ROSE_TEST_OUTPUT_DIR=${ROSE_TEST_CFG_OUTPUT_DIR};REX_UNPARSE_QUALIFICATION_CHECK=1")
  rex_lock_test_for_input(${_cfg_check_test} ${_cfg_check_file})
endforeach()
