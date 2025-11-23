FROM silkeh/clang:17

RUN apt-get update && \
    apt-get install -y make cmake vim gdb git && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

CMD ["/bin/bash"]