set(OMP_LOWERING_CPU_EXACT_CASES
    barrier.c
    parallel.c
    parallel-if.c
    parallel-if-numthreads.c
    parallel-numthreads.c
    parallel-reduction.c
    parallel-reduction2.c
    parallelfor2.c
    rex_omp_lowering_allocate.c
    rex_omp_lowering_array_parameters.cpp
    rex_omp_lowering_array_reductions.c
    rex_omp_lowering_array_reductions.cpp
    rex_omp_lowering_array_typedefs.cpp
    rex_omp_lowering_base_members.cpp
    rex_omp_lowering_cancellation.c
    rex_omp_lowering_called_templates.cpp
    rex_omp_lowering_casts.cpp
    rex_omp_lowering_clause_members.cpp
    rex_omp_lowering_clause_pointers.c
    rex_omp_lowering_clause_this.cpp
    rex_omp_lowering_clause_type_operators.c
    rex_omp_lowering_bit_int.c
    rex_omp_lowering_clause_types.cpp
    rex_omp_collapse_constant_expression.c
    rex_omp_lowering_collapse.c
    rex_omp_lowering_compound_literals.c
    rex_omp_lowering_compound_literals.cpp
    rex_omp_lowering_constant_arrays.c
    rex_omp_lowering_constants.cpp
    rex_omp_lowering_constructor_functions.c
    rex_omp_lowering_copyin.c
    rex_omp_lowering_copied_expressions.cpp
    rex_omp_lowering_copyin.cpp
    rex_omp_lowering_copyprivate.c
    rex_omp_lowering_copyprivate.cpp
    rex_omp_lowering_critical_locks.c
    rex_omp_lowering_declaration_groups.c
    rex_omp_lowering_declared_enums.c
    rex_omp_lowering_declared_enums.cpp
    rex_omp_lowering_deduced_types.cpp
    rex_omp_lowering_declare_simd.c
    rex_omp_lowering_declare_simd.cpp
    rex_omp_lowering_default_clause.c
    rex_omp_lowering_dependent_bounds.cpp
    rex_omp_lowering_dependent_clauses.cpp
    rex_omp_lowering_device_arguments.c
    rex_omp_lowering_device_atomics.c
    rex_omp_lowering_device_classes.cpp
    rex_omp_lowering_device_conditions.c
    rex_omp_lowering_device_constants.cpp
    rex_omp_lowering_device_data.c
    rex_omp_lowering_device_deduced_types.cpp
    rex_omp_lowering_device_dependences.c
    rex_omp_lowering_device_globals.cpp
    rex_omp_lowering_device_loops.c
    rex_omp_lowering_device_mappers.c
    rex_omp_lowering_mappers.cpp
    rex_omp_lowering_device_members.c
    rex_omp_lowering_device_outer_names.cpp
    rex_omp_lowering_device_reductions.c
    rex_omp_lowering_device_regions.c
    rex_omp_lowering_device_shared.c
    rex_omp_lowering_device_simd.c
    rex_omp_lowering_device_thread_counts.c
    rex_omp_lowering_device_variable_arrays.c
    rex_omp_lowering_doacross.c
    rex_omp_lowering_commented_types.c
    rex_omp_lowering_commented_types.cpp
    rex_omp_lowering_directives_in_loops.c
    rex_omp_lowering_directives_in_loops.cpp
    rex_omp_lowering_extern_declarations.c
    rex_omp_lowering_extern_declarations.cpp
    rex_omp_lowering_first_section.c
    rex_omp_lowering_function_names.c
    rex_omp_lowering_function_specializations.cpp
    rex_omp_lowering_function_types.cpp
    rex_omp_lowering_function_names.cpp
    rex_omp_lowering_header_names.c
    rex_omp_lowering_header_names.cpp
    rex_omp_lowering_header_tags.c
    rex_omp_lowering_labels.c
    rex_omp_lowering_labels.cpp
    rex_omp_lowering_lambda_regions.cpp
    rex_omp_lowering_lambda_scopes.cpp
    rex_omp_lowering_lambda_types.cpp
    rex_omp_lowering_lambdas.cpp
    rex_omp_lowering_library_templates.cpp
    rex_omp_lowering_for_simd.c
    rex_omp_lowering_function_pointers.c
    rex_omp_lowering_included_code.c
    rex_omp_lowering_included_code.cpp
    rex_omp_lowering_inner_indices.c
    rex_omp_lowering_integer_constants.cpp
    rex_omp_lowering_lastprivate.c
    rex_omp_lowering_lastprivate.cpp
    rex_omp_lowering_linear.c
    rex_omp_lowering_iterator_loops.cpp
    rex_omp_lowering_range_loops.cpp
    rex_omp_lowering_loop_bounds.c
    rex_omp_lowering_local_arguments.cpp
    rex_omp_lowering_local_prototypes.c
    rex_omp_lowering_local_prototypes.cpp
    rex_omp_lowering_local_types.c
    rex_omp_lowering_local_types.cpp
    rex_omp_lowering_local_macros.c
    rex_omp_lowering_local_macros.cpp
    rex_omp_lowering_macro_types.c
    rex_omp_lowering_macro_types.cpp
    rex_omp_lowering_loop.c
    rex_omp_lowering_loop_pragmas.c
    rex_omp_lowering_negative_strides.c
    rex_omp_lowering_pointer_loops.c
    rex_omp_lowering_pointer_loops.cpp
    rex_omp_lowering_macro_calls.c
    rex_omp_lowering_macro_calls.cpp
    rex_omp_lowering_moved_names.cpp
    rex_omp_lowering_masked_scope.cpp
    rex_omp_lowering_member_index_types.cpp
    rex_omp_lowering_member_functions.cpp
    rex_omp_lowering_nested_clauses.c
    rex_omp_lowering_pragma_operator.c
    rex_omp_lowering_pragma_operator.cpp
    rex_omp_lowering_namespace_aliases.cpp
    rex_omp_lowering_array_references.cpp
    rex_omp_lowering_rvalue_references.cpp
    rex_omp_lowering_dependent_members.cpp
    rex_omp_lowering_object_arrays.cpp
    rex_omp_lowering_parameter_names.cpp
    rex_omp_lowering_outer_names.cpp
    rex_omp_lowering_preprocessor_conditionals.c
    rex_omp_lowering_private_members.cpp
    rex_omp_lowering_reduction_limits.c
    rex_omp_lowering_reduction_operators.c
    rex_omp_lowering_overloaded_calls.cpp
    rex_omp_lowering_region_declarations.cpp
    rex_omp_lowering_region_prototypes.c
    rex_omp_lowering_region_prototypes.cpp
    rex_omp_lowering_register_variables.c
    rex_omp_lowering_requires.c
    rex_omp_lowering_section_directives.c
    rex_omp_lowering_serialized_regions.c
    rex_omp_lowering_shared_statics.c
    rex_omp_lowering_structured_bindings.cpp
    rex_omp_lowering_standard_library.cpp
    rex_omp_lowering_static_definitions.c
    rex_omp_lowering_static_prototypes.c
    rex_omp_lowering_static_templates.cpp
    rex_omp_lowering_target_variables.cpp
    rex_omp_lowering_taskloop.c
    rex_omp_lowering_taskloop.cpp
    rex_omp_lowering_task_captures.c
    rex_omp_lowering_task_dependences.c
    rex_omp_lowering_task_arrays.cpp
    rex_omp_lowering_task_dependences.cpp
    rex_omp_lowering_task_lifetimes.c
    rex_omp_lowering_task_lifetimes.cpp
    rex_omp_lowering_task_types.cpp
    rex_omp_lowering_type_operands.c
    rex_omp_lowering_teams.c
    rex_omp_lowering_teams.cpp
    rex_omp_lowering_template_argument_names.cpp
    rex_omp_lowering_template_arguments.cpp
    rex_omp_lowering_template_clauses.cpp
    rex_omp_lowering_template_names.cpp
    rex_omp_lowering_template_instances.cpp
    rex_omp_lowering_template_members.cpp
    rex_omp_lowering_template_template_parameters.cpp
    rex_omp_lowering_template_own_names.cpp
    rex_omp_lowering_template_parameters.cpp
    rex_omp_lowering_template_selections.cpp
    rex_omp_lowering_template_specializations.cpp
    rex_omp_lowering_unnamed_types.c
    rex_omp_lowering_unsigned_loops.c
    rex_omp_lowering_utility_directives.c
    rex_omp_lowering_utility_directives.cpp
    rex_omp_lowering_template_tasks.cpp
    rex_omp_lowering_template_types.cpp
    rex_omp_lowering_local_type_names.cpp
    rex_omp_lowering_templates.cpp
    rex_omp_lowering_threadprivate.c
    rex_omp_lowering_threadprivate.cpp
    rex_omp_lowering_tile.c
    rex_omp_lowering_typeof.c
    rex_omp_lowering_try_blocks.cpp
    rex_omp_lowering_variable_length_arrays.c
    rex_omp_lowering_member_pointers.cpp
    rex_omp_lowering_variable_length_arrays.cpp
    single.c
    omp_version.c)

