#!/bin/sh

set -xe

cc -O2 -shared -o ./examples/00_empty.so       ./examples/00_empty.c
cc -O2 -shared -o ./examples/01_board.so       ./examples/01_board.c
cc -O2 -shared -o ./examples/10_uv.so          ./examples/10_uv.c
cc -O2 -shared -o ./examples/11_circle.so      ./examples/11_circle.c
cc -O2 -shared -o ./examples/50_raymarching.so ./examples/50_raymarching.c

cc -O2 -o ./softer        ./softer.c
cc -O2 -o ./tools/ppm2png ./tools/ppm2png.c

./softer ./examples/00_empty.so
./tools/ppm2png ./output.ppm ./assets/empty.png

./softer ./examples/01_board.so
./tools/ppm2png ./output.ppm ./assets/board.png

./softer ./examples/10_uv.so
./tools/ppm2png ./output.ppm ./assets/uv.png

./softer ./examples/11_circle.so
./tools/ppm2png ./output.ppm ./assets/circle.png

./softer ./examples/50_raymarching.so
./tools/ppm2png ./output.ppm ./assets/balls.png

rm output.ppm
