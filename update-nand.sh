#!/bin/sh

set -e

./run.sh thunder
while ! lsusb -d 0403:7BAD > /dev/null; do
    sleep 0.1
done
./thunder.py nand block erase 0
./thunder.py nand hwecc load buildDir.loader/loader/loader.bin
./thunder.py nand hwecc load buildDir.thunder/thunder/thunder.bin 32
