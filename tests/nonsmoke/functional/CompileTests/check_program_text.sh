#!/bin/sh
# Usage: check_program_text.sh SOURCE STANDARD COMPILER TRANSLATOR [OPTIONS]
#
# The translated program must have the text of the source apart from white
# space, and it must run.  All of this is done with and without the macro SHORT:
# the parts of a conditional have to keep their places, whichever is active.
set -eu
source=$1
standard=$2
compiler=$3
shift 3
name=rose_${source##*/}

text() {
  tr -d '[:space:]\\' < "$1" | fold -w 78
}

for input in -USHORT -DSHORT; do
  "$@" "$input" "$standard" -w -rose:verbose 0 -rose:skipfinalCompileStep \
    -c "$source"
  text "$source" > source.txt
  text "$name" > program.txt
  diff source.txt program.txt
  for output in -USHORT -DSHORT; do
    "$compiler" "$output" "$standard" -w "$name" -o program
    ./program
  done
done
