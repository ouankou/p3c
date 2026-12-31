include_directories(${ROSE_INCLUDES})

add_executable(roseomp roseomp.C)
target_link_libraries(roseomp ROSE_DLL ${link_with_libraries})

add_executable(roseompacc roseompacc.C)
target_link_libraries(roseompacc ROSE_DLL ${link_with_libraries})

add_executable(rex_omp_simd_addr3_translator
               rex_omp_simd_addr3_translator.C)
target_include_directories(
  rex_omp_simd_addr3_translator
  PRIVATE ${CMAKE_SOURCE_DIR}/src/midend/programTransformation/ompLowering)
target_link_libraries(rex_omp_simd_addr3_translator
                      ROSE_DLL ${link_with_libraries})

add_executable(rex_omp_associated_loop_contract
               rex_omp_associated_loop_contract.cpp)
target_include_directories(
  rex_omp_associated_loop_contract
  PRIVATE ${CMAKE_SOURCE_DIR}/src/midend/programTransformation/ompLowering)
target_link_libraries(rex_omp_associated_loop_contract
                      ROSE_DLL ${link_with_libraries})

add_executable(rex_omp_copy_semantic_edges
               rex_omp_copy_semantic_edges.cpp)
target_link_libraries(rex_omp_copy_semantic_edges
                      ROSE_DLL ${link_with_libraries})

add_executable(rex_omp_runtime_int64_contract
               rex_omp_runtime_int64_contract.cpp)
target_include_directories(
  rex_omp_runtime_int64_contract
  PRIVATE ${CMAKE_SOURCE_DIR}/src/midend/programTransformation/ompLowering)
target_link_libraries(rex_omp_runtime_int64_contract
                      ROSE_DLL ${link_with_libraries})

add_executable(rex_omp_intel_simd_identity_contract
               rex_omp_intel_simd_identity_contract.cpp)
target_include_directories(
  rex_omp_intel_simd_identity_contract
  PRIVATE ${CMAKE_SOURCE_DIR}/src/midend/programTransformation/ompLowering)
target_link_libraries(rex_omp_intel_simd_identity_contract
                      ROSE_DLL ${link_with_libraries})

find_program(BASH_EXECUTABLE bash)
if(NOT BASH_EXECUTABLE)
  message(FATAL_ERROR "bash not found; ompLoweringTests require bash")
endif()

set(_omp_test_dir
  ${CMAKE_SOURCE_DIR}/tests/nonsmoke/functional/CompileTests/OpenMP_tests)
set(_omp_lowering_inc
  ${CMAKE_SOURCE_DIR}/src/midend/programTransformation/ompLowering)
set(_omp_translate_script
  ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_translate_only.sh)
set(_omp_semantic_script
  ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_semantic_compare.sh)
set(_omp_invariant_script
  ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_invariant_check.sh)
set(_omp_mapper_checkpoint_script
  ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_mapper_checkpoint_compare.sh)
set(_omp_deterministic_script
  ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_deterministic_lowering_compare.sh)
set(_omp_lowering_test_output_dir
  ${CMAKE_CURRENT_BINARY_DIR}/test-output)
file(MAKE_DIRECTORY ${_omp_lowering_test_output_dir})

set(_omp_associated_loop_contract_input
  ${CMAKE_CURRENT_SOURCE_DIR}/rex_omp_associated_loop_contract_input.cpp)
set(_omp_runtime_int64_contract_input
  ${CMAKE_CURRENT_SOURCE_DIR}/rex_omp_runtime_int64_contract_input.c)
set(_omp_intel_simd_identity_contract_input
  ${CMAKE_CURRENT_SOURCE_DIR}/rex_omp_intel_simd_identity_contract_input.c)

foreach(_abi IN ITEMS lp64 ilp32 llp64)
  add_test(
    NAME omp_lowering_rex_runtime_int64_${_abi}_contract
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND $<TARGET_FILE:rex_omp_runtime_int64_contract>
            --${_abi}
            ${_omp_runtime_int64_contract_input})
  set_tests_properties(
    omp_lowering_rex_runtime_int64_${_abi}_contract
    PROPERTIES LABELS "rex;OMPLOWERING;OMPLOWERING_CONTRACT")
endforeach()

foreach(_identity IN ITEMS vec ptr part)
  add_test(
    NAME omp_lowering_rex_intel_simd_${_identity}_identity_contract
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND $<TARGET_FILE:rex_omp_intel_simd_identity_contract>
            --${_identity}
            ${_omp_intel_simd_identity_contract_input})
  set_tests_properties(
    omp_lowering_rex_intel_simd_${_identity}_identity_contract
    PROPERTIES LABELS "rex;OMPLOWERING;OMPLOWERING_SIMD;OMPLOWERING_CONTRACT")
endforeach()

add_test(
  NAME omp_lowering_rex_intel_simd_missing_output_identity_is_rejected
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND ${BASH_EXECUTABLE} -c
    "ulimit -c 0; log=rex_intel_simd_missing_output.log; set +e; \"$@\" --missing-output \"${_omp_intel_simd_identity_contract_input}\" >\"$log\" 2>&1; status=$?; set -e; test $status -eq 134; test \"$(grep -Ec '^REX_OMP_LOWERING_INVARIANT\\[intel-simd-store-ownership\\]: generated original symbol=0x[[:xdigit:]]+ name=__generated_unbound has no exact output identity$' \"$log\")\" -eq 1"
    dummy
    $<TARGET_FILE:rex_omp_intel_simd_identity_contract>)
set_tests_properties(
  omp_lowering_rex_intel_simd_missing_output_identity_is_rejected
  PROPERTIES LABELS "rex;death;OMPLOWERING;OMPLOWERING_SIMD;OMPLOWERING_CONTRACT")

add_test(
  NAME omp_lowering_rex_openmp_copy_semantic_edges
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND $<TARGET_FILE:rex_omp_copy_semantic_edges>
          --openmp
          ${CMAKE_CURRENT_SOURCE_DIR}/rex_omp_copy_semantic_edges_input.c)
set_tests_properties(
  omp_lowering_rex_openmp_copy_semantic_edges
  PROPERTIES LABELS "rex;OMPLOWERING;OMPLOWERING_CONTRACT")

add_test(
  NAME omp_lowering_rex_openacc_copy_semantic_edges
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND $<TARGET_FILE:rex_omp_copy_semantic_edges>
          --openacc
          ${CMAKE_CURRENT_SOURCE_DIR}/rex_acc_copy_semantic_edges_input.c)
set_tests_properties(
  omp_lowering_rex_openacc_copy_semantic_edges
  PROPERTIES LABELS "rex;OpenACC;OMPLOWERING_CONTRACT")

add_test(
  NAME omp_lowering_rex_openmp_declaration_copy_semantic_edges
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND $<TARGET_FILE:rex_omp_copy_semantic_edges>
          --openmp-declarations
          ${CMAKE_CURRENT_SOURCE_DIR}/rex_omp_declaration_copy_semantic_edges_input.c)
set_tests_properties(
  omp_lowering_rex_openmp_declaration_copy_semantic_edges
  PROPERTIES LABELS "rex;OpenMP;OMPLOWERING_CONTRACT")

foreach(_positive_mode IN ITEMS
    accept-direct
    accept-attributed-loop
    accept-basic-block
    accept-transform-wrapper
    accept-cxx-constexpr-factor
    accept-cxx-const-factor)
  add_test(
    NAME omp_lowering_rex_associated_loop_${_positive_mode}
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND $<TARGET_FILE:rex_omp_associated_loop_contract>
            --${_positive_mode}
            ${_omp_associated_loop_contract_input})
  set_tests_properties(
    omp_lowering_rex_associated_loop_${_positive_mode}
    PROPERTIES LABELS "rex;OMPLOWERING;OMPLOWERING_CONTRACT")
