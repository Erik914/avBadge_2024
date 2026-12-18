1. Install Rosetta as that we have the rosetta2 translation layer available.
 	1. `softwareupdate --install-rosetta`
2. Install Docker or Docker desktop
3. Place the following in a folder
 	1. The latest winglet-sdk from the last Jenkins build.
 	2. Create a Dockerfile with the following:\
  	   Note: make sure that the winglet-sdk is a tar.gz, not just tar as MacOS will extract the .gz automatically

```docker
FROM ubuntu:24.04
ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && \
    apt-get install -y git build-essential libncurses-dev libssl-dev python3-pip python3-setuptools file wget cpio unzip rsync bc xxd
COPY arm-dcav-linux-gnueabihf_sdk-buildroot.tar.gz /opt
RUN tar -C /opt -xf /opt/arm-dcav-linux-gnueabihf_sdk-buildroot.tar.gz && /opt/arm-dcav-linux-gnueabihf_sdk-buildroot/relocate-sdk.sh && rm /opt/arm-dcav-linux-gnueabihf_sdk-buildroot.tar.gz
ENV PATH=/opt/arm-dcav-linux-gnueabihf_sdk-buildroot/bin:$PATH
```

4. Build the environment in docker
 	1. `docker build --platform linux/amd64 -t winglet-sdk .`
2. Now test it!
 	1. `docker container run --platform linux/amd64 --rm -v "$(pwd):/avBadge_2024:rw" -u "$(id -u "$(whoami)")":"$(id -g "$(whoami)")" winglet-sdk sh -c 'cd avBadge_2024/software/winglet-gui && mkdir -p build && cd build && qmake .. && make -j10'`
 	2. You can also make a build script with the following

```bash
#!/bin/sh
cd "$(dirname "$(realpath "$0")")" || exit 1
git submodule update --init
docker build --platform linux/amd64 -t winglet-sdk .
docker container run --platform linux/amd64 --rm -v "$(pwd):/avBadge_2024:rw" -u "$(id -u "$(whoami)")":"$(id -g "$(whoami)")" winglet-sdk sh -c 'cd avBadge_2024/software/winglet-gui && mkdir -p build && cd build && qmake .. && make -j10'
```
