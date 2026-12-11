#!/bin/sh
set -eu
umask 022
: "${TOOLCHAIN:?Specify the Graile source-built SDK host/bin directory}"
[ "$#" -eq 1 ] || { echo "Usage: $0 NEW_STAGE_DIRECTORY" >&2; exit 2; }
stage=$1
mkdir -- "$stage"
mkdir -p -- "$stage/usr/bin" "$stage/host"
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
for n in graileapp grailedoctor; do
  for mode in host target; do
    if [ "$mode" = target ]; then cc=$TOOLCHAIN/x86_64-linux-gcc; out=$stage/usr/bin;
    else cc=${CC:-cc}; out=$stage/host; fi
    "$cc" -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -O2 -fstack-protector-strong \
      -D_FORTIFY_SOURCE=3 -fPIE -pie -Wl,-z,relro,-z,now "$root/$n.c" -o "$out/$n"
  done
done
python3 "$root/test-inspect.py" "$stage/host/graileapp" "$stage/host/grailedoctor"
rm -r -- "$stage/host"