endforeach()

add_test(
  NAME omp_lowering_rex_c_const_integral_constant_is_rejected
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND ${BASH_EXECUTABLE} -c
    "ulimit -c 0; log=rex_c_const_integral_constant.log; set +e; \"$@\" --reject-c-const-factor \"${CMAKE_CURRENT_SOURCE_DIR}/rex_omp_c_const_integral_constant_input.c\" >\"$log\" 2>&1; status=$?; set -e; test $status -eq 134; test \"$(grep -Ec '^REX_OMP_LOWERING_INVARIANT\\[unroll-factor\\]: expression=0x[[:xdigit:]]+ kind=SgVarRefExp is not one exact positive target-ABI integral constant in \\[1,18446744073709551615\\]$' \"$log\")\" -eq 1"
    dummy
    $<TARGET_FILE:rex_omp_associated_loop_contract>)
set_tests_properties(
  omp_lowering_rex_c_const_integral_constant_is_rejected
  PROPERTIES LABELS "rex;death;OMPLOWERING;OMPLOWERING_CONTRACT")

set(_omp_associated_loop_death_cases
  "ambiguous|reject-ambiguous-block"
  "non_loop|reject-non-loop"
  "wrong_root|reject-wrong-root"
  "wrong_parent|reject-parent"
  "parallel_wrapper|reject-parallel-wrapper"
  "task_wrapper|reject-task-wrapper"
  "critical_wrapper|reject-critical-wrapper"
  "cycle|reject-cycle"
  "continue|reject-continue"
  "stale_constant_symbol|reject-stale-constant-symbol")
foreach(_case IN LISTS _omp_associated_loop_death_cases)
  string(REPLACE "|" ";" _fields "${_case}")
  list(GET _fields 0 _name)
  list(GET _fields 1 _mode)
  if(_name STREQUAL "ambiguous")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: associated-loop block=0x[[:xdigit:]]+ contains 2 statements instead of one exact child$")
  elseif(_name STREQUAL "non_loop")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: associated-loop path reaches unsupported node=0x[[:xdigit:]]+ kind=SgNullStatement$")
  elseif(_name STREQUAL "wrong_root")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: expected root=0x[[:xdigit:]]+ does not match directive=0x[[:xdigit:]]+ exact body=0x[[:xdigit:]]+$")
  elseif(_name STREQUAL "wrong_parent")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: child=0x[[:xdigit:]]+ kind=SgForStatement parent=0x[[:xdigit:]]+ does not match exact owner=0x[[:xdigit:]]+$")
  elseif(_name STREQUAL "parallel_wrapper")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: OpenMP wrapper=0x[[:xdigit:]]+ kind=SgOmpParallelStatement is not admitted by associated-loop path contract=1$")
  elseif(_name STREQUAL "task_wrapper")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: OpenMP wrapper=0x[[:xdigit:]]+ kind=SgOmpTaskStatement is not admitted by associated-loop path contract=1$")
  elseif(_name STREQUAL "critical_wrapper")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: OpenMP wrapper=0x[[:xdigit:]]+ kind=SgOmpCriticalStatement is not admitted by associated-loop path contract=1$")
  elseif(_name STREQUAL "cycle")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[associated-loop-contract\\]: associated-loop owner chain is cyclic at node=0x[[:xdigit:]]+ kind=SgBasicBlock$")
  elseif(_name STREQUAL "continue")
    set(_expected_diagnostic
      "^REX_AST_INVARIANT\\[loop-unrolling-continue\\]: loop=0x[[:xdigit:]]+ contains a continue targeting the loop\\; grouped unrolling cannot preserve that control edge$")
  elseif(_name STREQUAL "stale_constant_symbol")
    set(_expected_diagnostic
      "^REX_OMP_LOWERING_INVARIANT\\[unroll-factor\\]: expression=0x[[:xdigit:]]+ kind=SgVarRefExp is not one exact positive target-ABI integral constant in \\[1,18446744073709551615\\]$")
  else()
    message(FATAL_ERROR "unmapped associated-loop death case: ${_name}")
  endif()
  add_test(
    NAME omp_lowering_rex_associated_loop_${_name}_is_rejected
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE} -c
      "ulimit -c 0; log=rex_associated_loop_${_name}.log; set +e; \"$@\" --${_mode} \"${_omp_associated_loop_contract_input}\" >\"$log\" 2>&1; status=$?; set -e; test $status -eq 134; test \"$(grep -Ec '${_expected_diagnostic}' \"$log\")\" -eq 1"
      dummy
      $<TARGET_FILE:rex_omp_associated_loop_contract>)
  set_tests_properties(
    omp_lowering_rex_associated_loop_${_name}_is_rejected
    PROPERTIES LABELS "rex;death;OMPLOWERING;OMPLOWERING_CONTRACT")
endforeach()

# Messages for the compiler.  Only a fatal one stops it.
foreach(_case IN ITEMS "warning|0" "fatal|134|-DREX_GIVE_UP")
  string(REPLACE "|" ";" _fields "${_case}")
  list(POP_FRONT _fields _name _status)
  add_test(
    NAME omp_lowering_rex_error_directive_${_name}
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE} -c
      "ulimit -c 0; log=rex_error_directive_${_name}.log; \"$@\" >$log 2>&1; test $? -eq ${_status} || exit 1; grep -Fq '.c:3: warning: the \"first\" one' $log && grep -Fq '.c:6: warning: error directive' $log || exit 1; test $(grep -Fc '.c:8: error: the last one' $log) -eq $((${_status} / 134))"
      dummy
      $<TARGET_FILE:roseomp>
      -rose:openmp:lowering
      -rose:skipfinalCompileStep
      -rose:verbose 0
      ${_fields}
      -c ${_omp_test_dir}/rex_omp_lowering_error_directives.c)
  set_tests_properties(omp_lowering_rex_error_directive_${_name}
                       PROPERTIES LABELS "rex;OMPLOWERING")
endforeach()

add_test(
  NAME omp_lowering_rex_device_clause
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; output=rose_rex_omp_lowering_device_clause.c; rm -f $output; \"$@\"; for device in first 'first + 1' 'first + 2' 'first + 3' 'first + 4'; do grep -Fq \"__device_id = $device;\" $output; done"
    dummy
    $<TARGET_FILE:roseomp>
    -rose:openmp:lowering
    -rose:skipfinalCompileStep
    -rose:verbose 0
    -c ${_omp_test_dir}/rex_omp_lowering_device_clause.c)
set_tests_properties(omp_lowering_rex_device_clause
                     PROPERTIES LABELS "rex;OMPLOWERING")

# The compiler numbers the orders: 0 is relaxed, 3 release and 4 both.
add_test(
  NAME omp_lowering_rex_requires_order
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; output=rex_lib_rex_omp_lowering_requires_order.cu; rm -f $output; \"$@\"; for order in 'exchange(.*, 0, 4, 0)' 'store(.*, 3)' 'exchange(.*, 0, 0, 0)'; do test $(grep -c \"__atomic_.*$order\" $output) -eq 1; done"
    dummy
    $<TARGET_FILE:roseomp>
    -rose:openmp:lowering
    -rose:skipfinalCompileStep
    -rose:verbose 0
    -c ${_omp_test_dir}/rex_omp_lowering_requires_order.c)
set_tests_properties(omp_lowering_rex_requires_order
                     PROPERTIES LABELS "rex;OMPLOWERING")

