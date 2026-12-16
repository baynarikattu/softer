/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

#include <assert.h>
#include <dlfcn.h> /* if you don't have it you can manually embed a shader into this file */
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(unix) || defined(__unix__) || defined(__unix) || (defined(__APPLE__) && defined(__MACH__))
#  include <unistd.h>
#  if _POSIX_VERSION >= 199309L
#    define REALTIME_SUPPORT
#  endif /* _POSIX_VERSION */
#  if _POSIX_VERSION >= 199506L
#    define THREAD_SUPPORT
#  endif /* _POSIX_VERSION */
#endif /* UNIX */

#if defined(THREAD_SUPPORT)
#include <pthread.h>
#endif

#define MAX_WORKER_COUNT 32

#define DEFAULT_WIDTH 800
#define DEFAULT_HEIGHT 600
#define DEFAULT_OUTPUT_FILENAME "output.ppm"
#define DEFAULT_WORKER_COUNT 4

#define shift(xs, xs_sz) (assert((xs_sz) > 0), (xs_sz)--, *(xs)++)

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z, w; } vec4;

typedef struct { const uint8_t r, g, b; } cvec3;

typedef vec4 (*Shader)(vec2 iResolution, vec2 fragCoord, float time);

typedef struct {
    void *handle;
    Shader ptr;
} ShaderHandler;

typedef struct {
    int width, height;
    uint8_t *data;
} Framebuffer;

typedef struct {
    int id;
    int thread_count;
    Framebuffer fb;
    Shader shader;
    float time;
} ThreadContext;

typedef struct {
    int width, height;
    const char *output_filename;
    const char *shader_filename;
    int worker_count;
} Config;

static float clamp(float x, float min, float max) {
    return fmaxf(fminf(x, max), min);
}

static cvec3 vec4_to_cvec3(vec4 v) {
    return (cvec3) {
        .r = clamp(v.x * 255, 0, 255),
        .g = clamp(v.y * 255, 0, 255),
        .b = clamp(v.z * 255, 0, 255),
    };
}

static bool load_shader(const char *filename, ShaderHandler *out) {
    out->handle = dlopen(filename, RTLD_LAZY | RTLD_LOCAL);
    if (!out->handle) {
        fprintf(stderr, "[error] failed to open %s: %s\n", filename, dlerror());
        return false;
    }

    /* HACK: use export vtables instead as per
    https://stackoverflow.com/questions/36384195/how-to-correctly-assign-a-pointer-returned-by-dlsym-into-a-variable-of-function */
    *(void **)&out->ptr = dlsym(out->handle, "shader");
    const char *error = dlerror();
    if (error) {
        fprintf(stderr, "[error] failed to load symbol `shader` from `%s`: %s\n", filename, error);
        return false;
    }

    return true;
}

static void unload_shader(ShaderHandler sh) {
    dlclose(sh.handle);
}

static void fb_plot(Framebuffer fb, int x, int y, cvec3 color) {
    assert(fb.data);

    size_t i = (x + y * fb.width) * 3;
    fb.data[i + 0] = color.r;
    fb.data[i + 1] = color.g;
    fb.data[i + 2] = color.b;
}

static void fb_fill(Framebuffer fb, cvec3 color) {
    assert(fb.data);

    for (int i = 0; i < fb.width * fb.height; i++) {
        fb.data[i * 3 + 0] = color.r;
        fb.data[i * 3 + 1] = color.g;
        fb.data[i * 3 + 2] = color.b;
    }
}

static void *worker(void *arg) {
    const ThreadContext ctx = *(ThreadContext *)arg;
    const vec2 iResolution = { ctx.fb.width, ctx.fb.height };

    for (int j = ctx.id; j < ctx.fb.height; j += ctx.thread_count) {
        for (int i = 0; i < ctx.fb.width; i++) {
            const vec2 fragCoord = { i, ctx.fb.height - j };

            const vec4 shaderOut = ctx.shader(iResolution, fragCoord, ctx.time);
            const cvec3 color = vec4_to_cvec3(shaderOut);

            fb_plot(ctx.fb, i, j, color);
        }
    }

    return NULL;
}

static void render_fallback(Framebuffer fb, Shader shader, float time) {
    fprintf(stderr, "[info] the renderer is using only 1 worker.\n");
    ThreadContext ctx = {
        .id = 0,
        .thread_count = 1,
        .fb = fb,
        .shader = shader,
        .time = time,
    };

    worker(&ctx);
}

#if defined(THREAD_SUPPORT)

static void render_with_workers(Framebuffer fb, Shader shader, float time, int worker_count) {
    pthread_t threads[MAX_WORKER_COUNT];
    ThreadContext ctxs[MAX_WORKER_COUNT];

    assert(worker_count <= MAX_WORKER_COUNT);

    fprintf(stderr, "[info] the renderer is using %d workers.\n", worker_count);

    /* run multiple worker threads */
    for (int i = 0; i < worker_count; i++) {
        ThreadContext *ctx = &ctxs[i];
        ctx->id = i;
        ctx->thread_count = worker_count;
        ctx->fb = fb;
        ctx->shader = shader;
        ctx->time = time;
        assert(pthread_create(&threads[i], NULL, worker, ctx) == 0);
    }

    /* wait for all workers to finish */
    for (int i = 0; i < worker_count; i++) {
        assert(pthread_join(threads[i], NULL) == 0);
    }
}

