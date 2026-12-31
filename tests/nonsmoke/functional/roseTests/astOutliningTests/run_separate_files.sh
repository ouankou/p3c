#!/bin/sh
# Outlines code of a program into files of its own, builds them all and runs the
# program, which checks its results.
# Usage: run_separate_files.sh OUTLINE COMPILER LOADER SOURCE [OPTION...]
# The library LOADER has the functions that load a file at run time.
set -e
outline=$1
compiler=$2
loader=$3
source=$4
shift 4

name=$(basename "$source")
suffix=${name##*.}
include="-I$(dirname "$source")"
"$outline" -rose:verbose 0 -rose:skipfinalCompileStep "$include" "$@" \
  -c "$source"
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
files=
for file in *."$suffix"; do
  if [ "$file" = "rose_$name" ]; then
    continue
  fi
  if $is_loaded; then
    "$compiler" -w $include -fPIC -shared "$file" -o "${file%.*}.so"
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
  "$compiler" -w $include "rose_$name" -o program -rdynamic "$loader" -ldl
else
  "$compiler" -w $include "rose_$name" $files -o program
fi
./program
