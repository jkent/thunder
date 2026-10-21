#!/bin/sh

set -e

./build.sh bootstub
./thunder.py nand block erase 0
./thunder.py nand raw load --no-oob buildDir.bootstub/subprojects/bootstub/bootstub.bin
