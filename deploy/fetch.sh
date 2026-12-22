#!/bin/sh
# Fetches one source from /opt/almanac/fetch.d/NAME.conf into /run/almanac/NAME, replacing it whole.
set -eu
name=$1
case $name in *[!a-z0-9-]* | "") echo "bad source name" >&2; exit 2 ;; esac
URL="" MAX_BYTES=65536
. "/opt/almanac/fetch.d/$name.conf"
case $URL in https://*) ;; *) echo "$name: URL must be https" >&2; exit 2 ;; esac
out=/run/almanac/$name
trap 'rm -f "$out.tmp"' EXIT
curl -fsS --proto =https --tlsv1.2 --max-time 20 --retry 2 --retry-delay 5 \
    --max-filesize "$MAX_BYTES" -A almanac -o "$out.tmp" "$URL"
[ -s "$out.tmp" ] && [ "$(wc -c <"$out.tmp")" -le "$MAX_BYTES" ] || exit 1
mv -f "$out.tmp" "$out"