# The types of an inline function must be the same in all files that define it.
add_test(
  NAME omp_lowering_rex_inline_function_types
  WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
  COMMAND ${BASH_EXECUTABLE} -c
    "set -e; dir=rex_inline_function_types; rm -rf $dir; mkdir $dir; cd $dir; for name in first second; do cp \"$2\" $name.cpp; \"$1\" -rose:openmp:lowering -rose:skipfinalCompileStep -rose:verbose 0 -c $name.cpp; for type in Shared Own; do grep -Eo \"struct $type[A-Za-z0-9_]+ {\" rose_$name.cpp >$name.$type; done; done; cmp first.Shared second.Shared; ! cmp -s first.Own second.Own"
    dummy
    $<TARGET_FILE:roseomp>
    ${_omp_test_dir}/rex_omp_lowering_inline_function_types.cpp)
set_tests_properties(omp_lowering_rex_inline_function_types
                     PROPERTIES LABELS "rex;OMPLOWERING")

# Lowering stops at clauses that it does not implement and that change what the
# program computes.
set(_omp_unsupported_clause_cases
  "lambda_this_copy|line 5: a lambda that captures `*this`|cpp"
# Lowering stops at what it does not implement if the program would compute
# something else without it.
  "array_type_in_loop_condition|line 4: a variable-length array type in this place|cpp"
  "array_type_in_loop_header|line 3: a variable-length array type in this place"
  "array_type_in_typeof|line 3: a variable-length array type in this place"
  "binding_bit_field|line 8: a bit-field that a structured binding outside of the region names|cpp"
  "binding_kernel|line 8: a structured binding in a target region|cpp"
  "binding_target|line 7: a structured binding in a target region|cpp"
  "binding_template|line 4: a structured binding outside of the region with a type that depends on a template parameter|cpp"
  "cancellation_target|line 6: an OpenMP construct in this place of a target region"
  "device_call|line 7: a call of the function twice in a target region"
  "device_critical|line 5: an OpenMP construct in this place of a target region"
  "device_error|line 5: an OpenMP construct in this place of a target region"
  "device_linear|line 4: a linear clause in a target region"
  "device_nested_loop|line 6: an OpenMP construct in this place of a target region"
  "device_pointer_loop|line 3: a loop over pointers or iterators on a device"
  "device_template|line 2: a target region in a template|cpp"
  "device_this|line 4: a use of the object of a member function in a target region|cpp"
  "device_variable_array|line 3: an array with variable bounds that is declared in a target region"
  "device_variable_array_copy|line 5: a private copy of an array with variable bounds in a target region"
  "name_of_typeof_array|line 5: a variable-length array type in this place"
  "error_message|line 3: a message for the compiler that is no string literal"
  "distribute_first_and_last|line 3: a firstprivate and lastprivate variable of a distributed loop"
  "function_variant|line 4: a declare variant directive"
  "lambda_constant|line 10: a constant that a lambda uses without a capture|cpp"
  "static_argument|line 7: a static variable of the function as a template argument|cpp"
  "lastprivate_conditional|line 3: a conditional lastprivate clause"
  "metadirective_host_architecture|line 2: a selector with an architecture that the host can have"
  "metadirective_declarative|line 3: a declarative directive as a variant"
  "metadirective_implementation|line 2: this selector for an implementation"
  "metadirective_device_condition|line 3: a selector for the device in a target region that can run on the host"
  "metadirective_isa|line 2: this selector for a device"
  "metadirective_simd_length|line 5: a selector with this construct"
  "metadirective_label|line 3: a label in the statement of several variants"
  "metadirective_static_variable|line 3: a static variable in the statement of several variants"
  "metadirective_target_device|line 3: a selector for a target device in a target region"
  "metadirective_thread_local_variable|line 3: a static variable in the statement of several variants|cpp"
  "local_prototype_overload|line 7: a function of a namespace that a block declares|cpp"
  "allocate_user_allocator|line 5: an allocator of the program"
  "iterator_form|line 6: this form of a loop over iterators|cpp"
  "pointer_loop_bounds|line 3: a loop over pointers or iterators whose bounds depend on another loop of the directive"
  "pointer_loop_doacross|line 3: a loop over pointers or iterators whose iterations wait for each other"
  "range_depends|line 5: a loop over a range that depends on another loop of the directive|cpp"
  "requires_implementation|line 1: an implementation-defined requirement"
  "requires_shared_memory|line 1: memory that the host shares with a device"
  "threadprivate_initializer|line 9: a thread-local variable of this function|cpp"
  "threadprivate_template|line 5: a thread-local variable of this function|cpp"
  "local_type_access|line 13: a local type that uses private or protected members|cpp"
  "local_type_nested|line 9: a declaration in a member function of a local class|cpp"
  "local_type_target|line 7: a local type of a function inside a class|cpp"
  "reduction_inscan|line 3: a reduction clause for scans"
  "reduction_through_pointers|line 2: a reduction through several pointers"
  "taskloop_first_and_last|line 3: a firstprivate and lastprivate variable of a taskloop"
  "task_detach|line 5: a detach clause"
  "teams_condition|line 3: an if clause for teams in a target region"
  "template_pack_type|line 7: a template parameter that depends on a parameter pack|cpp"
  "template_pack_values|line 4: a function parameter pack from outside of the region|cpp"
  "template_template_parameter|line 8: a variable with the type of a template template parameter that is declared|cpp"
  "template_packs|line 4: a template with several parameter packs|cpp"
  "template_renamed|line 8: a member function that renames the parameters of a partial specialization|cpp"
  "template_unnamed|line 5: the object of a class template with an unnamed parameter|cpp")
foreach(_case IN LISTS _omp_unsupported_clause_cases)
  string(REPLACE "|" ";" _fields "${_case}")
  list(GET _fields 0 _name)
  list(GET _fields 1 _reason)
  set(_extension c)
  list(LENGTH _fields _field_count)
  if(_field_count EQUAL 3)
    list(GET _fields 2 _extension)
  endif()
  add_test(
    NAME omp_lowering_rex_${_name}_is_rejected
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE} -c
      "ulimit -c 0; log=rex_${_name}.log; set +e; \"$@\" >\"$log\" 2>&1; status=$?; set -e; test $status -eq 134; grep -Fxq 'REX_OMP_LOWERING_UNSUPPORTED[clause]: ${_reason} cannot be lowered yet' \"$log\""
      dummy
      $<TARGET_FILE:roseomp>
      -rose:openmp:lowering
      -rose:skipfinalCompileStep
      -rose:verbose 0
      -I${ROSE_LLVM_OPENMP_INCLUDE_DIR}
      -c ${_omp_test_dir}/rex_omp_lowering_${_name}_invalid.${_extension})
  set_tests_properties(
    omp_lowering_rex_${_name}_is_rejected
    PROPERTIES LABELS "rex;death;OMPLOWERING")
endforeach()

set(_omp_legacy_labels
  OMPLOWERING
  OMPLOWERING_LEGACY)

set(_omp_sanitizer_test_environment)

if(ROSE_USE_SANITIZER AND ROSE_SANITIZERS)
  string(REPLACE ";" "," _omp_sanitizer_test_list "${ROSE_SANITIZERS}")
  list(APPEND _omp_sanitizer_test_environment
       "ROSE_TEST_SANITIZER_FLAGS=-fsanitize=${_omp_sanitizer_test_list}")
endif()

function(_set_omp_test_sanitizer_environment test_name)
  if(_omp_sanitizer_test_environment)
    set_property(TEST ${test_name} APPEND PROPERTY ENVIRONMENT
                 "${_omp_sanitizer_test_environment}")
  endif()
endfunction()

function(_omp_sanitize_name out_var specimen)
  set(_name ${specimen})
  string(REPLACE "." "_" _name ${_name})
  string(REPLACE "-" "_" _name ${_name})
  set(${out_var} ${_name} PARENT_SCOPE)
