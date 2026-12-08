#!/bin/sh

# WARN: **YOU DON'T HAVE TO USE THIS SCRIPT TO JUST COMPILE `raymarcher.c`**
#       it exists only to simplify building example shaders and rendering images.

cc -O2 -shared -o ./examples/00_empty.so  ./examples/00_empty.c
cc -O2 -shared -o ./examples/01_board.so  ./examples/01_board.c
cc -O2 -shared -o ./examples/10_uv.so     ./examples/10_uv.c
cc -O2 -shared -o ./examples/11_circle.so ./examples/11_circle.c

cc -O2 -o ./raymarcher ./raymarcher.c

# TODO: check if `convert` command exists.
./raymarcher ./examples/00_empty.so
convert ./output.ppm ./assets/empty.png

./raymarcher ./examples/01_board.so
convert ./output.ppm ./assets/board.png

./raymarcher ./examples/10_uv.so
convert ./output.ppm ./assets/uv.png

./raymarcher ./examples/11_circle.so
convert ./output.ppm ./assets/circle.png

rm output.ppm
