#!/bin/sh
# Pulls the router's read-only status into /run/almanac/feed for the app.
set -u
dir=/run/almanac
while :; do
    if timeout 20 ssh -T -i /etc/almanac/router_key -o BatchMode=yes -o IdentitiesOnly=yes \
        -o UserKnownHostsFile=/etc/almanac/router_known_hosts -o StrictHostKeyChecking=yes \
        -o ConnectTimeout=5 root@192.168.10.1 >"$dir/feed.tmp" 2>/dev/null; then
        mv -f "$dir/feed.tmp" "$dir/feed"
    fi
    sleep 30
done
