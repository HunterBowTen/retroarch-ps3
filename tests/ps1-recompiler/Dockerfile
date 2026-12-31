# Big-endian 64-bit PowerPC (the PS3's processor family and calling convention) on any host:
# Debian's cross compiler, and QEMU to run what it builds. Debian has that compiler for x86-64
# hosts only, so on an ARM Mac the container itself is emulated.
FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
        gcc-powerpc64-linux-gnu libc6-dev-ppc64-cross qemu-user \
    && rm -rf /var/lib/apt/lists/* \
    # Lightning's test driver runs each test program through "gcc -E": it must be the cross compiler
    && ln -s /usr/bin/powerpc64-linux-gnu-gcc /usr/local/bin/gcc
