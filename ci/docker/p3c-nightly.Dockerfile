ARG BASE_IMAGE=ghcr.io/ouankou/p3c:base

FROM ${BASE_IMAGE} AS p3c-base

LABEL org.opencontainers.image.source="https://github.com/ouankou/p3c"

ENV P3C_ROOT=/opt/p3c
ENV P3C_SOURCE_DIR=${P3C_ROOT}/src
ENV P3C_BUILD_DIR=${P3C_SOURCE_DIR}/build
ENV P3C_INSTALL_DIR=${P3C_ROOT}/install
ENV PATH=${P3C_INSTALL_DIR}/bin:/usr/lib/llvm-${LLVM_VERSION}/bin:${PATH}
ENV CMAKE_PREFIX_PATH=/usr/lib/llvm-${LLVM_VERSION}
ENV LLVM_DIR=/usr/lib/llvm-${LLVM_VERSION}/lib/cmake/llvm
ENV CC=clang-${LLVM_VERSION}
ENV CXX=clang++-${LLVM_VERSION}
ENV LD_LIBRARY_PATH=${P3C_INSTALL_DIR}/lib:/usr/lib/llvm-${LLVM_VERSION}/lib

FROM p3c-base AS builder

ARG P3C_BUILD_NUM_JOBS
# Factor for every test time limit; the nightly sets it for the images whose
# tests run under emulation.
ARG P3C_TEST_TIMEOUT_SCALE=1

WORKDIR ${P3C_SOURCE_DIR}
COPY . ${P3C_SOURCE_DIR}

RUN NUM_JOBS="${P3C_BUILD_NUM_JOBS}" \
    REX_TEST_TIMEOUT_SCALE="${P3C_TEST_TIMEOUT_SCALE}" \
    ./build-rex.sh "${P3C_INSTALL_DIR}" Debug

FROM builder AS test

WORKDIR ${P3C_BUILD_DIR}

FROM p3c-base AS runtime

COPY --from=builder ${P3C_INSTALL_DIR} ${P3C_INSTALL_DIR}

RUN set -eux; \
    printf '%s\n' \
      "${P3C_INSTALL_DIR}/lib" \
      "/usr/lib/llvm-${LLVM_VERSION}/lib" \
      > /etc/ld.so.conf.d/p3c.conf; \
    ldconfig

WORKDIR /

FROM runtime
