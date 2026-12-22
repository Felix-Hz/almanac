#!/bin/sh
# One-time setup on the Pi, run as root from a checkout or a copy of deploy/.
set -eu
cd "$(dirname "$0")"

id almanac >/dev/null 2>&1 ||
    useradd --system --no-create-home --home-dir /nonexistent --shell /usr/sbin/nologin \
        --groups video,input almanac

install -d -m 755 /opt/almanac /opt/almanac/releases
install -m 755 update.sh console.sh /opt/almanac/
install -m 644 almanac.service almanac-update.service almanac-update.timer /etc/systemd/system/
systemctl daemon-reload

/opt/almanac/update.sh || true
systemctl enable --now almanac-update.timer
systemctl enable almanac.service
systemctl restart almanac.service
systemctl --no-pager --lines=5 status almanac.service
