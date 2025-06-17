FROM grpc/cxx:latest AS build

WORKDIR /app

COPY . /app

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build --target docusearch_server -- -j$(nproc)

FROM debian:stable-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY --from=build /app/build/src/docusearch_server /usr/local/bin/docusearch_server

EXPOSE 50051

ENTRYPOINT ["/usr/local/bin/docusearch_server"]


