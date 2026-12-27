# Linux for the network share's tests (scripts/net-share-test.sh): a compiler, Python for the fake server,
# the real ps3netsrv built from its source (the server the PS3's side is tested against; GPL v3, a test tool
# only, none of it goes into a package), and the PlayStation core's source for the disc image test.
FROM ubuntu:24.04
RUN apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends \
      build-essential git ca-certificates python3 zlib1g-dev >/dev/null && \
    rm -rf /var/lib/apt/lists/*
ARG PS3NETSRV_COMMIT=9c5fe2845e69486b5c55672e0f144b9e446bce22
RUN git init -q /opt/ps3netsrv && cd /opt/ps3netsrv && \
    git fetch -q --depth 1 https://github.com/aldostools/ps3netsrv.git "$PS3NETSRV_COMMIT" && \
    git checkout -q FETCH_HEAD && make -s -f Makefile.linux >/dev/null 2>&1 && test -x ps3netsrv
# The commit of cores.txt (the script passes it)
ARG PCSX_COMMIT=e18c57469424764a191275868fa292da5899cb42
RUN git init -q /opt/pcsx_rearmed && cd /opt/pcsx_rearmed && \
    git fetch -q --depth 1 https://github.com/libretro/pcsx_rearmed.git "$PCSX_COMMIT" && \
    git checkout -q FETCH_HEAD