static void render(Framebuffer fb, Shader shader, float time, int worker_count) {
    render_with_workers(fb, shader, time, worker_count);
}

#else

static void render(Framebuffer fb, Shader shader, float time, int worker_count) {
    render_fallback(fb, shader, time);
}

#endif /* THREAD_SUPPORT */

static void write_ppm(const char *filename, int width, int height, const uint8_t *data) {
    if (!filename) {
        fprintf(stderr, "[error] filename passed to write_ppm() is invalid\n");
        return;
    }

    if (!data) {
        fprintf(stderr, "[error] data passed to write_ppm() is invalid\n");
        return;
    }

    FILE *f = fopen(filename, "wb");
    if (!f) {
        fprintf(stderr, "[error] could open file %s: %s\n", filename, strerror(errno));
        return;
    }

    fprintf(f, "P6 %d %d 255\n", width, height);
    fwrite(data, sizeof(cvec3), width * height, f);
    fclose(f);

    fprintf(stderr, "[info] wrote %s\n", filename);
}

static void usage(const char *progname) {
    fprintf(stderr, "usage: %s [FILE]\n", progname);
    fprintf(stderr, "       where [FILE] is a dynamic/shared library.\n");
    fprintf(stderr, "       e.g. %s ./shaders/board.so\n", progname);
}

/* TODO: add an optional flags to set rendering settings
      (`MAX_ITER`, `MAX_DIST`, `MIN_DIST`, `EPSILON`, `SAMPLES_PER_RAY`, `MAX_REFLECTION`) */
int main(int argc, char **argv) {
    const char *progname = shift(argv, argc);

    Config c = {0};
    while (argc > 0) {
        const char *arg1 = shift(argv, argc);
        char c1 = arg1[0];
        if (arg1[0] == '-') {
            char c2 = arg1[1];
            if (c2 == 'w') {
                c.width = atoi(shift(argv, argc));
                assert(c.width >= 0);
            } else if (c2 == 'h') {
                c.height = atoi(shift(argv, argc));
                assert(c.height >= 0);
            } else if (c2 == 'o') {
                c.output_filename = shift(argv, argc);
            } else if (c2 == 'j') {
                c.worker_count = atoi(shift(argv, argc));
                assert(c.worker_count >= 0 && c.worker_count < MAX_WORKER_COUNT);
            }
        } else {
            c.shader_filename = arg1;
        }
    }

    if (!c.shader_filename) {
        usage(progname);
        return 1;
    }

    ShaderHandler sh;
    if (!load_shader(c.shader_filename, &sh)) return 1;
    fprintf(stderr, "[info] using %s as a shader.\n", c.shader_filename);

    if (c.width == 0) {
        c.width = DEFAULT_WIDTH;
        fprintf(stderr, "[info] using default width (%d).\n", c.width);
    }

    if (c.height == 0) {
        c.height = DEFAULT_HEIGHT;
        fprintf(stderr, "[info] using default height (%d).\n", c.height);
    }

    if (!c.output_filename) {
        c.output_filename = DEFAULT_OUTPUT_FILENAME;
        fprintf(stderr, "[info] using output filename (%s).\n", c.output_filename);
    }

    int cores_count = sysconf(_SC_NPROCESSORS_ONLN);
    fprintf(stderr, "[info] %d logical cores are available.\n", cores_count);
    if (c.worker_count == 0) {
        fprintf(stderr, "[info] using default worker count (%d).\n", cores_count);
        c.worker_count = cores_count;
    }

    Framebuffer fb = {
        .width = c.width,
        .height = c.height,
        .data = malloc(c.width * c.height * sizeof(cvec3)),
    };

    /* fill the framebuffer with MAGENTA so multithreading
     * buffer splitting errors become obvious. */
    const cvec3 MAGENTA = {1, 0, 1};
    fb_fill(fb, MAGENTA);

#if !defined(REALTIME_SUPPORT) && !defined(DEBUG)
    render(fb, sh.ptr, 0.0, c.worker_count);
#else
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    clock_t raw_start = clock();
    render(fb, sh.ptr, 0.0, c.worker_count);
    clock_t raw_end = clock();
    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed = (end.tv_sec  - start.tv_sec) +
                     (end.tv_nsec - start.tv_nsec) / 1e9;
    fprintf(stderr, "[debug] it took %.6lf seconds to render the image\n", elapsed);
    fprintf(stderr, "[debug] and %lu cpu time units.\n", raw_end - raw_start);
#endif

    write_ppm(c.output_filename, fb.width, fb.height, fb.data);

    unload_shader(sh);
    free(fb.data);
    return 0;
}

/* TODO:
    - add runtime model loader
    - add video output support
*/
