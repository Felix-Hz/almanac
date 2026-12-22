# syntax=docker/dockerfile:1.7
FROM debian@sha256:faa19aad47c2bab02ff384beff2e98af8a452d6a089015a639b502e123d48979 AS lvgl
ARG LVGL_VERSION=9.6.1
ADD --checksum=sha256:5ceff62b9d773b9c7b6e4f5ff062433c38283a5cc902ebff31dcc8ff19d9d7b8 \
    https://github.com/lvgl/lvgl/archive/refs/tags/v${LVGL_VERSION}.tar.gz /tmp/lvgl.tgz
RUN mkdir -p /opt/lvgl && tar xzf /tmp/lvgl.tgz -C /opt/lvgl --strip-components=1

FROM emscripten/emsdk@sha256:b65cf3fb6a6737d45401458342164e1e5a1f20b5917bc4dc6c445bae6a0f10c1 AS web
COPY --from=lvgl /opt/lvgl /opt/lvgl
ENV LVGL_DIR=/opt/lvgl
WORKDIR /src

FROM debian@sha256:faa19aad47c2bab02ff384beff2e98af8a452d6a089015a639b502e123d48979 AS dev
COPY --from=lvgl /opt/lvgl /opt/lvgl

ARG DEBIAN_MIRROR=http://ftp.nz.debian.org/debian
RUN sed -i "s#^URIs: http://deb.debian.org/debian\$#URIs: ${DEBIAN_MIRROR}#" /etc/apt/sources.list.d/debian.sources \
 && apt-get update \
 && apt-get install -y --no-install-recommends build-essential ca-certificates curl tzdata xz-utils nodejs npm python3-fonttools \
 && rm -rf /var/lib/apt/lists/*

ARG LV_FONT_CONV_VERSION=1.5.3
RUN npm install -g --no-fund --no-audit "lv_font_conv@${LV_FONT_CONV_VERSION}"

ARG ZIG_VERSION=0.17.1
ARG ZIG_SHA256_X86_64=3581863e3cbcfd0fce0efc682ce7e9e93da96668a977791d356a26d2a7e9b17a
ARG ZIG_SHA256_AARCH64=a1546d5646eb184437918d6635ca6b762a0e889eac09cef720ee7a1ed3fe7795
RUN arch=$(uname -m) \
 && case "$arch" in x86_64) sum=$ZIG_SHA256_X86_64 ;; aarch64) sum=$ZIG_SHA256_AARCH64 ;; *) exit 1 ;; esac \
 && curl -fsSL -o /tmp/zig.tar.xz "https://ziglang.org/download/${ZIG_VERSION}/zig-${arch}-linux-${ZIG_VERSION}.tar.xz" \
 && echo "${sum}  /tmp/zig.tar.xz" | sha256sum -c - \
 && mkdir -p /opt/zig \
 && tar xJf /tmp/zig.tar.xz -C /opt/zig --strip-components=1 \
 && ln -s /opt/zig/zig /usr/local/bin/zig \
 && rm /tmp/zig.tar.xz

ENV LVGL_DIR=/opt/lvgl
WORKDIR /src
