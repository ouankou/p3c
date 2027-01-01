#!/bin/sh
# Outlines code of a program into files of its own, builds them all and runs the
# program, which checks its results.
# Usage: run_separate_files.sh OUTLINE COMPILER LOADER SOURCES [OPTION...]
# Colons separate the SOURCES of the program.
# The library LOADER has the functions that load a file at run time.
set -e
outline=$1
compiler=$2
loader=$3
sources=$4
shift 4

programs=
while [ -n "$sources" ]; do
  source=${sources%%:*}
  sources=${sources#"$source"}
  sources=${sources#:}
  name=$(basename "$source")
  suffix=${name##*.}
  include="-I$(dirname "$source")"
  "$outline" -rose:verbose 0 -rose:skipfinalCompileStep "$include" "$@" \
    -c "$source"
  programs="$programs rose_$name"
done
for option in "$@"; do
  case $option in
    -I*) include="$include $option" ;;
  esac
done

case " $* " in
  *:use_dlopen*) is_loaded=true ;;
  *) is_loaded=false ;;
esac
# The headers that p3c writes, too
[ ! -d headers ] || include="-Iheaders $include"
# With optimization, a file uses its own definitions of functions if it can.
files=
for file in *."$suffix"; do
  case " $programs " in
    *" $file "*) continue ;;
  esac
  if $is_loaded; then
    "$compiler" -w -O2 $include -fPIC -shared "$file" -o "${file%.*}.so"
    files=loaded
  else
    files="$files $file"
  fi
done
if [ -z "$files" ]; then
  echo "error: no code is in a file of its own" >&2
  exit 1
fi
if $is_loaded; then
  "$compiler" -w -O2 $include $programs -o program -rdynamic "$loader" -ldl
else
  "$compiler" -w -O2 $include $programs $files -o program
fi
./program
