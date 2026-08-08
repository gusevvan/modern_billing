# Изолированный тулчейн проекта. Ничего отсюда не устанавливается на хост —
# любая сборка/тест/lint выполняется только внутри контейнера, собранного из этого файла.
FROM ubuntu:24.04

ARG USER_UID=1000
ARG USER_GID=1000

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    clang-18 clang-tidy-18 clang-format-18 lld-18 libclang-rt-18-dev \
    gcc-13 g++-13 \
    cmake ninja-build \
    python3 python3-pip \
    ccache git curl ca-certificates \
    && rm -rf /var/lib/apt/lists/*

RUN update-alternatives --install /usr/bin/clang++ clang++ /usr/bin/clang++-18 100 \
    && update-alternatives --install /usr/bin/clang clang /usr/bin/clang-18 100 \
    && update-alternatives --install /usr/bin/clang-tidy clang-tidy /usr/bin/clang-tidy-18 100 \
    && update-alternatives --install /usr/bin/clang-format clang-format /usr/bin/clang-format-18 100 \
    && update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-13 100 \
    && update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-13 100

# conan ставится внутрь образа (изолированный python3 контейнера, не хостовый)
RUN pip install --no-cache-dir --break-system-packages "conan>=2.0,<3.0"

# ubuntu:24.04 base image already ships a "ubuntu" user/group on uid/gid 1000
RUN (userdel -r ubuntu 2>/dev/null || true) \
    && (groupdel ubuntu 2>/dev/null || true) \
    && groupadd -g ${USER_GID} dev \
    && useradd -m -u ${USER_UID} -g ${USER_GID} -s /bin/bash dev

USER dev
WORKDIR /workspace

RUN conan profile detect --force >/dev/null 2>&1 || true

# Гарантирует, что именованный Docker-том ccache-data унаследует владельца dev:dev при
# первом монтировании (Docker копирует содержимое из образа в пустой том), а не root —
# иначе ccache падает с Permission denied внутри непривилегированного контейнера.
RUN mkdir -p /home/dev/.ccache
