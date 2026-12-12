/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

/* WARNING: THIS PROGRAM ONLY SUPPORTS PPM FILES FROM `softer` */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* TODO: do not use stb_image_write.h */
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

static unsigned char *ppm_load(const char *filename, int *width, int *height) {
    FILE *f = fopen(filename, "rb");
    char magic[3];
    int w, h, maxval;

    assert(fscanf(f, "%2s%d%d%d", magic, &w, &h, &maxval) == 4);
    assert(strncmp(magic, "P6", 2) == 0);
    assert(w > 0 && h > 0 && maxval == 255);

    *width = w;
    *height = h;

    assert(fgetc(f) == '\n');

    size_t bytes = 3 * w * h;
    void *data = malloc(bytes);
    assert(data);

    assert(fread(data, 1, bytes, f) == bytes);

    fclose(f);

    return data;
}

static void usage(const char *progname) {
    fprintf(stderr, "usage: %s input.ppm output.png\n", progname);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        const char *progname = argv[0];
        usage(progname);
        return 1;
    }

    const char *input = argv[1];
    const char *output = argv[2];

    int width, height;
    void *data = ppm_load(input, &width, &height);
    stbi_write_png(output, width, height, 3, data, 0);

    return 0;
}
