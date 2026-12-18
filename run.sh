#!/bin/sh
cd "$(dirname "$(realpath "$0")")" || exit 1
git submodule update --init
# docker build --platform linux/amd64 -t winglet-sdk .

# winglet-gui build command:
docker container run --platform linux/amd64 --rm -v "$(pwd):/avBadge_2024:rw" -u "$(id -u "$(whoami)")":"$(id -g "$(whoami)")" winglet-sdk sh -c 'cd avBadge_2024/software/winglet-gui && mkdir -p build && cd build && qmake .. && make -j10'
# Then copy software/winglet-os/build/winglet-gui binary to the badge (with the badge in power->debug mode) and execute the binary on the badge

# winglet-os build command:
# docker container run --platform linux/amd64 --rm -v "$(pwd):/avBadge_2024:rw" -u $(id -u $(whoami)):$(id -g $(whoami)) winglet-sdk sh -c 'cd avBadge_2024/software/winglet-os && make'
