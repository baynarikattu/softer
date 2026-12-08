/*
    MIT License

    Copyright (c) 2026 baynarikattu

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.
*/

/*  A REAL README

    it's a software renderer written in C99.
    it doesn't depend on anything.

    you only need a C compiler to build it:
    ```console
    $ cc -O2 -o raymarcher raymarcher.c -lm
    ```

    you can either run it without arguments
    and it would use the embedded shader:
    ```console
    $ ./raymarcher
    ```

    or provide an external shader:
    ```console
    $ cc -O2 -o shaders/01_board.so shaders/01_board.c
    $ ./raymarcher shaders/01_board.so
    ```

    it'll create an `output.ppm` file.
    even though PPM is simple and portable,
    sometimes you need a PNG.
    ```console
    $ convert output.ppm output.png
    ```
*/

/* TODO:
    - Windows support (pthreads.h and dlfcn.h)
    - add runtime model loader
    - add video output support
*/

/* BUG:
    when compiling a shader like this with `clang-19`:
    ```c
    vec4 shader(vec2 fragCoord) {
        const float grayScale = fragCoord.x / iResolution.x;
        return (vec4) {grayScale, grayScale, grayScale, 0};
    }
    ```
    the gradient produced with `-O0` or `-O1` flag is correct - from black `vec3(0.0)` to `white vec3(1.0)`,
    but with `-O2` or `-O3` flag it is incorrect - from black `vec3(0.0)` to gray `vec3(0.5)`.
*/

#include <assert.h>
#include <dlfcn.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* macOS doesn't support C11 threads.
 * Windows doesn't support POSIX threads.
 * while Linux supports both, it's not popular enough to drop support for other OSes.
 *
 * coding is torture :sob:
 */
#include <pthread.h>

#define WIDTH 800
#define HEIGHT 600

#define MAX_ITER 800
#define MAX_DIST 100
#define MIN_DIST 0.001
#define EPSILON 0.001
#define SAMPLES_PER_RAY 8
#define MAX_REFLECTION 2

#define THREAD_COUNT 4


#define ASSERT(...) assert(__VA_ARGS__)
#define UNREACHABLE(...) assert(!"unreachable")
#define ARRAY_LEN(arr) (sizeof((arr))/sizeof((arr)[0]))

/* vectors */

typedef struct {
    float x, y;
} vec2;

typedef struct {
    float x, y, z;
} vec3;

typedef struct {
    float x, y, z, w;
} vec4;

vec3 vec3_f(float f) {
    return (vec3) {f, f, f};
}

vec2 vec2_add(vec2 a, vec2 b) {
    return (vec2) {
        .x = a.x + b.x,
        .y = a.y + b.y,
    };
}

vec2 vec2_sub(vec2 a, vec2 b) {
    return (vec2) {
        .x = a.x - b.x,
        .y = a.y - b.y,
    };
}

vec2 vec2_mul(vec2 a, vec2 b) {
    return (vec2) {
        .x = a.x * b.x,
        .y = a.y * b.y,
    };
}

vec2 vec2_div(vec2 a, vec2 b) {
    return (vec2) {
        .x = a.x / b.x,
        .y = a.y / b.y,
    };
}

vec2 vec2_mulf(vec2 a, float f) {
    return (vec2) {
        .x = a.x * f,
        .y = a.y * f,
    };
}

vec2 vec2_divf(vec2 a, float f) {
    return (vec2) {
        .x = a.x / f,
        .y = a.y / f,
    };
}

vec3 vec3_add(vec3 a, vec3 b) {
    return (vec3) {
        .x = a.x + b.x,
        .y = a.y + b.y,
        .z = a.z + b.z,
    };
}

vec3 vec3_sub(vec3 a, vec3 b) {
    return (vec3) {
        .x = a.x - b.x,
        .y = a.y - b.y,
        .z = a.z - b.z,
    };
}

vec3 vec3_mul(vec3 a, vec3 b) {
    return (vec3) {
        .x = a.x * b.x,
        .y = a.y * b.y,
        .z = a.z * b.z,
    };
}

vec3 vec3_div(vec3 a, vec3 b) {
    return (vec3) {
        .x = a.x / b.x,
        .y = a.y / b.y,
        .z = a.z / b.z,
    };
}

vec3 vec3_neg(vec3 v) {
    return (vec3) {
        .x = -v.x,
        .y = -v.y,
        .z = -v.z,
    };
}

vec3 vec3_addf(vec3 v, float f) {
    return (vec3) {
        .x = v.x + f,
        .y = v.y + f,
        .z = v.z + f,
    };
}

