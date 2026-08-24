#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build}"
BUILD_TYPE="${BUILD_TYPE:-Debug}"
TARGET="${BUILD_DIR}/browser-engine"

usage() {
    printf '%s\n' \
        "Usage: scripts/browser.sh <command>" \
        "" \
        "Commands:" \
        "  build       Configure and compile the browser" \
        "  test        Build and run all deterministic tests" \
        "  run         Build and open a URL/file (argument or URL environment variable)" \
        "  google      Build and attempt https://www.google.com" \
        "  youtube     Build and attempt https://www.youtube.com" \
        "  all         Build, test, then attempt Google and YouTube" \
        "" \
        "Examples:" \
        "  scripts/browser.sh build" \
        "  scripts/browser.sh test" \
        "  scripts/browser.sh run fixtures/index.html" \
        "  URL=https://example.test scripts/browser.sh run" \
        "  scripts/browser.sh google" \
        "  scripts/browser.sh youtube"
}

build() {
    cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" -DBROWSER_ENGINE_BUILD_TESTS=ON
    cmake --build "${BUILD_DIR}" --parallel
}

test() {
    build
    ctest --test-dir "${BUILD_DIR}" --output-on-failure
}

run_url() {
    local url="${1:-${URL:-}}"
    if [[ -z "${url}" ]]; then
        printf 'Usage: %s run <url-or-file>\n' "$0" >&2
        exit 2
    fi
    build
    "${TARGET}" --open "${url}"
}

google() {
    build
    printf '%s\n' 'Attempting HTTPS access to https://www.google.com (real network, not CI)...'
    "${TARGET}" --open "https://www.google.com"
}

youtube() {
    build
    printf '%s\n' 'Attempting HTTPS access to https://www.youtube.com (real network, not CI)...'
    "${TARGET}" --open "https://www.youtube.com"
}

command_name="${1:-help}"
case "${command_name}" in
    build) build ;;
    test) test ;;
    run) shift; run_url "${1:-}" ;;
    google) google ;;
    youtube) youtube ;;
    all) test; google; youtube ;;
    help|-h|--help) usage ;;
    *) usage >&2; exit 2 ;;
esac
