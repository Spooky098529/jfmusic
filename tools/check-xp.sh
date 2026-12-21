#!/bin/sh
# Checks that an exe can load on XP SP3: 32-bit, subsystem 5.01, and no imports
# beyond tools/xp-imports.txt. Windows refuses to start a program with even one
# missing import, so before adding a line there make sure XP has the function.
#   tools/check-xp.sh jfmusic-xp.exe          check
#   tools/check-xp.sh --list jfmusic-xp.exe   print the imports in that format
set -eu
export LC_ALL=C
list() {
    llvm-readobj --coff-imports "$1" |
        awk '$1 == "Name:" { dll = tolower($2) } $1 == "Symbol:" { print dll, $2 }' | sort -u
}
if [ "$1" = --list ]; then list "$2"; exit; fi

headers=$(llvm-readobj --file-headers "$1")
echo "$headers" | grep -q 'IMAGE_FILE_MACHINE_I386' || { echo "$1: not 32-bit"; exit 1; }
sub=$(echo "$headers" | awk '/M(ajor|inor)SubsystemVersion:/ { printf "%s ", $2 }')
[ "$sub" = "5 1 " ] || { echo "$1: subsystem version is $sub, not 5.01"; exit 1; }
imports=$(list "$1")
[ -n "$imports" ] || { echo "$1: could not read the imports"; exit 1; }
new=$(echo "$imports" | grep -vxFf "$(dirname "$0")/xp-imports.txt" || true)
[ -z "$new" ] || { echo "$1: imports not known to be in XP:"; echo "$new"; exit 1; }
echo "$1: OK for XP"