vec3 vec3_subf(vec3 v, float f) {
    return (vec3) {
        .x = v.x - f,
        .y = v.y - f,
        .z = v.z - f,
    };
}

vec3 vec3_mulf(vec3 v, float f) {
    return (vec3) {
        .x = v.x * f,
        .y = v.y * f,
        .z = v.z * f,
    };
}

vec3 vec3_divf(vec3 v, float f) {
    return (vec3) {
        .x = v.x / f,
        .y = v.y / f,
        .z = v.z / f,
    };
}

float vec3_dot(vec3 a, vec3 b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

float vec3_length(vec3 v) {
    return sqrtf(vec3_dot(v, v));
}

vec3 vec3_norm(vec3 v) {
    return vec3_divf(v, vec3_length(v));
}

/* colors */

typedef struct {
    const uint8_t r, g, b;
} cvec3;

/* TONOTDO: sort in bit order ({0,0,0}, {0,0,1}, {0,1,0}, ...) */
const cvec3 RED     = { 1, 0, 0 };
const cvec3 GREEN   = { 0, 1, 0 };
const cvec3 BLUE    = { 0, 0, 1 };
const cvec3 YELLOW  = { 1, 1, 0 };
const cvec3 MAGENTA = { 1, 0, 1 };
const cvec3 CYAN    = { 0, 1, 1 };
const cvec3 WHITE   = { 1, 1, 1 };
const cvec3 BLACK   = { 0, 0, 0 };

cvec3 cvec3_from_int(uint32_t color) {
    return (cvec3) {
        .r = (color >> 0)  & 0xFF,
        .g = (color >> 8)  & 0xFF,
        .b = (color >> 16) & 0xFF,
    };
}

/* framebuffer */

typedef struct {
    int width, height;
    uint8_t *data;
} Framebuffer;

void fb_plot(Framebuffer fb, int x, int y, cvec3 color) {
    ASSERT(fb.data);

    size_t i = (x + y * fb.width) * 3;
    fb.data[i + 0] = color.r;
    fb.data[i + 1] = color.g;
    fb.data[i + 2] = color.b;
}

void fb_fill(Framebuffer fb, cvec3 color) {
    ASSERT(fb.data);

    for (int i = 0; i < fb.width * fb.height; i++) {
        fb.data[i * 3 + 0] = color.r;
        fb.data[i * 3 + 1] = color.g;
        fb.data[i * 3 + 2] = color.b;
    }
}

/* gg (general graphics) */

float clamp(float x, float min, float max) {
    return fmaxf(fminf(x, max), min);
}

vec3 mix(vec3 a, vec3 b, float t) {
    return (vec3) {
        .x = a.x * (1.0 - t) + b.x * t,
        .y = a.y * (1.0 - t) + b.y * t,
        .z = a.z * (1.0 - t) + b.z * t,
    };
}

vec3 reflect(vec3 i, vec3 n) {
    return vec3_sub(i, vec3_mulf(n, 2.0 * vec3_dot(n, i)));
}

/* TODO:
    - `rand()` -> `pseudoRand()`
    - optimize `randomOnSphere()`
*/
vec3 randomOnSphere(void) {
    /* the odds are in our favor */
    while (1) {
        vec3 v = {
            .x = (float)rand() / (float)RAND_MAX * 2.0 - 1.0,
            .y = (float)rand() / (float)RAND_MAX * 2.0 - 1.0,
            .z = (float)rand() / (float)RAND_MAX * 2.0 - 1.0,
        };
        if (vec3_length(v) <= 1.0) return vec3_norm(v);
    }
}

vec3 randomOnHemisphere(vec3 n) {
    ASSERT(fabs(vec3_length(n)) - 1.0 < EPSILON);

    vec3 p = randomOnSphere();
    if (vec3_dot(p, n) < 0.0) return vec3_neg(p);
    return p;
}

/* ray marching */
/* TODO: add sdf for triangle */

cvec3 vec4_to_cvec3(vec4 v) {
    return (cvec3) {
        .r = clamp(v.x * 255, 0, 255),
        .g = clamp(v.y * 255, 0, 255),
        .b = clamp(v.z * 255, 0, 255),
    };
}

float sdSphere(vec3 p, float r) {
    return vec3_length(p) - r;
}

/* TODO: add `MATERIAL_TRANSPARENT` to `Material` enum */
typedef enum {
    MATERIAL_REFLECTIVE,
    MATERIAL_MATTE,
    MATERIAL_COUNT,
} Material;

typedef struct {
    float dist;
    Material mat;
    vec3 color;
} Fetch;

Fetch map(vec3 p) {
    ASSERT(MATERIAL_COUNT == 2 && "update this");

    const vec3 spherePos = {-1.0, 0.0, 0.0};
    const float sphere = sdSphere(vec3_sub(p, spherePos), 1.0);

    const vec3 spherePos2 = {1.0, 0.0, 0.0};
    const float sphere2 = sdSphere(vec3_sub(p, spherePos2), 1.0);

    const float plane = p.y + 1;

    const float dists[3] = { sphere, sphere2, plane };
    const Material mats[3] = { MATERIAL_REFLECTIVE, MATERIAL_MATTE, MATERIAL_MATTE };
    vec3 colors[3] = {
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 1.0},
        {0.41, 0.41, 0.41},
    };

    /* find the index of min. */
    size_t index = 0;
    for (size_t i = 0; i < ARRAY_LEN(dists); i++) {
        if (dists[i] < dists[index]) index = i;
    }

    return (Fetch) {
        .dist = dists[index],
        .mat = mats[index],
        .color = colors[index],
    };
}

