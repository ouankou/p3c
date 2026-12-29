#!/usr/bin/env bash
# Compare the map types of the lowered target regions with the comments
# `expect: ...` behind the directives.
set -euo pipefail

if [[ $# -ne 4 ]]; then
  echo "usage: $0 <translator> <input> <workdir> <case_name>" >&2
  exit 2
fi

input="$2"
workdir="$3"
bash "$(dirname "$0")/run_translate_only.sh" "$1" "${input}" "${workdir}" "$4"

sed -n 's/.*\/\/ expect: //p' "${input}" > "${workdir}/expected.txt"
sed -n 's/.*__arg_types\[\] = {\(.*\)};.*/\1/p' \
  "${workdir}/rose_$(basename "${input}")" > "${workdir}/map_types.txt"
[[ -s "${workdir}/expected.txt" ]]
diff "${workdir}/expected.txt" "${workdir}/map_types.txt"