set(OMP_LOWERING_CPU_SORTED_CASES
    ompfor.c
    ompfor_c99.c
    ompfor3.c
    ompfor4.c
    ompfor-default.c
    ompfor-decremental.c
    ompfor-static.c)

if(NOT BASH_EXECUTABLE)
  find_program(BASH_EXECUTABLE bash)
endif()

if(NOT BASH_EXECUTABLE)
  message(FATAL_ERROR "bash not found; lowering_cpu tests require bash")
endif()

set(_omp_cpu_compiler "${ROSE_LLVM_CLANG_C_DRIVER}")
set(_omp_cpu_cxx_compiler "${ROSE_LLVM_CLANG_CXX_DRIVER}")
set(_llvm_omp_header "${ROSE_LLVM_OPENMP_INCLUDE_DIR}/omp.h")
set(_iomp_dir "${ROSE_LLVM_OPENMP_RUNTIME_DIR}")
if(NOT _omp_cpu_compiler OR NOT EXISTS "${_omp_cpu_compiler}" OR
   NOT _omp_cpu_cxx_compiler OR NOT EXISTS "${_omp_cpu_cxx_compiler}" OR
   NOT ROSE_LLVM_OPENMP_INCLUDE_DIR OR NOT EXISTS "${_llvm_omp_header}" OR
   NOT _iomp_dir OR NOT IS_DIRECTORY "${_iomp_dir}" OR
   NOT ROSE_LLVM_OPENMP_RUNTIME_LIBRARY OR
   NOT EXISTS "${ROSE_LLVM_OPENMP_RUNTIME_LIBRARY}")
  message(FATAL_ERROR
    "OpenMP lowering CPU tests require the configured LLVM driver, header and runtime")
