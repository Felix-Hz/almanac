#!/bin/sh
# One-time setup on the Pi, run as root from a checkout or a copy of deploy/.
set -eu
cd "$(dirname "$0")"

id almanac >/dev/null 2>&1 ||
    useradd --system --no-create-home --home-dir /nonexistent --shell /usr/sbin/nologin \
        --groups video,input almanac

id almanac-feed >/dev/null 2>&1 ||
    useradd --system --no-create-home --home-dir /nonexistent --shell /usr/sbin/nologin almanac-feed

install -d -m 755 /opt/almanac /opt/almanac/releases /etc/almanac
install -m 755 update.sh console.sh feed.sh /opt/almanac/
install -m 644 almanac.service almanac-update.service almanac-update.timer almanac-feed.service \
    /etc/systemd/system/
systemctl daemon-reload

key=/etc/almanac/router_key
if [ ! -f "$key" ]; then
    ssh-keygen -q -t ed25519 -N '' -C almanac-feed@pi3 -f "$key"
    chown almanac-feed:almanac-feed "$key" "$key.pub"
fi
if [ -s /etc/almanac/router_known_hosts ]; then
    systemctl enable --now almanac-feed.service
else
    echo "Router feed off until its key is on the router; see README."
fi

/opt/almanac/update.sh || true
systemctl enable --now almanac-update.timer
systemctl enable almanac.service
systemctl restart almanac.service
systemctl --no-pager --lines=5 status almanac.service
