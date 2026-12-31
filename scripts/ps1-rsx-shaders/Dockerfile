# Nvidia's Cg compiler (Debian's non-free nvidia-cg-toolkit, x86-64 only) and PSL1GHT's cgcomp, which turns
# its output into the programs the RSX loads. For scripts/ps1-rsx-shaders.sh.
FROM debian:bookworm-slim
RUN sed -i 's/^Components: main$/Components: main non-free/' /etc/apt/sources.list.d/debian.sources \
    && apt-get update && apt-get install -y --no-install-recommends \
        nvidia-cg-toolkit g++ make cpp curl ca-certificates python3 \
    && rm -rf /var/lib/apt/lists/*
ARG PSL1GHT_COMMIT
RUN mkdir /psl1ght && curl -sfL https://codeload.github.com/ps3dev/PSL1GHT/tar.gz/${PSL1GHT_COMMIT} \
      | tar xz -C /psl1ght --strip-components=1 --wildcards '*/tools/cgcomp' \
    && make -C /psl1ght/tools/cgcomp \
    && cp /psl1ght/tools/cgcomp/cgcomp /usr/local/bin/
