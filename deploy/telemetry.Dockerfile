# syntax=docker/dockerfile:1
FROM ubuntu:24.04 AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential ca-certificates cmake git libssl-dev ninja-build unzip \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /work
COPY backend/ ./backend/
RUN cmake -S backend -B /build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DTELEMETRY_BUILD_TESTS=OFF \
    && cmake --build /build --target familiar-telemetry -j 2

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates libssl3t64 sqlite3 \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd --gid 10001 familiar \
    && useradd --uid 10001 --gid familiar --no-create-home familiar \
    && mkdir /data \
    && chown familiar:familiar /data

COPY --from=build /build/familiar-telemetry /usr/local/bin/familiar-telemetry
USER familiar
EXPOSE 8099
ENTRYPOINT ["/usr/local/bin/familiar-telemetry"]
CMD ["--addr", "0.0.0.0", "--port", "8099", "--db", "/data/telemetry.db", "--trust-proxy"]