endif()

# Stage only omp.h so include lookup still uses the active compiler's std headers.
set(_omp_header_stage_dir "${CMAKE_CURRENT_BINARY_DIR}/llvm_openmp_include")
file(MAKE_DIRECTORY "${_omp_header_stage_dir}")
configure_file("${_llvm_omp_header}" "${_omp_header_stage_dir}/omp.h" COPYONLY)

set(_cpu_compare_script "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_cpu_compare.sh")
set(_omp_cpu_test_output_dir "${CMAKE_CURRENT_BINARY_DIR}/test-output")
file(MAKE_DIRECTORY "${_omp_cpu_test_output_dir}")

set(_omp_cpu_sanitizer_test_environment)
if(ROSE_USE_SANITIZER AND ROSE_SANITIZERS)
  string(REPLACE ";" "," _omp_cpu_sanitizer_test_list "${ROSE_SANITIZERS}")
  list(APPEND _omp_cpu_sanitizer_test_environment
       "ROSE_TEST_SANITIZER_FLAGS=-fsanitize=${_omp_cpu_sanitizer_test_list}")
endif()

# These also run with -rose:unparse_tokens.  Unchanged code is copied from the
# source then, so a change that isn't recorded gets lost.
set(OMP_LOWERING_CPU_TOKEN_CASES
    rex_omp_lowering_base_members.cpp
    rex_omp_lowering_commented_types.cpp
    rex_omp_lowering_constants.cpp
    rex_omp_lowering_overloaded_calls.cpp
    rex_omp_lowering_dependent_clauses.cpp
    rex_omp_lowering_device_constants.cpp
    rex_omp_lowering_device_mappers.c
    rex_omp_lowering_declared_enums.c
    rex_omp_lowering_declared_enums.cpp
    rex_omp_lowering_included_code.c
    rex_omp_lowering_included_code.cpp
    rex_omp_lowering_macro_calls.c
    rex_omp_lowering_pragma_operator.c
    rex_omp_lowering_private_members.cpp
    rex_omp_lowering_header_names.c
    rex_omp_lowering_target_variables.cpp
    rex_omp_lowering_template_argument_names.cpp
    rex_omp_lowering_template_parameters.cpp
    rex_omp_lowering_template_types.cpp
    rex_omp_lowering_local_type_names.cpp
    rex_omp_lowering_local_macros.c
    rex_omp_lowering_local_macros.cpp
    rex_omp_lowering_macro_types.c
    rex_omp_lowering_macro_types.cpp
    rex_omp_lowering_tokens.c
    rex_omp_lowering_tokens.cpp)

