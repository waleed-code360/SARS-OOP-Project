#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
DEPENDENCY_DIR="$BUILD_DIR/deps"
CROW_DIR="$DEPENDENCY_DIR/crow-1.2.1"
ASIO_DIR="$DEPENDENCY_DIR/asio-1-30-2"

if ! command -v g++ >/dev/null 2>&1; then
    echo "Error: g++ is required to build the SARS server." >&2
    exit 1
fi

if ! command -v git >/dev/null 2>&1; then
    echo "Error: git is required to fetch Crow and Asio." >&2
    exit 1
fi

mkdir -p "$DEPENDENCY_DIR"

if [[ ! -f "$CROW_DIR/include/crow.h" ]]; then
    echo "Fetching Crow v1.2.1..."
    git clone --depth 1 --branch v1.2.1 \
        https://github.com/CrowCpp/Crow.git "$CROW_DIR"
fi

if [[ ! -f "$ASIO_DIR/asio/include/asio.hpp" ]]; then
    echo "Fetching standalone Asio asio-1-30-2..."
    git clone --depth 1 --branch asio-1-30-2 \
        https://github.com/chriskohlhoff/asio.git "$ASIO_DIR"
fi

echo "Compiling SARS server..."
g++ -std=c++17 -Wall -Wextra -pedantic -pthread \
    -DASIO_STANDALONE \
    "-DSARS_FRONTEND_DIR=\"$ROOT_DIR/frontend\"" \
    -I"$CROW_DIR/include" \
    -I"$ASIO_DIR/asio/include" \
    "$ROOT_DIR/backend/src/server.cpp" \
    "$ROOT_DIR/backend/src/BookingManager.cpp" \
    "$ROOT_DIR/backend/src/FileManager.cpp" \
    "$ROOT_DIR/backend/src/Lecture.cpp" \
    "$ROOT_DIR/backend/src/Room.cpp" \
    "$ROOT_DIR/backend/src/Section.cpp" \
    "$ROOT_DIR/backend/src/Teacher.cpp" \
    -o "$BUILD_DIR/sars_server"

echo "Starting SARS at http://127.0.0.1:18080"
echo "Leave this terminal open; press Ctrl+C to stop the server."
exec "$BUILD_DIR/sars_server"
