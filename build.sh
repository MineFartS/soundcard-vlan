#!/usr/bin/env bash
set -e

clear

apt_install() {
    if ! dpkg-query -W -f='${Status}' "$1" 2>/dev/null | grep -q "install ok installed"; then
        sudo apt-get update
        sudo apt-get install -y "$1"
    fi
}

apt_install make
apt_install g++

git submodule update --init --recursive

pushd "$(dirname -- "${BASH_SOURCE[0]}")" > /dev/null
trap 'popd > /dev/null' EXIT

rm -f soundcard-vlan
make

sudo setcap cap_net_admin+ep ./soundcard-vlan

./soundcard-vlan "$@"