endfunction()

function(_label_omp_legacy test_name)
  set_property(TEST ${test_name} APPEND PROPERTY LABELS "${_omp_legacy_labels};OMPLOWERING_LEGACY_TRANSLATE")
endfunction()

function(_label_omp_compile_only test_name)
  set_property(TEST ${test_name} APPEND PROPERTY LABELS
               "${_omp_legacy_labels};OMPLOWERING_LEGACY_TRANSLATE;OMPLOWERING_COMPILE_ONLY")
endfunction()

function(_label_omp_semantic test_name)
  set_property(TEST ${test_name} APPEND PROPERTY LABELS "${_omp_legacy_labels};OMPLOWERING_SEMANTIC")
endfunction()

function(_label_omp_invariant test_name)
  set_property(TEST ${test_name} APPEND PROPERTY LABELS "${_omp_legacy_labels};OMPLOWERING_INVARIANT")
endfunction()

set(_omp_lowering_ctest_timeout_scale 1)
if(ROSE_USE_VALGRIND)
  if(DEFINED ROSE_CTEST_EXPLICIT_TIMEOUT_SCALE)
    set(_omp_lowering_ctest_timeout_scale ${ROSE_CTEST_EXPLICIT_TIMEOUT_SCALE})
  else()
    set(_omp_lowering_ctest_timeout_scale 4)
  endif()
endif()

function(_omp_scaled_ctest_timeout out_var timeout_seconds)
  if(NOT timeout_seconds MATCHES "^[0-9]+$")
    message(FATAL_ERROR "OpenMP lowering test timeout must be an integer: ${timeout_seconds}")
  endif()
  math(EXPR _timeout "${timeout_seconds} * ${_omp_lowering_ctest_timeout_scale}")
  set(${out_var} ${_timeout} PARENT_SCOPE)
endfunction()

function(_omp_set_test_timeout test_name timeout_seconds)
  _omp_scaled_ctest_timeout(_timeout ${timeout_seconds})
  set_tests_properties(${test_name} PROPERTIES TIMEOUT ${_timeout})
endfunction()

function(add_omp_translate_only_test test_name translator input_file work_subdir)
  add_test(
    NAME ${test_name}
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE} ${_omp_translate_script}
            ${translator}
            ${_omp_test_dir}/${input_file}
            ${_omp_lowering_test_output_dir}/${work_subdir}
            ${input_file})
  _omp_set_test_timeout(${test_name} 540)
  _label_omp_compile_only(${test_name})
endfunction()

function(add_omp_semantic_test test_name translator compiler input_file mode language
         work_subdir)
  add_test(
    NAME ${test_name}
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE} ${_omp_semantic_script}
            ${translator}
            ${compiler}
            ${_omp_test_dir}/${input_file}
            ${_omp_lowering_test_output_dir}/${work_subdir}
            ${mode}
            ${ROSE_LLVM_OPENMP_INCLUDE_DIR}
            ${ROSE_LLVM_OPENMP_RUNTIME_LIBRARY}
            ${_omp_lowering_inc}
            ${input_file}
            ${language}
            ${ROSE_OPENMP_VERSION}
            $<TARGET_FILE:xomp>)
  _omp_set_test_timeout(${test_name} 900)
  _set_omp_test_sanitizer_environment(${test_name})
  _label_omp_semantic(${test_name})
endfunction()

set(OMP_C_COMPILE_BASE_CASES
  alignment.c
  collapse.c
  dijkstra_open_mp.c
  dynamicChunk.c
  endif.c
  endif3.c
  full_verify.c
  include_header_only.c
  init.c
  lastprivateOrphaned.c
  linebreak.c
  master.c
  md_open_mp.c
  nowait.c
  ompfor5.c
  ompfor6.c
  ompfor7.c
  ompfor8.c
  parallel_pragma.c
  private-duplicate.c
  rex_omp_lowering_host_file.c
  rex_omp_lowering_large_array_reduction.c
  rex_omp_lowering_loop_transform_ownership.c
  rex_openmp_ordered_map_sections.c
  single2.c
  sizeof.c
  staticChunk.c
  task_array2.c
  task_orphaned.c
  task_underIf.c
  task_untied4.c
  task_wait.c
  task_wait2.c
  twoRegions.c)

set(OMP_C_RUNTIME_BASE_CASES
  rex_omp_induction_type.c
  3loops.c
  array_init.c
  array_init_2.c
  barrier.c
  critical.c
  critical_orphaned.c
  empty.c
  falsesharing.c
  firstPrivateArray.c
  firstPrivateArray_2.c
  firstlastprivate.c
  firstprivate.c
  flush.c
  get_max_threads.c
  hello-1.c
  hello-2.c
  hello-ordered.c
  hello.c
  jacobi-collapse.c
  jacobi.c
  lastprivate.c
  lastprivate0.c
  lockarray.c
  loop1.c
  masterSingle.c
  matrixmultiply.c
  multiple_return.c
  nestedpar.c
  nestedpar1.c
  omp1.c
  ompGetNumThreads.c
  ompfor.c
  ompfor2.c
  ompfor3.c
  ompfor4.c
  ompfor-default.c
  ompfor-decremental.c
  ompfor-static.c
  ompfor_c99.c
  omp_version.c
  ordered.c
  ordered2.c
  orphaned-directives.c
  parallel.c
  parallel-if.c
  parallel-if-numthreads.c
  parallel-numthreads.c
  parallel-reduction.c
  parallel-reduction2.c
  parallelfor.c
  parallelfor2.c
  parallelsections.c
  pi.c
  prettyfunc.c
  private.c
  privatej.c
  reduction-classic.c
  reduction.c
  reduction2.c
  rex_omp_unroll_exact_boundary.c
  rice1.c
  section.c
  section1.c
  set_num_threads.c
  single.c
  single3.c
  spmd1.c
  subteam.c
  subteam2.c
  task_largenumber.c
  task_outlining.c
  task_untied.c
  task_untied2.c
  task_untied3.c
  threadprivate.c
  threadprivate2.c
  threadprivate3.c)

set(OMP_CXX_COMPILE_BASE_CASES
  memberFunction.cpp
  memberFunction2.cpp
  rex_omp_lowering_target_after_headers.cpp
  rex_test2026_mapper_template_reachable_scope.cpp
  referenceType.cpp)

set(OMP_CXX_RUNTIME_BASE_CASES
  rex_openmp_task_object_lifetime.cpp
  rex_openmp_attribute_constructs.cpp
  rex_omp_induction_type.cpp
  hello1.cpp
  helloNested.cpp
  objectPrivate.cpp
  objectFirstPrivate.cpp
  objectLastprivate.cpp
  orphanedAtomic.cpp
  preprocessingInfo2.cpp
  rex_omp_lowering_typed_transform_constants.cpp
  task_link.cpp
  task_link2.cpp
  task_tree.cpp)

set(OMP_ACC_C_CASES)
set(OMP_ACC_CXX_CASES)

# Keep semantic-compare cases deterministic. Exclude tests such as private.c
# that intentionally read uninitialized private variables (undefined behavior).
set(OMP_C_SEMANTIC_CASES
  rex_omp_induction_type.c
  barrier.c
  flush.c
  hello.c
  matrixmultiply.c
  ompfor.c
  ompfor_c99.c
  ompfor3.c
  ompfor4.c
  ompfor-default.c
  ompfor-decremental.c
  ompfor-static.c
  omp_version.c
  parallel.c
  parallel-if.c
  parallel-if-numthreads.c
  parallel-numthreads.c
  parallel-reduction.c
  parallel-reduction2.c
  parallelfor2.c
  rex_omp_lowering_loop_transform_ownership.c
  rex_omp_unroll_exact_boundary.c
  reduction.c
  single.c)

