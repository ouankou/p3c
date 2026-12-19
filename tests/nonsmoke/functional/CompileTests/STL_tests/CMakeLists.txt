find_program(BASH_EXECUTABLE bash)
if(NOT BASH_EXECUTABLE)
  message(FATAL_ERROR "bash not found; STL_tests require bash")
endif()

set(_stl_eval_script ${CMAKE_CURRENT_SOURCE_DIR}/stl-eval.sh)
set(_stl_eval_cpp11_dir ${CMAKE_CURRENT_BINARY_DIR}/stl_eval_cpp11)
set(_stl_eval_no_cpp11_dir ${CMAKE_CURRENT_BINARY_DIR}/stl_eval_no_cpp11)
set(_stl_eval_no_cleanup_dir ${CMAKE_CURRENT_BINARY_DIR}/stl_eval_no_cleanup)
# stl-eval.sh compiles the generated code of the passing C++11 headers and
# checks only the frontend of the failing ones; it explains why they fail.
set(_stl_cpp11_headers_passing
  algorithm bitset deque exception fstream functional iomanip ios iosfwd
  iostream istream iterator limits list locale map memory new numeric ostream
  queue set sstream stack stdexcept streambuf string typeinfo utility vector)
set(_stl_cpp11_headers_failing complex valarray)
string(REPLACE ";" " " _stl_cpp11_headers_passing_env
  "${_stl_cpp11_headers_passing}")
string(REPLACE ";" " " _stl_cpp11_headers_failing_env
  "${_stl_cpp11_headers_failing}")

file(MAKE_DIRECTORY
  ${_stl_eval_cpp11_dir}
  ${_stl_eval_no_cpp11_dir}
  ${_stl_eval_no_cleanup_dir}
)

set(_stl_eval_cpp11_tests)
set(_stl_eval_no_cleanup_tests)

if(REX_EXTENDED_TEST_TIMEOUTS)
  foreach(_stl_header IN LISTS _stl_cpp11_headers_passing
                               _stl_cpp11_headers_failing)
    set(_stl_header_passing "")
    set(_stl_header_failing "")
    if(_stl_header IN_LIST _stl_cpp11_headers_passing)
      set(_stl_header_passing ${_stl_header})
    else()
      set(_stl_header_failing ${_stl_header})
    endif()
    set(_stl_header_cpp11_dir ${_stl_eval_cpp11_dir}/${_stl_header})
    file(MAKE_DIRECTORY ${_stl_header_cpp11_dir})
    add_test(
      NAME stl_eval_cpp11_${_stl_header}
      WORKING_DIRECTORY ${_stl_header_cpp11_dir}
      COMMAND ${CMAKE_COMMAND} -E env
        TOOL1=${CMAKE_CXX_COMPILER}
        TOOL2=$<TARGET_FILE:testTranslator>
        CPP98_STL_TESTS=no
        CPP11_STL_TESTS=yes
        STL_CPP11_HEADERS_PASSING=${_stl_header_passing}
        STL_CPP11_HEADERS_FAILING=${_stl_header_failing}
        ${_stl_eval_script}
    )
    list(APPEND _stl_eval_cpp11_tests stl_eval_cpp11_${_stl_header})
  endforeach()
else()
  add_test(
    NAME stl_eval_cpp11
    WORKING_DIRECTORY ${_stl_eval_cpp11_dir}
    COMMAND ${CMAKE_COMMAND} -E env
      TOOL1=${CMAKE_CXX_COMPILER}
      TOOL2=$<TARGET_FILE:testTranslator>
      CPP98_STL_TESTS=no
      CPP11_STL_TESTS=yes
      STL_CPP11_HEADERS_PASSING=${_stl_cpp11_headers_passing_env}
      STL_CPP11_HEADERS_FAILING=${_stl_cpp11_headers_failing_env}
      ${_stl_eval_script}
  )
  list(APPEND _stl_eval_cpp11_tests stl_eval_cpp11)
endif()

