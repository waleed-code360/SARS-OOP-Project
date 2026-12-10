#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
DEPENDENCY_DIR="$BUILD_DIR/deps"
CROW_DIR="$DEPENDENCY_DIR/crow-1.2.1"
ASIO_DIR="$DEPENDENCY_DIR/asio-1-30-2"
CROW_REVISION="575146274a8f1d8b7a455b71566325d5b15699ad"
ASIO_REVISION="12e0ce9e0500bf0f247dbd1ae894272656456079"

if ! command -v g++ >/dev/null 2>&1; then
    echo "Error: g++ is required to build the SARS server." >&2
    exit 1
fi

if ! command -v git >/dev/null 2>&1; then
    echo "Error: git is required to fetch Crow and Asio." >&2
    exit 1
fi

mkdir -p "$DEPENDENCY_DIR"

ensure_dependency() {
    local directory="$1"
    local repository="$2"
    local reference="$3"
    local revision="$4"
    local header="$5"

    if [[ -d "$directory" ]] && [[ ! -d "$directory/.git" ]]; then
        echo "Error: cannot verify incomplete cached dependency at $directory." >&2
        exit 1
    fi
    if [[ ! -f "$directory/$header" ]]; then
        rm -rf "$directory"
        git clone --depth 1 --branch "$reference" "$repository" "$directory"
    fi

    local current_revision
    current_revision="$(git -C "$directory" rev-parse HEAD 2>/dev/null || true)"
    if [[ -z "$current_revision" ]]; then
        current_revision="$(cat "$directory/.git/HEAD")"
    fi
    if [[ "$current_revision" != "$revision" ]]; then
        git -C "$directory" fetch --depth 1 origin "$revision"
        git -C "$directory" checkout --detach "$revision"
        current_revision="$(git -C "$directory" rev-parse HEAD)"
    fi

    if [[ "$current_revision" != "$revision" ]]; then
        echo "Error: could not verify $repository revision." >&2
        exit 1
    fi
}

ensure_dependency "$CROW_DIR" "https://github.com/CrowCpp/Crow.git" \
    "v1.2.1" "$CROW_REVISION" "include/crow.h"
ensure_dependency "$ASIO_DIR" "https://github.com/chriskohlhoff/asio.git" \
    "asio-1-30-2" "$ASIO_REVISION" "asio/include/asio.hpp"

echo "Compiling SARS server..."
g++ -std=c++17 -Wall -Wextra -pedantic -pthread \
    -DASIO_STANDALONE \
    "-DSARS_FRONTEND_DIR=\"$ROOT_DIR/frontend\"" \
    -I"$CROW_DIR/include" \
    -I"$ASIO_DIR/asio/include" \
    "$ROOT_DIR/backend/src/server.cpp" \
    "$ROOT_DIR/backend/src/BookingManager.cpp" \
    "$ROOT_DIR/backend/src/AuthManager.cpp" \
    "$ROOT_DIR/backend/src/FileManager.cpp" \
    "$ROOT_DIR/backend/src/Lecture.cpp" \
    "$ROOT_DIR/backend/src/ScheduleAdvisor.cpp" \
    "$ROOT_DIR/backend/src/Room.cpp" \
    "$ROOT_DIR/backend/src/Section.cpp" \
    "$ROOT_DIR/backend/src/Teacher.cpp" \
    -o "$BUILD_DIR/sars_server"
