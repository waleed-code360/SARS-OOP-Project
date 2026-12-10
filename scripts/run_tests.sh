#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p build/tests

for test_name in BookingManagerTest FileManagerTest AdvancedFeaturesTest AuthManagerTest; do
    echo "Testing $test_name"
    g++ -std=c++17 -Wall -Wextra -pedantic \
        "backend/tests/${test_name}.cpp" \
        backend/src/Room.cpp backend/src/Teacher.cpp \
        backend/src/Section.cpp backend/src/Lecture.cpp \
        backend/src/BookingManager.cpp backend/src/FileManager.cpp \
        backend/src/ScheduleAdvisor.cpp backend/src/AuthManager.cpp \
        -o "build/tests/$test_name"
    "build/tests/$test_name"
done

node --check frontend/js/app.js 2>/dev/null || {
    if command -v node >/dev/null 2>&1; then
        exit 1
    fi
    echo "Node.js not installed: JavaScript syntax check skipped."
}
