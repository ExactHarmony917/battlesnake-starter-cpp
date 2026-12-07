
#!/usr/bin/env bash

set -Eeuo pipefail

# Build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j

# Start both snakes
PORT=10000 ./build/battlesnake_starter_cpp > snake1out.txt 2>&1 &
SNAKE1_PID=$!

PORT=10001 ./build/battlesnake_starter_cpp > snake2out.txt 2>&1 &
SNAKE2_PID=$!

# Cleanup both processes on exit
cleanup() {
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

# Run game
../battlesnake_1.2.3_Linux_x86_64/battlesnake play \
    --name "s1" --url http://localhost:10000 \
    --name "s2" --url http://localhost:10001 \
    -g standard -v --browser -t 2000000 
    # --seed 1796632848959836681