ARG BASE_IMAGE=debian:sid
FROM ${BASE_IMAGE}

LABEL org.opencontainers.image.source="https://github.com/ouankou/p3c"

ENV LLVM_VERSION=23
ENV DEBIAN_FRONTEND=noninteractive
ENV RUSTUP_HOME=/usr/local/rustup

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
      antlr4 \
      bison \
      build-essential \
      ca-certificates \
      cmake \
      clang-${LLVM_VERSION} \
      curl \
      flex \
      g++ \
      gdb \
      git \
      graphviz \
      lld-${LLVM_VERSION} \
      libantlr4-runtime-dev \
      libclang-${LLVM_VERSION}-dev \
      libclang-cpp${LLVM_VERSION}-dev \
      libclang-rt-${LLVM_VERSION}-dev \
      libhpdf-dev \
      libomp-${LLVM_VERSION}-dev \
      lldb-${LLVM_VERSION} \
      llvm-${LLVM_VERSION} \
      llvm-${LLVM_VERSION}-dev \
      mold \
      ninja-build \
      openjdk-25-jdk-headless \
      pkg-config \
      rustup \
    && rm -rf /var/lib/apt/lists/*

RUN rustup set profile minimal \
    && rustup default stable
