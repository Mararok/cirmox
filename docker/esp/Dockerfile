ARG DOCKER_TAG=v6.1.1@sha256:e5b767c64fdfdf427aa14cc7aaa15d24caf2f22c78241c5a3ed18150cfa7f05c
FROM espressif/idf:${DOCKER_TAG}

ENV LC_ALL=C.UTF-8
ENV LANG=C.UTF-8
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    ccache \
    clang-format \
    clang-tidy \
    && rm -rf /var/lib/apt/lists/*

RUN echo 'source /opt/esp/idf/export.sh > /dev/null 2>&1' >> /root/.bashrc

WORKDIR /workspace

ENTRYPOINT ["/opt/esp/entrypoint.sh"]
CMD ["/bin/bash"]