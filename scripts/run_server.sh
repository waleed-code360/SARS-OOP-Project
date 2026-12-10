#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
"$ROOT_DIR/scripts/build_server.sh"
cd "$ROOT_DIR"
echo "Starting SARS at http://127.0.0.1:${SARS_PORT:-18080}"
echo "Press Ctrl+C to stop the server."
exec "$ROOT_DIR/build/sars_server"
