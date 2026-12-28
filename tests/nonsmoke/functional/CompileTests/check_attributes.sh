#!/bin/sh
# Usage: check_attributes.sh SOURCE STANDARD COMPILER TRANSLATOR [OPTIONS]
#
# Clang has to find the same attributes in the translated program as in the
# source, and as many of each.  The program has to run, too, and must not have
# attributes at a place that only Clang accepts.
set -eu
source=$1
standard=$2
compiler=$3
shift 3
name=rose_${source##*/}

# The kinds of all attributes and their values, without addresses and places
attributes() {
  "$compiler" "$standard" -w -fsyntax-only -fno-color-diagnostics \
    -Xclang -ast-dump "$1" |
    sed -n 's/^[^A-Za-z]*\([A-Za-z0-9]*Attr\) 0x[0-9a-f]* <[^>]*>/\1/p' |
    sed 's/ \(line\|col\):[0-9:]*//g; s/ 0x[0-9a-f]*//g' | sort
}

"$@" "$standard" -w -rose:verbose 0 -rose:skipfinalCompileStep -c "$source"
attributes "$source" > source.txt
attributes "$name" > program.txt
test -s source.txt
diff source.txt program.txt
"$compiler" "$standard" -w -Werror=gcc-compat "$name" -o program
./program
