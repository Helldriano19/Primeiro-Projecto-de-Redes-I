#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
make clean all
echo "Compilação concluída. Para teste manual:"
echo "Terminal 1: ./bin/boot 58000"
echo "Terminal 2: ./bin/ddt -t 59001 -i 127.0.0.1 -p 58000"
echo "No terminal 2: join 7 10 ; show ; search 10 ; leave ; exit"