# Messages of the runtime contain the path of the source.
get_filename_component(_omp_cpu_source_dir "${CMAKE_CURRENT_SOURCE_DIR}" DIRECTORY)

# Further arguments are options for the lowering.
function(add_omp_lowering_cpu_compare_test input_file mode)
  string(REPLACE "." "_" _name "${input_file}")
  string(REPLACE "-" "_" _name "${_name}")
  if(input_file MATCHES "\\.cpp$")
    set(_compiler "${_omp_cpu_cxx_compiler}")
  else()
    set(_compiler "${_omp_cpu_compiler}")
  endif()
  if("-rose:unparse_tokens" IN_LIST ARGN)
    string(APPEND _name "_tokens")
  endif()

  add_test(
    NAME OMPLOWERING_CPU_${_name}
    WORKING_DIRECTORY "${_omp_cpu_test_output_dir}"
    COMMAND "${BASH_EXECUTABLE}" "${_cpu_compare_script}"
            "$<TARGET_FILE:parseOmp>"
            "${_compiler}"
            "${_omp_cpu_source_dir}/${input_file}"
            "${_omp_cpu_test_output_dir}/${_name}"
            "${mode}"
            "${_omp_header_stage_dir}"
            "${ROSE_LLVM_OPENMP_RUNTIME_LIBRARY}"
            "${CMAKE_SOURCE_DIR}/src/midend/programTransformation/ompLowering"
            "${input_file}"
            "${ROSE_OPENMP_VERSION}"
            "$<TARGET_FILE:xomp>"
            "${CMAKE_CURRENT_SOURCE_DIR}/device"
            "${_omp_cpu_cxx_compiler}"
            ${ARGN})

  set_tests_properties(
    OMPLOWERING_CPU_${_name}
    PROPERTIES
      LABELS "OMPLOWERING;OMPLOWERING_CPU"
      TIMEOUT 300)
  if(_omp_cpu_sanitizer_test_environment)
    set_property(TEST OMPLOWERING_CPU_${_name} APPEND PROPERTY ENVIRONMENT
                 "${_omp_cpu_sanitizer_test_environment}")
  endif()
endfunction()

foreach(_cpu_case IN LISTS OMP_LOWERING_CPU_EXACT_CASES)
  add_omp_lowering_cpu_compare_test(${_cpu_case} exact)
endforeach()

foreach(_cpu_case IN LISTS OMP_LOWERING_CPU_TOKEN_CASES)
  add_omp_lowering_cpu_compare_test(${_cpu_case} exact -rose:unparse_tokens)
endforeach()

add_omp_lowering_cpu_compare_test(rex_omp_lowering_auto_parameters.cpp exact
                                  -std=c++20)

# These check their own results, because Clang's programs can hang or be wrong.
set(OMP_LOWERING_CPU_SILENT_CASES
    rex_omp_lowering_c_linkage.cpp
    rex_omp_lowering_variable_macros.c
    rex_omp_lowering_member_macros.cpp
    rex_omp_lowering_mappers.c
    # Clang leaves out metadirectives with conditions that it can't evaluate.
    rex_omp_lowering_metadirectives.c
    rex_omp_lowering_metadirectives.cpp
    rex_omp_lowering_metadirective_kernels.c
    rex_omp_lowering_iterators_outside.cpp
    rex_omp_lowering_canceled_regions.cpp
    rex_omp_lowering_doacross.cpp
    rex_omp_lowering_last_iterations.c
    rex_omp_lowering_member_templates.cpp
    rex_omp_lowering_renamed_parameters.cpp
    rex_omp_lowering_template_member_pointers.cpp
    # Clang refuses this program.
    rex_omp_lowering_outer_bindings.cpp
    rex_omp_lowering_doacross_iterations.c
    rex_omp_lowering_team_conditions.c)

foreach(_cpu_case IN LISTS OMP_LOWERING_CPU_SILENT_CASES)
  add_omp_lowering_cpu_compare_test(${_cpu_case} silent)
endforeach()
add_omp_lowering_cpu_compare_test(rex_omp_lowering_metadirectives.c silent
  -rose:unparse_tokens)

foreach(_cpu_case IN LISTS OMP_LOWERING_CPU_SORTED_CASES)
  add_omp_lowering_cpu_compare_test(${_cpu_case} sort)
endforeach()
