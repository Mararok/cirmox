FROM ubuntu:26.04@sha256:d66b366dac61b575bee2aef07e9c26e8070096fbe84a3d4d3eb0da069b5d76db

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    ccache \
    clang \
    clang-tidy \
    clang-format \
    gdb \
    lldb \
    git \
    curl \
    wget \
    zip \
    unzip \
    python3 \
    python3-pip \
    python3-venv \
    pkg-config \
    ca-certificates \
    libssl-dev \
    libffi-dev \
    ccache \
    && rm -rf /var/lib/apt/lists/*

ENV CCACHE_MAXSIZE=5G
ENV CCACHE_COMPILERCHECK=content

WORKDIR /workspace