#!/bin/sh

set -xe

cc -O2 -shared -o ./examples/00_empty.so       ./examples/00_empty.c
cc -O2 -shared -o ./examples/01_board.so       ./examples/01_board.c
cc -O2 -shared -o ./examples/10_uv.so          ./examples/10_uv.c
cc -O2 -shared -o ./examples/11_circle.so      ./examples/11_circle.c
cc -O2 -shared -o ./examples/50_raymarching.so ./examples/50_raymarching.c

cc -O2 -o ./softer ./softer.c

# TODO: check if `convert` command is available.
./softer ./examples/00_empty.so
convert ./output.ppm ./assets/empty.png

./softer ./examples/01_board.so
convert ./output.ppm ./assets/board.png

./softer ./examples/10_uv.so
convert ./output.ppm ./assets/uv.png

./softer ./examples/11_circle.so
convert ./output.ppm ./assets/circle.png

./softer ./examples/50_raymarching.so
convert ./output.ppm ./assets/balls.png

rm output.ppm
