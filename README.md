# softer
softer a *soft*ware render*er* written in C99.
it doesn't depend on anything (excluding `tools/`).
currently it supports macOS, Linux, and potentially other *nix systems. Windows is unsupported.
btw, PRs are welcome.

## building
since softer is a simple piece of software, there is no need for make, cmake, etc.

```console
$ cc -O2 -o softer softer.c -lm
```

## usage
```console
$ cc -O2 -o examples/01_board.so examples/01_board.c
$ ./softer examples/01_board.so
```

it'll create an `output.ppm` file.
do note that PPM doesn't support compression, and therefore `.ppm` files are huge compared to `.jpg` or `.png`.

even though PPM is simple and portable, sometimes you need a PNG.
```console
$ cc -O2 -o ./tools/ppm2png ./tools/ppm2png.c
$ ./tools/ppm2png output.ppm output.png
```

## examples
a pair of big shiny balls to bring your attention to this project.

![Balls](./assets/balls.png)

other, less interesting shader examples can be found in the `examples/` folder.
