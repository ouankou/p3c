#!/usr/bin/env bash
set -euo pipefail

version="${1:-5.0}"

repo_root=$(git rev-parse --show-toplevel)
source_root="$repo_root/tests/external/OpenMP_VV/tests/$version"
reference_root="$repo_root/tests/nonsmoke/functional/CompileTests/OpenMP_VV_tests/referenceResults/$version"
extract_script="$repo_root/tests/nonsmoke/functional/CompileTests/OpenMP_VV_tests/extract_omp_directives.sh"
support_root="$repo_root/tests/external/OpenMP_VV/ompvv"
clang="${CLANG:-clang-23}"

if [[ ! -d "$source_root" ]]; then
  echo "OpenMP_VV source tree not found at $source_root" >&2
  exit 1
fi

if [[ ! -x "$extract_script" ]]; then
  echo "Extractor script is not executable: $extract_script" >&2
  exit 1
fi

# Prints the source with the directives that its macros contain as _Pragma
# operators. Clang's preprocessor writes each of them as a #pragma line, after a
# line marker with the position of the macro.
add_macro_directives() {
  "$clang" -E -w -fopenmp -fopenmp-version=60 -I"$source_root" \
    -I"$support_root" -I"$(dirname "$1")" "$1" | perl -e '
      use strict;
      use warnings;
      my ($path) = @ARGV;
      open my $source, "<", $path or die "failed to open $path: $!";
      my @lines = <$source>;
      my ($file, $number) = ("", 0);
      my %directives;
      while (my $line = <STDIN>) {
        if ($line =~ /^# (\d+) "(.*?)"/) {
          ($number, $file) = ($1, $2);
          next;
        }
        if ($file eq $path && $line =~ /^\s*#\s*pragma\s+omp\b/ &&
            $lines[$number - 1] !~ /^\s*#\s*pragma\b/) {
          push @{$directives{$number}}, $line;
        }
        ++$number;
      }
      for my $index (0 .. $#lines) {
        print @{$directives{$index + 1} || []}, $lines[$index];
      }' "$1"
}

rm -rf "$reference_root"
mkdir -p "$reference_root"
expanded_source=$(mktemp)
trap 'rm -f "$expanded_source"' EXIT

count=0
while IFS= read -r src_file; do
  rel_path=${src_file#"$source_root"/}
  ref_file="$reference_root/$rel_path.output"
  mkdir -p "$(dirname "$ref_file")"
  add_macro_directives "$src_file" >"$expanded_source"
  "$extract_script" "$expanded_source" "$ref_file"
  count=$((count + 1))
done < <(find "$source_root" -type f \
  \( -name '*.c' -o -name '*.cc' -o -name '*.cpp' -o -name '*.cxx' -o -name '*.C' \) | sort)

echo "Generated OpenMP_VV ${version} reference outputs: $count files"
