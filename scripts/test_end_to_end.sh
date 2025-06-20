#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
VENV_DIR="${ROOT_DIR}/.venv"
SERVER_BIN="${BUILD_DIR}/src/docusearch_server"
SERVER_LOG="${BUILD_DIR}/server.log"

echo "[1/4] Configuring and building C++ server..."
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" --target docusearch_server -- -j"$(command -v nproc >/dev/null 2>&1 && nproc || sysctl -n hw.logicalcpu)"

echo "[2/4] Starting server in background..."
mkdir -p "${BUILD_DIR}"
("${SERVER_BIN}" > "${SERVER_LOG}" 2>&1) &
SERVER_PID=$!
sleep 2
echo "    Server PID: ${SERVER_PID}"

cleanup() {
  echo "Stopping server (PID ${SERVER_PID})..."
  if kill -0 "${SERVER_PID}" 2>/dev/null; then
    kill "${SERVER_PID}" || true
    wait "${SERVER_PID}" 2>/dev/null || true
  fi
}
trap cleanup EXIT

echo "[3/4] Preparing Python environment..."
if [ ! -d "${VENV_DIR}" ]; then
  python3 -m venv "${VENV_DIR}"
fi
# shellcheck disable=SC1090
source "${VENV_DIR}/bin/activate"
python -m pip install --upgrade pip >/dev/null 2>&1 || true
python -m pip install grpcio grpcio-tools >/dev/null

echo "[3a/4] Generating Python gRPC stubs..."
python -m grpc_tools.protoc \
  -I "${ROOT_DIR}/proto" \
  --python_out="${ROOT_DIR}/clients/python" \
  --grpc_python_out="${ROOT_DIR}/clients/python" \
  "${ROOT_DIR}/proto/docusearch.proto"

echo "[4/4] Running multi-document smoke test..."
python "${ROOT_DIR}/clients/python/smoke_test_multi_docs.py" "localhost:50051" "${ROOT_DIR}/data"

echo "End-to-end test completed successfully."


