# Linux with the disk tools for the synthetic drive tests (scripts/usb-drives-test.sh).
FROM ubuntu:24.04
RUN apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends \
      build-essential git curl ca-certificates unzip ntfs-3g ntfs-3g-dev exfatprogs dosfstools fdisk gdisk python3 >/dev/null && \
    rm -rf /var/lib/apt/lists/*
