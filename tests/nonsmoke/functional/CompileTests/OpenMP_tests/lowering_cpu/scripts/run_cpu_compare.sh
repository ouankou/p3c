#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 13 ]]; then
  echo "usage: $0 <parseOmp> <compiler> <input> <workdir> <mode> <omp_header_dir> <omp_runtime_library> <lowering_inc> <case_name> <openmp_version> <lowering_runtime_library> <device_dir> <device_compiler> [<lowering_option>...]" >&2
  exit 2
fi

parse_omp="$1"
compiler="$2"
input_file="$3"
workdir="$4"
mode="$5"
omp_header_dir="$6"
omp_runtime_library="$7"
omp_runtime_dir="$(dirname "$omp_runtime_library")"
lowering_inc="$8"
case_name="$9"
openmp_version="${10}"
lowering_runtime_library="${11}"
device_dir="${12}"
device_compiler="${13}"
lowering_options=("${@:14}")

if [[ "$mode" != "exact" && "$mode" != "sort" && "$mode" != "silent" ]]; then
  echo "ERROR(${case_name}): invalid mode '$mode'" >&2
  exit 2
fi

mkdir -p "$workdir"
rm -f "$workdir"/orig.exe "$workdir"/lowered.exe

source_name="$(basename "$input_file")"
rose_file="$workdir/rose_${source_name}"
rex_lib_file="$workdir/rex_lib_${source_name}"
device_file="${rex_lib_file%.*}.cu"
rm -f "$rose_file" "$rex_lib_file" "$device_file"

compile_flags=(
  -fopenmp=libomp
  -O0
  -g
  -U_OPENMP
  "-D_OPENMP=${openmp_version}"
  "-I${omp_header_dir}"
)
for option in "${lowering_options[@]}"; do
  if [[ "$option" == -std=* ]]; then
    compile_flags+=("$option")
  fi
done
link_flags=(
  "$omp_runtime_library"
  -pthread
  "-Wl,-rpath,${omp_runtime_dir}"
)

canonicalize() {
  local in_file="$1"
  local out_file="$2"
  if [[ "$mode" == "sort" ]]; then
    sed -n 1p "$in_file" > "$out_file"
    sed 1d "$in_file" | sort >> "$out_file"
  else
    cp "$in_file" "$out_file"
  fi
}

fail_with_diff() {
  local what="$1"
  local lhs="$2"
  local rhs="$3"
  echo "ERROR(${case_name}): ${what} mismatch" >&2
  diff -u "$lhs" "$rhs" >&2 || true
  exit 1
}

time_limit="$(awk -v scale="${ROSE_TEST_TIMEOUT_SCALE:-1}" 'BEGIN {print 30 * scale}')"

run_program() {
  local program="$1"
  local threads="$2"
  local output="$3"
  local status=0
  timeout "${time_limit}s" env OMP_NUM_THREADS="$threads" "$workdir/$program" \
    > "$output.out" 2> "$output.err" || status=$?
  if [[ "$status" -ne 0 ]]; then
    echo "ERROR(${case_name}): $program with $threads threads ended with status $status (124: timeout)" >&2
    tail -n 40 "$output.out" "$output.err" >&2
    exit 1
  fi
}

# Build original source with LLVM OpenMP runtime. This program comes from the
# compiler alone and only provides the expected output, so neither sanitizers
# nor Memcheck (see cmake/rex_memcheck.cmake) check it.
if [[ "$mode" != "silent" ]]; then
  "$compiler" "${compile_flags[@]}" -c "$input_file" -o "$workdir/orig.o"
  "$compiler" "$workdir/orig.o" "${link_flags[@]}" -o "$workdir/orig.exe"
fi

if [[ -n "${ROSE_TEST_SANITIZER_FLAGS:-}" ]]; then
  read -r -a sanitizer_flags <<< "${ROSE_TEST_SANITIZER_FLAGS}"
  compile_flags+=("${sanitizer_flags[@]}")
  link_flags+=("${sanitizer_flags[@]}")
  # Teams that LLVM's runtime keeps lose memory (docs/REX_MEMORY_TOOLING.md).
  export KMP_HOT_TEAMS_MAX_LEVEL=0
fi

# Lower and build transformed source.
(
  cd "$workdir"
  "$parse_omp" --rex-omp-lowering -rose:verbose 0 -rose:skipfinalCompileStep "${lowering_options[@]}" -c "$input_file" > lower.log 2>&1
)