add_test(
  NAME stl_eval_no_cpp11
  WORKING_DIRECTORY ${_stl_eval_no_cpp11_dir}
  COMMAND ${CMAKE_COMMAND} -E env
    TOOL1=${CMAKE_CXX_COMPILER}
    TOOL2=$<TARGET_FILE:testTranslator>
    CPP11_STL_TESTS=no
    ${_stl_eval_script}
)

if(REX_EXTENDED_TEST_TIMEOUTS)
  foreach(_stl_header IN LISTS _stl_cpp11_headers_passing
                               _stl_cpp11_headers_failing)
    set(_stl_header_passing "")
    set(_stl_header_failing "")
    if(_stl_header IN_LIST _stl_cpp11_headers_passing)
      set(_stl_header_passing ${_stl_header})
    else()
      set(_stl_header_failing ${_stl_header})
    endif()
    set(_stl_header_no_cleanup_dir ${_stl_eval_no_cleanup_dir}/${_stl_header})
    file(MAKE_DIRECTORY ${_stl_header_no_cleanup_dir})
    add_test(
      NAME stl_eval_no_cleanup_${_stl_header}
      WORKING_DIRECTORY ${_stl_header_no_cleanup_dir}
      COMMAND ${CMAKE_COMMAND} -E env
        TOOL1=${CMAKE_CXX_COMPILER}
        TOOL2=$<TARGET_FILE:testTranslator>
        CPP98_STL_TESTS=no
        CPP11_STL_TESTS=yes
        STL_CPP11_HEADERS_PASSING=${_stl_header_passing}
        STL_CPP11_HEADERS_FAILING=${_stl_header_failing}
        ${_stl_eval_script} no-cleanup
    )
    list(APPEND _stl_eval_no_cleanup_tests stl_eval_no_cleanup_${_stl_header})
  endforeach()
else()
  add_test(
    NAME stl_eval_no_cleanup
    WORKING_DIRECTORY ${_stl_eval_no_cleanup_dir}
    COMMAND ${CMAKE_COMMAND} -E env
      TOOL1=${CMAKE_CXX_COMPILER}
      TOOL2=$<TARGET_FILE:testTranslator>
      CPP98_STL_TESTS=no
      CPP11_STL_TESTS=yes
      STL_CPP11_HEADERS_PASSING=${_stl_cpp11_headers_passing_env}
      STL_CPP11_HEADERS_FAILING=${_stl_cpp11_headers_failing_env}
      ${_stl_eval_script} no-cleanup
  )
  list(APPEND _stl_eval_no_cleanup_tests stl_eval_no_cleanup)
endif()

add_test(
  NAME stl_eval_only_cleanup
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMAND ${CMAKE_COMMAND} -E env
    TOOL1=${CMAKE_CXX_COMPILER}
    TOOL2=$<TARGET_FILE:testTranslator>
    ${_stl_eval_script} only-cleanup
)

# LLVM 22/libstdc++ C++11 aggregate header checks still complete normally, but
# they can exceed CTest's default 1500 second timeout when other long STL modes
# are scheduled at the same time. Sanitizer and Valgrind builds run the same
# checks under instrumentation, so they need a larger wall-clock budget and a
# larger CTest processor reservation to avoid overscheduling them in full suites.
if(REX_EXTENDED_TEST_TIMEOUTS)
  set_tests_properties(
    ${_stl_eval_cpp11_tests}
    stl_eval_no_cpp11
    ${_stl_eval_no_cleanup_tests}
    PROPERTIES TIMEOUT 21600 PROCESSORS 16)
elseif(ROSE_USE_SANITIZER OR ROSE_USE_VALGRIND)
  set_tests_properties(${_stl_eval_cpp11_tests} ${_stl_eval_no_cleanup_tests}
    PROPERTIES TIMEOUT 7200 PROCESSORS 8)
else()
  set_tests_properties(${_stl_eval_cpp11_tests} ${_stl_eval_no_cleanup_tests}
    PROPERTIES TIMEOUT 2400)
endif()
