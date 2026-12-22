
#!/usr/bin/env bash

set -Eeuo pipefail

PROFILE="${1:-none}"
PERF="/usr/lib/linux-tools/6.8.0-155-generic/perf"

case "$PROFILE" in
    none|1|2|both) ;;
    *)
        echo "Usage: $0 [none|1|2|both]"
        exit 1
        ;;
esac

# Build
# cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release 
# cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
#     -DCMAKE_CXX_FLAGS="-O3 -march=native"
# cmake -S . -B build \
#     -DCMAKE_BUILD_TYPE=RelWithDebInfo \
#     -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g -fno-omit-frame-pointer"

cmake --build build -j

# Start both snakes
PORT=10000 ./build/battlesnake_starter_cpp > snake1out.txt 2>&1 &
SNAKE1_PID=$!

PORT=10001 ./build/battlesnake_starter_cpp > snake2out.txt 2>&1 &
SNAKE2_PID=$!

PERF1_PID=""
PERF2_PID=""

# Cleanup both processes on exit
cleanup() {
    echo "Stopping profilers..."

    if [[ -n "$PERF1_PID" ]]; then
        sudo -n kill -INT "$PERF1_PID" 2>/dev/null || true
        wait "$PERF1_PID" 2>/dev/null || true
    fi

    if [[ -n "$PERF2_PID" ]]; then
        sudo -n kill -INT "$PERF2_PID" 2>/dev/null || true
        wait "$PERF2_PID" 2>/dev/null || true
    fi

    echo "Stopping snakes..."

    kill "$SNAKE1_PID" "$SNAKE2_PID" 2>/dev/null || true

    wait "$SNAKE1_PID" "$SNAKE2_PID" 2>/dev/null || true

    echo "Both snakes stopped."
}

trap cleanup EXIT

# Handle Ctrl+C and termination
trap 'exit 130' INT
trap 'exit 143' TERM

# Give servers time to start
sleep 1

# Check that both servers are alive
if ! kill -0 "$SNAKE1_PID" 2>/dev/null ||
   ! kill -0 "$SNAKE2_PID" 2>/dev/null; then
    echo "Error: One or both snakes failed to start."
    exit 1
fi

# Start profilers if requested
if [[ "$PROFILE" != "none" ]]; then
    if [[ ! -x "$PERF" ]]; then
        echo "Error: perf executable not found at $PERF"
        exit 1
    fi

    sudo -v

    if [[ "$PROFILE" == "1" || "$PROFILE" == "both" ]]; then
        sudo -n "$PERF" record \
            -e cpu-clock -F 99 -g --call-graph dwarf \
            -p "$SNAKE1_PID" -o snake1.data &
        PERF1_PID=$!
    fi

    if [[ "$PROFILE" == "2" || "$PROFILE" == "both" ]]; then
        sudo -n "$PERF" record \
            -e cpu-clock -F 99 -g --call-graph dwarf \
            -p "$SNAKE2_PID" -o snake2.data &
        PERF2_PID=$!
    fi

    echo "Profiling mode: $PROFILE"
fi

# Run game
../battlesnake_1.2.3_Linux_x86_64/battlesnake play \
    --name "s1" --url http://localhost:10000 \
    --name "s2" --url http://localhost:10001 \
    -g standard -v --browser -t 2000000  \
    # --seed 1797924043803372368
    # --seed 1796756267924050029
    # --seed 1796632848959836681
    # --name "s2" --url https://battlesnake-cpp.onrender.com \
