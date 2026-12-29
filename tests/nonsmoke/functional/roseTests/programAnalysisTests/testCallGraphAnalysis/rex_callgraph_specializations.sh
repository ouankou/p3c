#!/usr/bin/env bash
# testCallGraph finds the file of each function: the one with its definition, or
# with the definition of the template that it is an instance of.
# Usage: rex_callgraph_specializations.sh TESTCALLGRAPH SOURCE
set -euo pipefail

log=rex_callgraph_specializations.log
"$1" -rose:verbose 0 -c "$2" >"$log"
awk -v source="$2" '
  /^functionName / { sub(/^functionName *= */, ""); sub(/ *$/, ""); name = $0 }
  /^sourceFilename / {
    print name, ($3 == source ? "here" : $3 == "" ? "undefined" : $3)
  }
' "$log" | LC_ALL=C sort -u | diff - <(LC_ALL=C sort <<'END'
::declared<int> here
::defined here
::defined<int> here
::main here
::table::other undefined
::table<int>::member<int> here
::table<int>::operator= undefined
::table<int>::size here
::table<int>::~table undefined
END
)
