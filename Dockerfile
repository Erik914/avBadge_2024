FROM ubuntu:24.04
ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && \
    apt-get install -y git build-essential libncurses-dev libssl-dev python3-pip python3-setuptools file wget cpio unzip rsync bc xxd
COPY arm-dcav-linux-gnueabihf_sdk-buildroot.tar.gz /opt
RUN tar -C /opt -xf /opt/arm-dcav-linux-gnueabihf_sdk-buildroot.tar.gz && /opt/arm-dcav-linux-gnueabihf_sdk-buildroot/relocate-sdk.sh && rm /opt/arm-dcav-linux-gnueabihf_sdk-buildroot.tar.gz
ENV PATH=/opt/arm-dcav-linux-gnueabihf_sdk-buildroot/bin:$PATH
