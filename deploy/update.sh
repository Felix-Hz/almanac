#!/bin/sh
# Installs the latest release if its checksum and selftest pass, and rolls back if it fails to run.
set -eu

REPO=Felix-Hz/almanac
ASSET=almanac-aarch64
ROOT=/opt/almanac
BASE="https://github.com/$REPO/releases"
HEALTH_WAIT=10
KEEP=2

log() { echo "almanac-update: $*"; }

tag=$(curl -fsS --max-time 30 -o /dev/null -w '%{redirect_url}' "$BASE/latest" | sed 's#.*/tag/##')
if ! echo "$tag" | grep -Eq '^v[0-9]+\.[0-9]+\.[0-9]+$'; then
    log "no valid latest release ($tag)"
    exit 1
fi

current=""
[ -L "$ROOT/current" ] && current=$(basename "$(readlink "$ROOT/current")")
if [ "$tag" = "$current" ]; then
    log "$tag is current"
    exit 0
fi
dest="$ROOT/releases/$tag"
if [ -e "$dest/rejected" ]; then
    log "$tag was rejected earlier"
    exit 0
fi

rm -rf "$dest"
install -d -m 755 "$dest"
curl -fsSL --max-time 300 -o "$dest/$ASSET" "$BASE/download/$tag/$ASSET"
curl -fsSL --max-time 30 -o "$dest/SHA256SUMS" "$BASE/download/$tag/SHA256SUMS"
(cd "$dest" && grep " $ASSET\$" SHA256SUMS | sha256sum -c --status -) || {
    log "$tag checksum mismatch"
    touch "$dest/rejected"
    exit 1
}
mv "$dest/$ASSET" "$dest/almanac"
chmod 755 "$dest/almanac"

if ! setpriv --reuid=almanac --regid=almanac --init-groups "$dest/almanac" --selftest; then
    log "$tag failed its selftest"
    touch "$dest/rejected"
    exit 1
fi

swap() {
    ln -sfn "releases/$1" "$ROOT/current.new"
    mv -T "$ROOT/current.new" "$ROOT/current"
}

swap "$tag"
systemctl restart almanac.service
sleep "$HEALTH_WAIT"
if ! systemctl is-active --quiet almanac.service; then
    log "$tag did not stay up"
    touch "$dest/rejected"
    if [ -n "$current" ]; then
        swap "$current"
        systemctl restart almanac.service
        log "rolled back to $current"
    fi
    exit 1
fi
log "installed $tag"

ls -1t "$ROOT/releases" | tail -n +$((KEEP + 1)) | while read -r old; do
    [ "$old" = "$tag" ] || [ "$old" = "$current" ] || rm -rf "${ROOT:?}/releases/$old"
done