typedef struct {
    float dist;
    bool hit;
    Material mat;
    vec3 color;
} Hit;

Hit rayMarch(vec3 ro, vec3 rd) {
    float t = 0.0;
    bool hit = false;
    Material mat;
    vec3 color;

    for (int i = 0; i < MAX_ITER; i++) {
        vec3 p = vec3_add(ro, vec3_mulf(rd, t));

        Fetch f = map(p);
        mat = f.mat;
        color = f.color;
        float d = f.dist;

        t += d;

        if (t > MAX_DIST) {
            hit = false;
            break;
        }
        if (d < MIN_DIST) {
            hit = true;
            break;
        }
    }
    return (Hit) {
        .dist = t,
        .hit = hit,
        .mat = mat,
        .color = color,
    };
}

vec3 getNormal(vec3 p) {
    const vec3 dx = {EPSILON, 0, 0};
    const vec3 dy = {0, EPSILON, 0};
    const vec3 dz = {0, 0, EPSILON};

    return vec3_norm((vec3) {
        .x = map(vec3_add(p, dx)).dist - map(vec3_sub(p, dx)).dist,
        .y = map(vec3_add(p, dy)).dist - map(vec3_sub(p, dy)).dist,
        .z = map(vec3_add(p, dz)).dist - map(vec3_sub(p, dz)).dist,
    });
}

vec3 getSkyColor(vec3 rd) {
    const float t = 0.5 * (rd.y + 1.0);
    return mix((vec3) {0.8, 0.9, 1.0}, (vec3) {0.2, 0.4, 0.8}, t);
}

vec3 trace(vec3 ro, vec3 rd, int depth) {
    if (depth <= 0) return (vec3) {0.0, 0.0, 0.0};

    const vec3 sky = getSkyColor(rd);

    const Hit h = rayMarch(ro, rd);
    if (!h.hit) return sky;

    const vec3 p = vec3_add(ro, vec3_mulf(rd, h.dist));
    const vec3 n = getNormal(p);
    const vec3 o = vec3_add(p, vec3_mulf(n, 0.01));

    ASSERT(MATERIAL_COUNT == 2 && "update this");
    vec3 d, col;
    switch (h.mat) {
        case MATERIAL_REFLECTIVE: {
            d = reflect(rd, n);
            col = trace(o, d, depth - 1);
        } break;
        case MATERIAL_MATTE: {
            vec3 sum = {0.0, 0.0, 0.0};
            for (int i = 0; i < SAMPLES_PER_RAY; i++) {
                d = randomOnHemisphere(n);
                vec3 sampleColor = trace(o, d, depth - 1);
                sum = vec3_add(sum, sampleColor);
            }
            col = vec3_divf(sum, SAMPLES_PER_RAY);
        } break;
        case MATERIAL_COUNT: UNREACHABLE();
    }

    return mix(h.color, col, 0.5);
}

typedef vec4 (*Shader)(vec2 iResolution, vec2 fragCoord);

typedef struct {
    void *handle;
    Shader ptr;
} ShaderHandler;

vec4 default_shader(vec2 iResolution, vec2 fragCoord) {
    const vec2 uv = vec2_divf(vec2_sub(vec2_mulf(fragCoord, 2.0), iResolution), iResolution.y);
    const vec3 ro = {0.0, 0.0, -3.0};
    const vec3 rd = vec3_norm((vec3) {uv.x, uv.y, 1.0});

    const vec3 avg = trace(ro, rd, MAX_REFLECTION);
    const vec3 col = avg;

    return (vec4) {col.x, col.y, col.z, 1.0};
}

