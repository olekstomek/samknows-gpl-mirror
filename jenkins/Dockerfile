ARG BASE_IMAGE
FROM ${BASE_IMAGE}

ARG USER_ID
ARG GROUP_ID
RUN groupadd -g ${GROUP_ID} builder && useradd -u ${USER_ID} -g ${GROUP_ID} builder -m
RUN dnf install bzip2 git-core make ncurses-devel patch perl python2 wget which xz zlib-static --setopt install_weak_deps=false -y
