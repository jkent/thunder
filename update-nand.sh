#!/bin/sh

set -e

./build.sh bootstub
./build.sh thunder
./thunder.py nand block erase 0
./thunder.py nand hwecc load buildDir.loader/loader/loader.bin
./thunder.py nand hwecc load buildDir.thunder/thunder/thunder.bin 32