set(OMP_CXX_SEMANTIC_CASES
  rex_openmp_task_object_lifetime.cpp
  rex_openmp_attribute_constructs.cpp
  rex_omp_induction_type.cpp
  hello1.cpp
  objectFirstPrivate.cpp
  objectLastprivate.cpp
  objectPrivate.cpp
  orphanedAtomic.cpp
  preprocessingInfo2.cpp
  rex_omp_lowering_typed_transform_constants.cpp)

set(OMP_C_INVARIANT_CASES
  rex_omp_induction_type.c
  barrier.c
  flush.c
  hello.c
  matrixmultiply.c
  ompfor.c
  ompfor_c99.c
  ompfor3.c
  ompfor4.c
  ompfor-default.c
  ompfor-decremental.c
  ompfor-static.c
  parallel.c
  parallel-if.c
  parallel-if-numthreads.c
  parallel-numthreads.c
  parallel-reduction.c
  parallel-reduction2.c
  parallelfor2.c
  private.c
  rex_omp_lowering_loop_transform_ownership.c
  rex_omp_unroll_exact_boundary.c
  reduction.c
  single.c
  single3.c
  ompfor5.c
  ompfor6.c
  ompfor7.c
  twoRegions.c)

set(OMP_CXX_INVARIANT_CASES
  rex_omp_induction_type.cpp
  hello1.cpp
  objectFirstPrivate.cpp
  objectLastprivate.cpp
  objectPrivate.cpp
  orphanedAtomic.cpp
  preprocessingInfo2.cpp
  rex_omp_lowering_typed_transform_constants.cpp)

set(OMP_C_ALL_CASES ${OMP_C_COMPILE_BASE_CASES} ${OMP_C_RUNTIME_BASE_CASES})
set(OMP_CXX_ALL_CASES ${OMP_CXX_COMPILE_BASE_CASES} ${OMP_CXX_RUNTIME_BASE_CASES})

list(REMOVE_DUPLICATES OMP_C_ALL_CASES)
list(REMOVE_DUPLICATES OMP_CXX_ALL_CASES)
list(REMOVE_DUPLICATES OMP_C_SEMANTIC_CASES)
list(REMOVE_DUPLICATES OMP_CXX_SEMANTIC_CASES)
list(REMOVE_DUPLICATES OMP_C_INVARIANT_CASES)
list(REMOVE_DUPLICATES OMP_CXX_INVARIANT_CASES)

foreach(testcode IN LISTS OMP_C_SEMANTIC_CASES OMP_C_INVARIANT_CASES)
  if(NOT testcode IN_LIST OMP_C_ALL_CASES)
    message(FATAL_ERROR "Case '${testcode}' is not in OMP_C_ALL_CASES")
  endif()
endforeach()

foreach(testcode IN LISTS OMP_CXX_SEMANTIC_CASES OMP_CXX_INVARIANT_CASES)
  if(NOT testcode IN_LIST OMP_CXX_ALL_CASES)
    message(FATAL_ERROR "Case '${testcode}' is not in OMP_CXX_ALL_CASES")
  endif()
endforeach()

set(OMP_LEGACY_CASE_MATRIX)
function(_append_omp_legacy_case specimen language profile mode invariant)
  list(APPEND OMP_LEGACY_CASE_MATRIX
       "${specimen}|${language}|${profile}|${mode}|${invariant}")
  set(OMP_LEGACY_CASE_MATRIX "${OMP_LEGACY_CASE_MATRIX}" PARENT_SCOPE)
endfunction()

foreach(testcode IN LISTS OMP_C_ALL_CASES)
  set(_profile compile_only)
  if(testcode IN_LIST OMP_C_SEMANTIC_CASES)
    set(_profile semantic)
  endif()
  set(_invariant off)
  if(testcode IN_LIST OMP_C_INVARIANT_CASES)
    set(_invariant on)
  endif()
  _append_omp_legacy_case(${testcode} c ${_profile} sort ${_invariant})
endforeach()

foreach(testcode IN LISTS OMP_CXX_ALL_CASES)
  set(_profile compile_only)
  if(testcode IN_LIST OMP_CXX_SEMANTIC_CASES)
    set(_profile semantic)
  endif()
  set(_invariant off)
  if(testcode IN_LIST OMP_CXX_INVARIANT_CASES)
    set(_invariant on)
  endif()
  _append_omp_legacy_case(${testcode} cxx ${_profile} sort ${_invariant})
endforeach()

if(NOT ROSE_LLVM_CLANG_C_DRIVER OR
   NOT IS_ABSOLUTE "${ROSE_LLVM_CLANG_C_DRIVER}" OR
   NOT EXISTS "${ROSE_LLVM_CLANG_C_DRIVER}")
  message(FATAL_ERROR
    "Legacy C lowering semantic tests require the exact Clang driver owned "
    "by the loaded frontend package: '${ROSE_LLVM_CLANG_C_DRIVER}'")
endif()
if(NOT ROSE_LLVM_OPENMP_INCLUDE_DIR OR NOT EXISTS "${ROSE_LLVM_OPENMP_INCLUDE_DIR}/omp.h")
  message(FATAL_ERROR
    "Legacy lowering semantic tests require the exact frontend OpenMP header: "
    "'${ROSE_LLVM_OPENMP_INCLUDE_DIR}/omp.h'")
endif()
if(NOT ROSE_LLVM_OPENMP_RUNTIME_LIBRARY OR
   NOT EXISTS "${ROSE_LLVM_OPENMP_RUNTIME_LIBRARY}")
  message(FATAL_ERROR
    "Legacy lowering semantic tests require the exact frontend OpenMP "
    "runtime library")
endif()

add_omp_semantic_test(
  omp_lowering_c_semantic_rex_openmp_task_capture_lifetime
  $<TARGET_FILE:roseomp>
  ${ROSE_LLVM_CLANG_C_DRIVER}
  rex_openmp_task_capture_lifetime.c
  exact
  c
  task_capture_lifetime)
add_omp_semantic_test(
  omp_lowering_c_semantic_ordered_exact
  $<TARGET_FILE:roseomp>
  ${ROSE_LLVM_CLANG_C_DRIVER}
  ordered.c
  exact
  c
  ordered_exact)

if(NOT ROSE_LLVM_CLANG_CXX_DRIVER OR
   NOT IS_ABSOLUTE "${ROSE_LLVM_CLANG_CXX_DRIVER}" OR
   NOT EXISTS "${ROSE_LLVM_CLANG_CXX_DRIVER}")
  message(FATAL_ERROR
    "Legacy C++ lowering semantic tests require the exact Clang++ driver "
    "owned by the loaded frontend package: "
    "'${ROSE_LLVM_CLANG_CXX_DRIVER}'")
endif()

