#!/usr/bin/env bash
set -e

clear

pushd "$(dirname -- "${BASH_SOURCE[0]}")" > /dev/null
trap 'popd > /dev/null' EXIT

rm -f soundcard-vlan
make

sudo ./soundcard-vlan "$@"