if [[ ! -f "$rose_file" ]]; then
  echo "ERROR(${case_name}): missing lowered host file '$rose_file'" >&2
  if [[ -f "$workdir/lower.log" ]]; then
    echo "---- lower.log (${case_name}) ----" >&2
    cat "$workdir/lower.log" >&2
    echo "---- end lower.log ----" >&2
  fi
  exit 1
fi

lowered_sources=("$rose_file")
if [[ -f "$rex_lib_file" ]]; then
  lowered_sources+=("$rex_lib_file")
fi

lowered_objects=()
for source in "${lowered_sources[@]}"; do
  object="$workdir/lowered_${#lowered_objects[@]}.o"
  "$compiler" "${compile_flags[@]}" -I"$lowering_inc" -c "$source" -o "$object"
  lowered_objects+=("$object")
done
lowered_linker="$compiler"
if [[ -f "$device_file" ]]; then
  # Kernels are built for the host, with a runtime that runs them there.
  device_sources=("$device_file" "$device_dir/offload_runtime.cpp")
  for source in "${device_sources[@]}"; do
    object="$workdir/lowered_${#lowered_objects[@]}.o"
    "$device_compiler" "${compile_flags[@]}" -w -x c++ \
      -include "$device_dir/cuda_host.h" -I"$lowering_inc" -I"$device_dir" \
      -c "$source" -o "$object"
    lowered_objects+=("$object")
  done
  lowered_linker="$device_compiler"
  # The linker can drop the only use of an undefined symbol together with a
  # second definition of an inline variable or function, but not with every
  # compiler.
  nm -u "$workdir/lowered_${#lowered_sources[@]}.o" | awk '{print $NF}' |
    sort -u >"$workdir/device_undefined.txt"
  nm "$workdir/lowered_0.o" | awk '$2 ~ /^[tdbr]$/ {print $3}' |
    sort -u >"$workdir/host_static.txt"
  missing="$(comm -12 "$workdir/device_undefined.txt" "$workdir/host_static.txt")"
  if [[ -n "$missing" ]]; then
    echo "ERROR(${case_name}): the device file uses static symbols of the host file:" >&2
    echo "$missing" >&2
    exit 1
  fi
  # The runtime finds the kernels by their names.
  link_flags+=(-rdynamic -ldl)
fi
"$lowered_linker" "${lowered_objects[@]}" "$lowering_runtime_library" \
  "${link_flags[@]}" -o "$workdir/lowered.exe"

# Repeat execution to reduce chance of false positives from schedule luck.
export LD_LIBRARY_PATH="${omp_runtime_dir}:${LD_LIBRARY_PATH:-}"
# The runtime divides the processors between the teams of a league. A machine
# with fewer processors than teams must not get other teams than a large one:
# Clang's own code skips iterations then.
export KMP_TEAMS_THREAD_LIMIT=1024
thread_counts=(2 4)
repeats=5
if [[ -n "${REX_TEST_UNDER_MEMCHECK:-}" ]]; then
  # Valgrind runs one thread at a time and looks for errors in memory, not for
  # an unlucky schedule. Threads that wait actively would take the others' time.
  thread_counts=(2)
  repeats=1
  export OMP_WAIT_POLICY=passive
fi

for threads in "${thread_counts[@]}"; do
  for ((i = 1; i <= repeats; ++i)); do
    if [[ "$mode" == "silent" ]]; then
      : > "$workdir/orig_${threads}_${i}.out"
      : > "$workdir/orig_${threads}_${i}.err"
    else
      run_program orig.exe "$threads" "$workdir/orig_${threads}_${i}"
    fi
    run_program lowered.exe "$threads" "$workdir/low_${threads}_${i}"

    canonicalize "$workdir/orig_${threads}_${i}.out" "$workdir/orig_${threads}_${i}.canon"
    canonicalize "$workdir/low_${threads}_${i}.out" "$workdir/low_${threads}_${i}.canon"

    if ! cmp -s "$workdir/orig_${threads}_${i}.canon" "$workdir/low_${threads}_${i}.canon"; then
      fail_with_diff "stdout" "$workdir/orig_${threads}_${i}.canon" "$workdir/low_${threads}_${i}.canon"
    fi

    if ! cmp -s "$workdir/orig_${threads}_${i}.err" "$workdir/low_${threads}_${i}.err"; then
      fail_with_diff "stderr" "$workdir/orig_${threads}_${i}.err" "$workdir/low_${threads}_${i}.err"
    fi
  done
done

exit 0
