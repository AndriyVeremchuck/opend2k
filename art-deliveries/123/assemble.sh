#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
if [[ -e 123.zip ]]; then
  echo "123.zip already exists; verifying it"
  printf '%s  %s\n' 'bc13e9a7ca6f319aec6e5b58eace716f14ef871b602db7f512a6bb108434c03e' '123.zip' | sha256sum -c -
  unzip -tq 123.zip
  exit 0
fi
tmp="$(mktemp ./123.zip.tmp.XXXXXX)"
trap 'rm -f -- "$tmp"' EXIT
for n in {000..038}; do cat -- "123.zip.part-$n" >> "$tmp"; done
printf '%s  %s\n' 'bc13e9a7ca6f319aec6e5b58eace716f14ef871b602db7f512a6bb108434c03e' "$tmp" | sha256sum -c -
unzip -tq "$tmp"
mv -n -- "$tmp" 123.zip
printf '%s  %s\n' 'bc13e9a7ca6f319aec6e5b58eace716f14ef871b602db7f512a6bb108434c03e' '123.zip' | sha256sum -c -
echo "Verified 123.zip"
