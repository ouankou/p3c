# Test time limits are calibrated for native execution.  A build whose tests
# run on a slower target, such as an architecture emulated by QEMU, multiplies
# every CTest time limit by REX_TEST_TIMEOUT_SCALE: the default limit
# (DART_TESTING_TIMEOUT, see rex_memcheck.cmake) and each test's own TIMEOUT
# (rex_scale_test_timeouts, after every test is registered).  A limit still
# fails a test that runs past it.

set(REX_TEST_TIMEOUT_SCALE 1 CACHE STRING
    "Positive integer factor for every CTest time limit, for tests that run on a slower target such as an emulated architecture")
if(NOT REX_TEST_TIMEOUT_SCALE MATCHES "^[1-9][0-9]*$")
  message(FATAL_ERROR
    "REX_TEST_TIMEOUT_SCALE must be a positive integer: "
    "'${REX_TEST_TIMEOUT_SCALE}'")
endif()
if(NOT REX_TEST_TIMEOUT_SCALE EQUAL 1 AND CMAKE_VERSION VERSION_LESS 3.28)
  message(FATAL_ERROR
    "REX_TEST_TIMEOUT_SCALE=${REX_TEST_TIMEOUT_SCALE} requires CMake 3.28 or "
    "newer, which can set the properties of a test registered in another "
    "directory.")
endif()

# Scale the TIMEOUT of every test registered in `directory` or below it.
function(rex_scale_test_timeouts directory)
  get_property(_tests DIRECTORY "${directory}" PROPERTY TESTS)
  foreach(_test IN LISTS _tests)
    get_property(_timeout TEST "${_test}" DIRECTORY "${directory}"
      PROPERTY TIMEOUT)
    if("${_timeout}" STREQUAL "")
      continue()
    endif()
    if(NOT _timeout MATCHES "^[0-9]+$")
      message(FATAL_ERROR
        "Test ${_test} has a TIMEOUT that is not a whole number of seconds: "
        "'${_timeout}'")
    endif()
    math(EXPR _timeout "${_timeout} * ${REX_TEST_TIMEOUT_SCALE}")
    set_property(TEST "${_test}" DIRECTORY "${directory}"
      PROPERTY TIMEOUT "${_timeout}")
  endforeach()
  get_property(_subdirectories DIRECTORY "${directory}"
    PROPERTY SUBDIRECTORIES)
  foreach(_subdirectory IN LISTS _subdirectories)
    rex_scale_test_timeouts("${_subdirectory}")
  endforeach()
endfunction()
