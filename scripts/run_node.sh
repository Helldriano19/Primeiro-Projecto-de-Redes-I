#!/bin/sh
set -eu
if [ "$#" -lt 1 ]; then echo 'Uso: run_node.sh <porta-TCP> [IP-boot] [porta-boot]' >&2; exit 1; fi
cd "$(dirname "$0")/.."
exec ./bin/ddt -t "$1" -i "${2:-192.168.56.21}" -p "${3:-58000}"
