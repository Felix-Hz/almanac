#!/bin/sh
# One-time setup on the Pi, run as root from a checkout or a copy of deploy/.
set -eu
cd "$(dirname "$0")"

id almanac >/dev/null 2>&1 ||
    useradd --system --no-create-home --home-dir /nonexistent --shell /usr/sbin/nologin \
        --groups video,input almanac

id almanac-net >/dev/null 2>&1 ||
    useradd --system --no-create-home --home-dir /nonexistent --shell /usr/sbin/nologin almanac-net

install -d -m 755 /opt/almanac /opt/almanac/releases /opt/almanac/fetch.d /etc/almanac
install -m 755 update.sh console.sh feed.sh fetch.sh /opt/almanac/
install -m 644 fetch.d/*.conf /opt/almanac/fetch.d/
install -m 644 almanac.service almanac-update.service almanac-update.timer almanac-update.path \
    almanac-feed.service almanac-fetch@.service almanac-fetch@.timer /etc/systemd/system/
install -m 644 almanac.tmpfiles /etc/tmpfiles.d/almanac.conf
systemd-tmpfiles --create /etc/tmpfiles.d/almanac.conf
systemctl daemon-reload

for conf in /opt/almanac/fetch.d/*.conf; do
    systemctl enable --now "almanac-fetch@$(basename "$conf" .conf).timer"
done

key=/etc/almanac/router_key
if [ ! -f "$key" ]; then
    ssh-keygen -q -t ed25519 -N '' -C almanac-feed@pi3 -f "$key"
    chown almanac-net:almanac-net "$key" "$key.pub"
fi
if [ -s /etc/almanac/router_known_hosts ]; then
    systemctl enable --now almanac-feed.service
else
    echo "Router feed off until its key is on the router; see README."
fi

/opt/almanac/update.sh || true
systemctl enable --now almanac-update.timer almanac-update.path
systemctl enable almanac.service
systemctl restart almanac.service
systemctl --no-pager --lines=5 status almanac.service