if(ENABLE-C AND
   CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
  set(_omp_simd_x86_target_args
    -target x86_64-unknown-linux-gnu)
  add_omp_semantic_test(
    omp_lowering_cxx_semantic_rex_omp_simd_reduction_identity_cpp
    $<TARGET_FILE:rex_omp_simd_addr3_translator>
    ${ROSE_LLVM_CLANG_CXX_DRIVER}
    rex_omp_simd_reduction_identity.cpp
    exact
    cxx
    simd_addr3/rex_omp_simd_reduction_identity_cpp)
  add_omp_semantic_test(
    omp_lowering_c_semantic_rex_omp_simd_ordered_runtime_c
    $<TARGET_FILE:rex_omp_simd_addr3_translator>
    ${ROSE_LLVM_CLANG_C_DRIVER}
    rex_omp_simd_ordered_runtime.c
    exact
    c
    simd_addr3/rex_omp_simd_ordered_runtime_c)
  add_omp_semantic_test(
    omp_lowering_c_semantic_rex_omp_simd_clauses_c
    $<TARGET_FILE:rex_omp_simd_addr3_translator>
    ${ROSE_LLVM_CLANG_C_DRIVER}
    rex_omp_simd_clauses.c
    exact
    c
    simd_addr3/rex_omp_simd_clauses_c)
  add_omp_semantic_test(
    omp_lowering_c_semantic_rex_omp_simd_macros_c
    $<TARGET_FILE:rex_omp_simd_addr3_translator>
    ${ROSE_LLVM_CLANG_C_DRIVER}
    rex_omp_simd_macros.c
    exact
    c
    simd_addr3/rex_omp_simd_macros_c)
  add_omp_semantic_test(
    omp_lowering_c_semantic_rex_omp_simd_nested_blocks_c
    $<TARGET_FILE:rex_omp_simd_addr3_translator>
    ${ROSE_LLVM_CLANG_C_DRIVER}
    rex_omp_simd_nested_blocks.c
    exact
    c
    simd_addr3/rex_omp_simd_nested_blocks_c)
  add_omp_semantic_test(
    omp_lowering_c_semantic_rex_omp_simd_strides_c
    $<TARGET_FILE:rex_omp_simd_addr3_translator>
    ${ROSE_LLVM_CLANG_C_DRIVER}
    rex_omp_simd_strides.c
    exact
    c
    simd_addr3/rex_omp_simd_strides_c)

  set(_omp_simd_length_cases
    "absent|rex_omp_simd_length_absent.c|_mm512_loadu_ps"
    "simdlen|rex_omp_simd_length_simdlen.c|_mm256_loadu_ps"
    "safelen|rex_omp_simd_length_safelen.c|_mm_loadu_ps"
    "both|rex_omp_simd_length_both.c|_mm_loadu_ps"
    "remainder|rex_omp_simd_length_remainder.c|index < 18 && (unsigned int)18 - (unsigned int)index > 15"
    "range|rex_omp_simd_length_range.c|index < end && (unsigned int)end - (unsigned int)index > 15")
  foreach(_case IN LISTS _omp_simd_length_cases)
    string(REPLACE "|" ";" _fields "${_case}")
    list(GET _fields 0 _name)
    list(GET _fields 1 _source)
    list(GET _fields 2 _intrinsic)
    set(_output
      ${_omp_lowering_test_output_dir}/rose_rex_omp_simd_length_${_name}.c)
    add_test(
      NAME omp_lowering_rex_simd_length_${_name}
      WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
      COMMAND ${BASH_EXECUTABLE} -c
        "set -e; output=\"$1\"; expected=\"$2\"; shift 2; rm -f \"$output\"; \"$@\" -rose:simd:intel-avx -rose:openmp:lowering -rose:skipfinalCompileStep -rose:verbose 0 -rose:output \"$output\" -c \"${_omp_test_dir}/${_source}\"; test -s \"$output\"; grep -Fq \"$expected\" \"$output\""
        dummy
        ${_output}
        ${_intrinsic}
        $<TARGET_FILE:rex_omp_simd_addr3_translator>
        ${_omp_simd_x86_target_args})
    set_tests_properties(
      omp_lowering_rex_simd_length_${_name}
      PROPERTIES LABELS "rex;OMPLOWERING;OMPLOWERING_SIMD")
  endforeach()

  set(_omp_simd_two_region_output
      ${_omp_lowering_test_output_dir}/rose_rex_omp_simd_two_region_reduction.c)
  add_test(
    NAME omp_lowering_rex_simd_two_region_reduction_ownership
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE} -c
      "set -e; output=\"$1\"; shift; rm -f \"$output\"; MALLOC_PERTURB_=165 \"$@\" -rose:simd:intel-avx -rose:openmp:lowering -rose:skipfinalCompileStep -rose:verbose 0 -rose:output \"$output\" -c \"${_omp_test_dir}/rex_omp_simd_two_region_reduction.c\"; test -s \"$output\"; test \"$(grep -Fc '_mm512_setzero_ps' \"$output\")\" -eq 2"
      dummy
      ${_omp_simd_two_region_output}
      $<TARGET_FILE:rex_omp_simd_addr3_translator>
      ${_omp_simd_x86_target_args})
  set_tests_properties(
    omp_lowering_rex_simd_two_region_reduction_ownership
    PROPERTIES LABELS "rex;OMPLOWERING;OMPLOWERING_SIMD")

  set(_omp_simd_death_cases
    "strided|rex_omp_simd_strided_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-address\\]: node=0x[[:xdigit:]]+ kind=SgMultiplyOp uses a non-affine index operation$"
    "runtime_index|rex_omp_simd_runtime_index_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-address\\]: expression=0x[[:xdigit:]]+ kind=SgCastExp is not one exact target-ABI integral constant expression$"
    "mixed_type|rex_omp_simd_mixed_type_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-type\\]: node=0x[[:xdigit:]]+ kind=SgCastExp is not an exact no-op scalar cast$"
    "mixed_lane_width|rex_omp_simd_mixed_lane_width_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[intel-simd-width\\]: region mixes 32-bit and 64-bit lane widths before emission$"
    "value_cast|rex_omp_simd_value_cast_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-type\\]: node=0x[[:xdigit:]]+ kind=SgCastExp is not an exact no-op scalar cast$"
    "induction_scalar|rex_omp_simd_induction_scalar_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-expression\\]: node=0x[[:xdigit:]]+ kind=SgVarRefExp uses the induction variable as a scalar broadcast$"
    "length_order|rex_omp_simd_length_order_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-length\\]: node=0x[[:xdigit:]]+ kind=SgOmpSimdStatement has simdlen greater than safelen$"
    "duplicate_length_clause|rex_omp_simd_length_duplicate_invalid.c|^REX_OMP_AST_INVARIANT\\[parse\\]: 1:29: OpenMP clause Simdlen may not be repeated on Simd$"
    "length_unsupported|rex_omp_simd_length_unsupported_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-length\\]: node=0x[[:xdigit:]]+ kind=SgOmpSimdStatement requests a width unsupported by the exact Intel SIMD backend$"
    "safelen_too_small|rex_omp_simd_safelen_too_small_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[omp-simd-length\\]: node=0x[[:xdigit:]]+ kind=SgOmpSimdStatement has no Intel SIMD width that satisfies safelen$")
  foreach(_case IN LISTS _omp_simd_death_cases)
    string(REPLACE "|" ";" _fields "${_case}")
    list(GET _fields 0 _name)
    list(GET _fields 1 _source)
    list(GET _fields 2 _expected_diagnostic)
    add_test(
      NAME omp_lowering_rex_simd_${_name}_is_rejected
      WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
      COMMAND ${BASH_EXECUTABLE} -c
        "ulimit -c 0; log=rex_simd_${_name}.log; set +e; \"$@\" -rose:simd:intel-avx -rose:openmp:lowering -rose:skipfinalCompileStep -rose:verbose 0 -c \"${_omp_test_dir}/${_source}\" >\"$log\" 2>&1; status=$?; set -e; test $status -eq 134; test \"$(grep -Ec '${_expected_diagnostic}' \"$log\")\" -eq 1"
        dummy
        $<TARGET_FILE:rex_omp_simd_addr3_translator>
        ${_omp_simd_x86_target_args})
    set_tests_properties(
      omp_lowering_rex_simd_${_name}_is_rejected
      PROPERTIES LABELS "rex;death;OMPLOWERING;OMPLOWERING_SIMD")
  endforeach()

  rex_require_clang_resource_directory("${ROSE_LLVM_CLANG_CXX_DRIVER}"
    _clang_resource_dir)
  set(_clang_immintrin_header
    "${_clang_resource_dir}/include/immintrin.h")
  if(NOT EXISTS "${_clang_immintrin_header}")
    message(FATAL_ERROR
      "Clang resource directory has no immintrin.h: ${_clang_resource_dir}")
  endif()
  file(RELATIVE_PATH _clang_immintrin_relative
    "${_omp_lowering_test_output_dir}" "${_clang_immintrin_header}")

  add_test(
    NAME omp_lowering_rex_simd_intel_target_mismatch_is_rejected
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE} -c
      "ulimit -c 0; set -euo pipefail; translator=\"$1\"; source=\"${_omp_test_dir}/rex_omp_simd_length_absent.c\"; expected=\"REX_FRONTEND_INVARIANT[intel-simd-target]: forced immintrin.h requires an exact x86 or x86_64 frontend target, but Clang selected 'aarch64-unknown-linux-gnu'\"; run_case() { name=\"$1\"; shift; log=\"rex_simd_intel_target_mismatch_$name.log\"; rm -f \"$log\"; set +e; \"$translator\" -target aarch64-unknown-linux-gnu \"$@\" -rose:openmp:lowering -rose:skipfinalCompileStep -rose:verbose 0 -c \"$source\" >\"$log\" 2>&1; status=$?; set -e; test $status -eq 134; test \"$(grep -Fxc \"$expected\" \"$log\")\" -eq 1; }; run_case injected -rose:simd:intel-avx; run_case basename -include immintrin.h; run_case relative -include \"${_clang_immintrin_relative}\"; run_case absolute -include \"${_clang_immintrin_header}\"; run_case joined \"-include${_clang_immintrin_header}\""
      dummy
      $<TARGET_FILE:rex_omp_simd_addr3_translator>)
  set_tests_properties(
    omp_lowering_rex_simd_intel_target_mismatch_is_rejected
    PROPERTIES LABELS "rex;death;CFE;OMPLOWERING;OMPLOWERING_SIMD")
