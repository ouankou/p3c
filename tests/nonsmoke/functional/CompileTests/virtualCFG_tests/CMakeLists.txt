add_executable(generateVirtualCFG generateVirtualCFG.C)
target_link_libraries(generateVirtualCFG ROSE_DLL ${link_with_libraries})
install(TARGETS generateVirtualCFG DESTINATION bin)

add_executable(testVirtualCFG testVirtualCFG.C)
target_link_libraries(testVirtualCFG ROSE_DLL ${link_with_libraries})

add_executable(rex_virtual_cfg_declaration_group
  rex_virtual_cfg_declaration_group.cpp)
target_link_libraries(rex_virtual_cfg_declaration_group
  ROSE_DLL ${link_with_libraries})

# The C++ specimens use the native Cxx_tests classification, so they compile
# with the same include environment as compile_test (ROSE_INCLUDE_FLAGS); some
# specimens include ROSE headers.
set(TESTCODE_INCLUDES ${ROSE_INCLUDE_FLAGS})

set(ROSE_FLAGS -rose:verbose 0)

add_test(
  NAME testVirtualCFG_rex_declaration_group
  COMMAND rex_virtual_cfg_declaration_group ${ROSE_FLAGS}
    -rose:skipfinalCompileStep
    -std=gnu++17
    -c ${CMAKE_CURRENT_SOURCE_DIR}/rex_virtual_cfg_declaration_group_input.cpp)
set_tests_properties(testVirtualCFG_rex_declaration_group
  PROPERTIES LABELS "VIRTUALCFGTEST;rex")

# This uses the native Cxx_tests specimen classification.

set(CXX_TESTCODES_FOR_VIRTUAL_CFG ${CXX_TESTCODES})
list(REMOVE_ITEM CXX_TESTCODES_FOR_VIRTUAL_CFG test2005_42.C)

foreach(file_to_test ${CXX_TESTCODES_FOR_VIRTUAL_CFG})
  rex_get_cxx_specimen_extra_flags(extra_frontend_flags ${file_to_test})
  rex_get_cxx_specimen_standard_flag(_standard_flag ${file_to_test})
  list(APPEND extra_frontend_flags ${_standard_flag})
  add_test(
    NAME testVirtualCFG_CXX_${file_to_test}
    COMMAND testVirtualCFG ${ROSE_FLAGS}
    -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES} ${extra_frontend_flags}
    -c ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/${file_to_test})
  rex_lock_test_for_input(testVirtualCFG_CXX_${file_to_test} ${file_to_test})
  set_tests_properties(testVirtualCFG_CXX_${file_to_test} PROPERTIES LABELS VIRTUALCFGTEST)
endforeach()

add_test(
  NAME testVirtualCFG_CXX_test2013_60
  COMMAND testVirtualCFG ${ROSE_FLAGS}
    -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES}
    -c ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/test2013_60.C)
set_tests_properties(testVirtualCFG_CXX_test2013_60 PROPERTIES LABELS VIRTUALCFGTEST)

set(VIRTUALCFG_C_FROM_CXX_TESTCODES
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
  test_simple_int.C test_wchars.C X.C test2017_67.c)

foreach(input_file ${VIRTUALCFG_C_FROM_CXX_TESTCODES})
  get_filename_component(base_filename "${input_file}" NAME_WE)
  set(file_to_test "${base_filename}.temp.c")
  if(input_file MATCHES "\\.c$")
    set(_virtualcfg_c_source_dir ${CMAKE_CURRENT_SOURCE_DIR}/../C_tests)
  else()
    set(_virtualcfg_c_source_dir ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests)
  endif()
  configure_file(
    ${_virtualcfg_c_source_dir}/${input_file}
    ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test}
    COPYONLY)
  add_test(
    NAME testVirtualCFG_C_${file_to_test}
    COMMAND testVirtualCFG ${ROSE_FLAGS}
      -I${_virtualcfg_c_source_dir} ${TESTCODE_INCLUDES}
      -c ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test})
  set_tests_properties(testVirtualCFG_C_${file_to_test} PROPERTIES LABELS VIRTUALCFGTEST)
endforeach()

set(C99_FILES
  bool.c complex_01.c complex_03.c constants.c test2005_186.c test2006_127.c
  test2006_143.c test2008_01.c)

foreach(file_to_test ${C99_FILES})
  configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/../C99_tests/${file_to_test}
    ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test}
    COPYONLY)
  add_test(
    NAME testVirtualCFG_C99_${file_to_test}
    COMMAND testVirtualCFG ${ROSE_FLAGS}
      -I${CMAKE_CURRENT_SOURCE_DIR}/../C99_tests ${TESTCODE_INCLUDES}
      -c ${CMAKE_CURRENT_BINARY_DIR}/${file_to_test})
  set_tests_properties(testVirtualCFG_C99_${file_to_test} PROPERTIES LABELS VIRTUALCFGTEST)
endforeach()

add_test(
  NAME testVirtualCFG_CXX_test2005_42
  COMMAND testVirtualCFG ${ROSE_FLAGS}
    -I${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests ${TESTCODE_INCLUDES}
    -c ${CMAKE_CURRENT_SOURCE_DIR}/../Cxx_tests/test2005_42.C)
set_tests_properties(testVirtualCFG_CXX_test2005_42 PROPERTIES LABELS VIRTUALCFGTEST)
