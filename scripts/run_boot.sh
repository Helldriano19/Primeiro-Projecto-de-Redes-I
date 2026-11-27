#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
exec ./bin/boot "${1:-58000}"
