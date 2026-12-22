#!/bin/sh
# Unbinds the framebuffer console from the panel while almanac draws on it.
set -eu
case "${1:-}" in
    off) value=0 ;;
    on) value=1 ;;
    *) echo "usage: console.sh on|off" >&2; exit 2 ;;
esac
for vt in /sys/class/vtconsole/vtcon*; do
    if grep -q "frame buffer" "$vt/name"; then
        echo "$value" > "$vt/bind"
    fi
done
