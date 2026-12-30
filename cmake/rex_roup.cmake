# Cargo builds roup, the parser of OpenMP and OpenACC directives. It needs no
# crates of other projects, so the build works without a network connection.
find_program(CARGO_EXECUTABLE cargo
  HINTS "$ENV{CARGO_HOME}/bin" "$ENV{HOME}/.cargo/bin"
  DOC "Cargo, which builds roup" REQUIRED)

set(_roup_source_dir "${ROSE_TOP_SRC_DIR}/src/frontend/SageIII/roup")
if(NOT EXISTS "${_roup_source_dir}/Cargo.toml")
  message(FATAL_ERROR
    "The roup submodule is missing: run 'git submodule update --init'")
endif()

set(_roup_target_dir "${CMAKE_BINARY_DIR}/roup")
set(_roup_options --release --locked --offline)
set(_roup_library_dir "${_roup_target_dir}/release")
if(REX_ENABLE_WASM)
  list(APPEND _roup_options --target wasm32-unknown-emscripten)
  set(_roup_library_dir
    "${_roup_target_dir}/wasm32-unknown-emscripten/release")
endif()
set(_roup_library "${_roup_library_dir}/libroup_capi.a")

file(GLOB_RECURSE _roup_sources CONFIGURE_DEPENDS
  "${_roup_source_dir}/src/*.rs"
  "${_roup_source_dir}/crates/*/src/*.rs"
  "${_roup_source_dir}/crates/*/Cargo.toml")

# Cargo leaves the library alone if nothing in it changed.
add_custom_command(
  OUTPUT "${_roup_library}"
  COMMAND "${CARGO_EXECUTABLE}" rustc ${_roup_options}
    --manifest-path "${_roup_source_dir}/crates/roup-capi/Cargo.toml"
    --target-dir "${_roup_target_dir}"
    --lib --crate-type staticlib
  COMMAND "${CMAKE_COMMAND}" -E touch "${_roup_library}"
  DEPENDS ${_roup_sources}
    "${_roup_source_dir}/Cargo.toml" "${_roup_source_dir}/Cargo.lock"
  COMMENT "Building roup"
  VERBATIM)
add_custom_target(roup_library DEPENDS "${_roup_library}")

add_library(roup STATIC IMPORTED GLOBAL)
set_target_properties(roup PROPERTIES
  IMPORTED_LOCATION "${_roup_library}"
  INTERFACE_INCLUDE_DIRECTORIES
    "${_roup_source_dir}/crates/roup-capi/include")
add_dependencies(roup roup_library)
