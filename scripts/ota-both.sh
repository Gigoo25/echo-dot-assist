#!/bin/sh
# Update the Show 5 (2nd gen) first, then the Dot 2 if the first push succeeds.
# secrets/ota-both.hosts: one line, Show address then Dot address, separated by a space.
set -eu
cd "$(dirname "$0")/.."

hosts=secrets/ota-both.hosts
if [ "$#" -ne 0 ] || [ ! -r "$hosts" ] || ! read -r show dot extra < "$hosts" ||
   [ -z "$show" ] || [ -z "$dot" ] || [ -n "$extra" ] || [ "$show" = "$dot" ]; then
    echo "usage: scripts/ota-both.sh (put two different hosts in $hosts: <show> <dot>)" >&2
    exit 2
fi

# Keep both tools on PATH for the builds inside ota-push.sh too.
if ! command -v make >/dev/null || ! command -v bc >/dev/null; then
    exec nix --extra-experimental-features 'nix-command flakes' shell nixpkgs#gnumake nixpkgs#bc -c scripts/ota-both.sh
fi

export STUBS=1 PREBUILT=0
echo 'Updating Echo Show 5 (2nd gen)...'
DEVICE=cronos scripts/ota-push.sh "$show"

echo 'Updating Echo Dot 2...'
make kernel-tools DEVICE=biscuit
DEVICE=biscuit scripts/ota-push.sh "$dot"