endif()

if(ENABLE-C)
  set(_omp_integral_constant_death_cases
    "plain_char|rex_omp_unroll_plain_char_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[unroll-factor\\]: expression=0x[[:xdigit:]]+ kind=SgVarRefExp is not one exact positive target-ABI integral constant in \\[1,18446744073709551615\\]$"
    "negative_shift|rex_omp_unroll_negative_shift_invalid.c|^REX_OMP_LOWERING_INVARIANT\\[unroll-factor\\]: expression=0x[[:xdigit:]]+ kind=SgRshiftOp is not one exact positive target-ABI integral constant in \\[1,18446744073709551615\\]$")
  foreach(_case IN LISTS _omp_integral_constant_death_cases)
    string(REPLACE "|" ";" _fields "${_case}")
    list(GET _fields 0 _name)
    list(GET _fields 1 _source)
    list(GET _fields 2 _expected_diagnostic)
    add_test(
      NAME omp_lowering_rex_integral_constant_${_name}_is_rejected
      WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
      COMMAND ${BASH_EXECUTABLE} -c
        "ulimit -c 0; log=rex_integral_constant_${_name}.log; set +e; \"$@\" -rose:openmp:lowering -rose:skipfinalCompileStep -rose:verbose 0 -c \"${_omp_test_dir}/${_source}\" >\"$log\" 2>&1; status=$?; set -e; test $status -eq 134; test \"$(grep -Ec '${_expected_diagnostic}' \"$log\")\" -eq 1"
        dummy
        $<TARGET_FILE:roseomp>)
    set_tests_properties(
      omp_lowering_rex_integral_constant_${_name}_is_rejected
      PROPERTIES LABELS "rex;death;OMPLOWERING;OMPLOWERING_CONSTANT")
  endforeach()

  foreach(_case_entry IN LISTS OMP_LEGACY_CASE_MATRIX)
    string(REPLACE "|" ";" _case_fields "${_case_entry}")
    list(GET _case_fields 0 testcode)
    list(GET _case_fields 1 _language)
    list(GET _case_fields 2 _profile)
    list(GET _case_fields 3 _mode)
    list(GET _case_fields 4 _invariant)

    _omp_sanitize_name(_omp_name ${testcode})
    if(_language STREQUAL "c")
      set(_compiler ${ROSE_LLVM_CLANG_C_DRIVER})
    elseif(_language STREQUAL "cxx")
      set(_compiler ${ROSE_LLVM_CLANG_CXX_DRIVER})
    else()
      message(FATAL_ERROR "Unexpected language '${_language}' in OMP_LEGACY_CASE_MATRIX")
    endif()

    if(_profile STREQUAL "semantic")
      add_omp_semantic_test(
        omp_lowering_${_language}_semantic_${_omp_name}
        $<TARGET_FILE:roseomp>
        ${_compiler}
        ${testcode}
        ${_mode}
        ${_language}
        legacy_semantic/${_language}/${_omp_name})
    else()
      add_omp_translate_only_test(
        omp_lowering_${_language}_compile_only_${_omp_name}
        $<TARGET_FILE:roseomp>
        ${testcode}
        legacy_compile_only/${_language}/${_omp_name})
    endif()

    if(_invariant STREQUAL "on")
      set(_invariant_dep
          omp_lowering_${_language}_compile_only_${_omp_name})
      if(_profile STREQUAL "semantic")
        set(_invariant_dep
            omp_lowering_${_language}_semantic_${_omp_name})
      endif()

      add_test(
        NAME omp_lowering_invariant_${_omp_name}
        WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
        COMMAND ${BASH_EXECUTABLE} ${_omp_invariant_script}
                $<TARGET_FILE:roseomp>
                ${_omp_test_dir}/${testcode}
                ${_omp_lowering_test_output_dir}/legacy_invariants/${_omp_name}
                ${testcode})
      set_tests_properties(
        omp_lowering_invariant_${_omp_name}
        PROPERTIES
          DEPENDS ${_invariant_dep})
      _omp_set_test_timeout(omp_lowering_invariant_${_omp_name} 540)
      _label_omp_invariant(omp_lowering_invariant_${_omp_name})
    endif()
  endforeach()

  # The host functions of these files and the outlined ones both compile.
  foreach(_case full_verify rex_omp_lowering_host_file)
    set(_case_dir
        ${_omp_lowering_test_output_dir}/legacy_compile_only/c/${_case}_c)
    string(REGEX REPLACE "^rex_omp_" "" _name ${_case})
    set_tests_properties(omp_lowering_c_compile_only_${_case}_c
      PROPERTIES FIXTURES_SETUP rex_omp_${_name}_sources)
    add_test(NAME rex_omp_${_name}_host_compile
      COMMAND ${ROSE_LLVM_CLANG_C_DRIVER} -std=c11 -fopenmp
        -I${_omp_lowering_inc}
        -c ${_case_dir}/rose_${_case}.c
        -o ${_case_dir}/native_host.o)
    add_test(NAME rex_omp_${_name}_outlined_compile
      COMMAND ${ROSE_LLVM_CLANG_C_DRIVER} -std=c11 -fopenmp
        -I${_omp_lowering_inc}
        -c ${_case_dir}/rex_lib_${_case}.c
        -o ${_case_dir}/native_outlined.o)
    set_tests_properties(rex_omp_${_name}_host_compile
      rex_omp_${_name}_outlined_compile
      PROPERTIES FIXTURES_REQUIRED rex_omp_${_name}_sources
        TIMEOUT 120 LABELS "rex;OMPLOWERING;OMPLOWERING_GENERATED_COMPILE")
  endforeach()

  set(_loop_transform_ownership_name
      rex_omp_lowering_loop_transform_ownership_c)
  set(_loop_transform_ownership_translate_test
      omp_lowering_c_semantic_${_loop_transform_ownership_name})
  set(_loop_transform_ownership_generated_source
      ${_omp_lowering_test_output_dir}/legacy_semantic/c/${_loop_transform_ownership_name}/rose_rex_omp_lowering_loop_transform_ownership.c)
  add_test(
    NAME omp_lowering_c_generated_compile_${_loop_transform_ownership_name}
    COMMAND ${ROSE_LLVM_CLANG_C_DRIVER}
            -std=c11
            -fsyntax-only
            -I${_omp_lowering_inc}
            ${_loop_transform_ownership_generated_source})
  set_tests_properties(
    omp_lowering_c_generated_compile_${_loop_transform_ownership_name}
    PROPERTIES
      DEPENDS ${_loop_transform_ownership_translate_test})
  _omp_set_test_timeout(
    omp_lowering_c_generated_compile_${_loop_transform_ownership_name} 120)
  set_property(
    TEST omp_lowering_c_generated_compile_${_loop_transform_ownership_name}
    APPEND PROPERTY LABELS
           "${_omp_legacy_labels};OMPLOWERING_GENERATED_COMPILE")

  foreach(testcode IN LISTS OMP_ACC_C_CASES)
    _omp_sanitize_name(_omp_name ${testcode})
    add_omp_translate_only_test(
      omp_acc_lowering_c_compile_only_${_omp_name}
      $<TARGET_FILE:roseompacc>
      ${testcode}
      legacy_compile_only/acc_c/${_omp_name})
  endforeach()

  foreach(testcode IN LISTS OMP_ACC_CXX_CASES)
    _omp_sanitize_name(_omp_name ${testcode})
    add_omp_translate_only_test(
      omp_acc_lowering_cxx_compile_only_${_omp_name}
      $<TARGET_FILE:roseompacc>
      ${testcode}
      legacy_compile_only/acc_cxx/${_omp_name})
  endforeach()

  add_test(
    NAME omp_lowering_mapper_semantic_rex_openmp_target_update_distinct_items
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_mapper_lowering_check.sh
            $<TARGET_FILE:roseomp>
            ${_omp_test_dir}/rex_openmp_target_update_distinct_items.c
            ${_omp_lowering_test_output_dir}/mapper_semantic/rex_openmp_target_update_distinct_items
            rex_openmp_target_update_distinct_items.c)
  _omp_set_test_timeout(
    omp_lowering_mapper_semantic_rex_openmp_target_update_distinct_items 540)
  _label_omp_semantic(
    omp_lowering_mapper_semantic_rex_openmp_target_update_distinct_items)

  add_test(
    NAME ASTJSON_omp_lowering_mapper_semantic_rex_openmp_target_update_distinct_items
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${_omp_mapper_checkpoint_script}
            $<TARGET_FILE:roseomp>
            ${_omp_test_dir}/rex_openmp_target_update_distinct_items.c
            ${_omp_lowering_test_output_dir}/ast-json/mapper_semantic/rex_openmp_target_update_distinct_items
            rex_openmp_target_update_distinct_items.c)
  set_tests_properties(
    ASTJSON_omp_lowering_mapper_semantic_rex_openmp_target_update_distinct_items
    PROPERTIES
      LABELS "ASTJSON;OMPLOWERING;OMPLOWERING_SEMANTIC")
  _omp_set_test_timeout(
    ASTJSON_omp_lowering_mapper_semantic_rex_openmp_target_update_distinct_items
    540)

  add_test(
    NAME omp_lowering_rex_implicit_map_types_cpp
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_map_types_check.sh
            $<TARGET_FILE:roseomp>
            ${_omp_test_dir}/rex_omp_lowering_implicit_map_types.cpp
            ${_omp_lowering_test_output_dir}/map_types/implicit
            rex_omp_lowering_implicit_map_types.cpp)
  _omp_set_test_timeout(omp_lowering_rex_implicit_map_types_cpp 540)
  _label_omp_semantic(omp_lowering_rex_implicit_map_types_cpp)

  add_test(
    NAME omp_lowering_rex_test2026_deterministic_capture_order_cpp
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${_omp_deterministic_script}
            $<TARGET_FILE:roseomp>
            ${_omp_test_dir}/rex_test2026_omp_lowering_deterministic_capture_order.cpp
            ${_omp_lowering_test_output_dir}/deterministic/capture_order
            rex_test2026_omp_lowering_deterministic_capture_order.cpp
            none)
  set_tests_properties(
    omp_lowering_rex_test2026_deterministic_capture_order_cpp
    PROPERTIES
      LABELS "OMPLOWERING;OMPLOWERING_DETERMINISTIC")
  _omp_set_test_timeout(omp_lowering_rex_test2026_deterministic_capture_order_cpp 540)

  add_test(
    NAME omp_lowering_rex_test2026_deterministic_root_order_cpp
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${_omp_deterministic_script}
            $<TARGET_FILE:roseomp>
            ${_omp_test_dir}/rex_test2026_omp_lowering_deterministic_root_order.cpp
            ${_omp_lowering_test_output_dir}/deterministic/root_order
            rex_test2026_omp_lowering_deterministic_root_order.cpp
            none)
  set_tests_properties(
    omp_lowering_rex_test2026_deterministic_root_order_cpp
    PROPERTIES
      LABELS "OMPLOWERING;OMPLOWERING_DETERMINISTIC")
  _omp_set_test_timeout(omp_lowering_rex_test2026_deterministic_root_order_cpp 540)

  add_test(
    NAME ASTJSON_omp_lowering_rex_test2026_deterministic_root_order_cpp
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${_omp_deterministic_script}
            $<TARGET_FILE:roseomp>
            ${_omp_test_dir}/rex_test2026_omp_lowering_deterministic_root_order.cpp
            ${_omp_lowering_test_output_dir}/deterministic/root_order_ast_json
            rex_test2026_omp_lowering_deterministic_root_order.cpp
            all)
  set_tests_properties(
    ASTJSON_omp_lowering_rex_test2026_deterministic_root_order_cpp
    PROPERTIES
      LABELS "ASTJSON;OMPLOWERING;OMPLOWERING_DETERMINISTIC")
  _omp_set_test_timeout(ASTJSON_omp_lowering_rex_test2026_deterministic_root_order_cpp 540)

  add_test(
    NAME omp_acc_lowering_c_typed_launch_bounds
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_rex_typed_launch_bounds_check.sh
            $<TARGET_FILE:roseompacc>
            ${_omp_test_dir}/rex_omp_lowering_typed_launch_bounds.c
            ${_omp_lowering_test_output_dir}/acc_c/typed_launch_bounds
            rex_omp_lowering_typed_launch_bounds.c)
  _omp_set_test_timeout(omp_acc_lowering_c_typed_launch_bounds 540)
  _label_omp_compile_only(omp_acc_lowering_c_typed_launch_bounds)

  add_test(
    NAME omp_acc_lowering_c_compile_only_target_literal_scalar
    WORKING_DIRECTORY ${_omp_lowering_test_output_dir}
    COMMAND ${BASH_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_literal_target_param_check.sh
            $<TARGET_FILE:roseompacc>
            ${_omp_test_dir}/target_literal_scalar.c
            ${_omp_lowering_test_output_dir}/acc_c/target_literal_scalar
            target_literal_scalar.c)
  _omp_set_test_timeout(omp_acc_lowering_c_compile_only_target_literal_scalar 540)
  _label_omp_compile_only(omp_acc_lowering_c_compile_only_target_literal_scalar)
endif()
