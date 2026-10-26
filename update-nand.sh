#!/bin/sh

set -e

./build.sh bootstub
#./build.sh thunder
./thunder.py nand block erase 0
#./thunder.py nand raw load --skip-oob buildDir.bootstub/bootstub/bootstub.bin
./thunder.py nand hwecc load buildDir.bootstub/bootstub/bootstub.bin
./thunder.py nand hwecc load buildDir.thunder/thunder/thunder.bin 32
