
# Build stage
FROM ubuntu:24.04 AS build

RUN apt-get update && apt-get install -y \
    g++ \
    cmake \
    make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release

RUN cmake --build build --parallel 2


# Runtime stage
FROM ubuntu:24.04

RUN apt-get update && apt-get install -y \
    libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY --from=build \
    /app/build/battlesnake_starter_cpp \
    ./battlesnake_starter_cpp

EXPOSE 10000

CMD ["./battlesnake_starter_cpp"]