/* multithreading */

typedef struct {
    int width, height;
    const char *filename;
} Config;

typedef struct {
    int id;
    int thread_count;
    Framebuffer fb;
    Shader shader;
} ThreadContext;

void *worker(void *arg) {
    const ThreadContext ctx = *(ThreadContext *)arg;
    const vec2 iResolution = { ctx.fb.width, ctx.fb.height };

    for (int j = ctx.id; j < ctx.fb.height; j += ctx.thread_count) {
        for (int i = 0; i < ctx.fb.width; i++) {
            const vec2 fragCoord = { i, ctx.fb.height - j };

            const vec4 shaderOut = ctx.shader(iResolution, fragCoord);
            const cvec3 color = vec4_to_cvec3(shaderOut);

            fb_plot(ctx.fb, i, j, color);
        }
    }

    return NULL;
}

void run_workers(Framebuffer fb, Shader shader) {
    pthread_t threads[THREAD_COUNT];
    ThreadContext ctxs[THREAD_COUNT];

    fprintf(stderr, "[info] the renderer is using %d threads.\n", THREAD_COUNT);

    /* run workers */
    for (int i = 0; i < THREAD_COUNT; i++) {
        ThreadContext *ctx = &ctxs[i];
        ctx->id = i;
        ctx->shader = shader;
        ctx->thread_count = THREAD_COUNT;
        ctx->fb = fb;
        pthread_create(&threads[i], NULL, worker, ctx);
    }

    /* wait for workers */
    for (int i = 0; i < THREAD_COUNT; i++) {
        pthread_join(threads[i], NULL);
    }
}

/* PPM (portable pixmap) */

void write_ppm(const char *filename, int width, int height, uint8_t *data) {
    ASSERT(filename && data);

    FILE *f = fopen(filename, "wb");
    ASSERT(f);

    fprintf(f, "P6 %d %d 255\n", width, height);
    fwrite(data, sizeof(cvec3), width*height, f);
    fclose(f);

    fprintf(stderr, "[info] wrote %s\n", filename);
}

void usage(const char *progname) {
    fprintf(stderr, "usage: %s [FILE]\nwhere [FILE] is a dynamic/shared library.\n", progname);
}

bool load_shader(const char *filename, ShaderHandler *out) {
    out->handle = dlopen(filename, RTLD_LAZY | RTLD_LOCAL);
    if (!out->handle) {
        fprintf(stderr, "[error] failed to open %s: %s\n", filename, dlerror());
        return false;
    }

    out->ptr = dlsym(out->handle, "shader");
    const char *error = dlerror();
    if (error) {
        fprintf(stderr, "[error] failed to load symbol `shader` from `%s`: %s\n", filename, error);
        return false;
    }

    return true;
}

void unload_shader(ShaderHandler sh) {
    dlclose(sh.handle);
}

/* TODO:
    - add an optional flag for output filename
    - add an optional flags to set width and height
    - add an optional flags to set rendering settings
      (`MAX_ITER`, `MAX_DIST`, `MIN_DIST`, `EPSILON`, `SAMPLES_PER_RAY`, `MAX_REFLECTION`)
*/
int main(int argc, char **argv) {
    Config c = {
        .width = WIDTH,
        .height = HEIGHT,
        .filename = "output.ppm"
    };

    const char *progname = argv[0];

    Framebuffer fb = {
        .width = c.width,
        .height = c.height,
        .data = malloc(c.width * c.height * sizeof(cvec3)),
    };

    /* fill the framebuffer with MAGENTA so multithreading
     * buffer splitting errors become obvious. */
    fb_fill(fb, MAGENTA);

    ShaderHandler sh;
    if (argc != 2) {
        usage(progname);
        fprintf(stderr, "[info] no shader is provided. using the default one.\n");
        sh.ptr = default_shader;
    } else {
        const char *filename = argv[1];
        if (!load_shader(filename, &sh)) return 1;
        fprintf(stderr, "[info] using %s as a shader.\n", filename);
    }

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    clock_t raw_start = clock();
    run_workers(fb, sh.ptr);
    clock_t raw_end = clock();
    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec  - start.tv_sec) +
                     (end.tv_nsec - start.tv_nsec) / 1e9;
    fprintf(stderr, "[debug] it took %.6lf seconds to render the image.\n", elapsed);
    fprintf(stderr, "[debug] and %lu units of cpu time\n", raw_end - raw_start);

    write_ppm(c.filename, fb.width, fb.height, fb.data);

    unload_shader(sh);
    free(fb.data);
    return 0;
}
