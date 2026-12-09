# softer
it's a software renderer written in C99.
it doesn't depend on anything.

you only need a C compiler to build it:
```console
$ cc -O2 -o softer softer.c -lm
```

you should pass the shader as an argument:
```console
$ cc -O2 -o examples/01_board.so examples/01_board.c
$ ./softer examples/01_board.so
```

it'll create an `output.ppm` file.

even though PPM is simple and portable, sometimes you need a PNG.
```console
$ convert output.ppm output.png
```

## examples
a pair of big shiny balls to bring your attention to this project.

![Balls](./assets/balls.png)

other less interesting shader examples could be found at `examples/` folder.
