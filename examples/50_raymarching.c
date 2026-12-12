/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <math.h>

#define ARRAY_LEN(arr) (sizeof((arr))/sizeof((arr)[0]))

#define MAX_ITER 800
#define MAX_DIST 100
#define MIN_DIST 0.001
#define EPSILON 0.001
#define SAMPLES_PER_RAY 8
#define MAX_REFLECTION 2

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z; } vec3;
typedef struct { float x, y, z, w; } vec4;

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

typedef struct {
    float dist;
    bool hit;
    Material mat;
    vec3 color;
} Hit;

static vec2 vec2_sub(vec2 a, vec2 b) { return (vec2) { a.x - b.x, a.y - b.y }; }
static vec2 vec2_mulf(vec2 a, float f) { return (vec2) { a.x * f, a.y * f }; }
static vec2 vec2_divf(vec2 a, float f) { return (vec2) { a.x / f, a.y / f }; }

static vec3 vec3_add(vec3 a, vec3 b) { return (vec3) { a.x + b.x, a.y + b.y, a.z + b.z }; }
static vec3 vec3_sub(vec3 a, vec3 b) { return (vec3) { a.x - b.x, a.y - b.y, a.z - b.z }; }
static vec3 vec3_neg(vec3 v) { return (vec3) { -v.x, -v.y, -v.z, }; }
static vec3 vec3_mulf(vec3 v, float f) { return (vec3) { v.x * f, v.y * f, v.z * f }; }
static vec3 vec3_divf(vec3 v, float f) { return (vec3) { v.x / f, v.y / f, v.z / f }; }

static float vec3_dot(vec3 a, vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float vec3_length_sqr(vec3 v) { return vec3_dot(v, v); }
static float vec3_length(vec3 v) { return sqrtf(vec3_length_sqr(v)); }
static vec3 vec3_norm(vec3 v) { return vec3_divf(v, vec3_length(v)); }
static vec3 vec3_abs(vec3 v) { return (vec3) { fabsf(v.x), fabsf(v.y), fabsf(v.z) }; }
static vec3 vec3_maxf(vec3 v, float f) { return (vec3) { fmaxf(v.x, f), fmaxf(v.y, f), fmaxf(v.z, f) }; }

vec3 mix(vec3 a, vec3 b, float t) {
    return (vec3) {
        .x = a.x * (1.0 - t) + b.x * t,
        .y = a.y * (1.0 - t) + b.y * t,
        .z = a.z * (1.0 - t) + b.z * t,
    };
}

/* https://asawicki.info/news_1301_reflect_and_refract_functions.html */
vec3 reflect(vec3 i, vec3 n) {
    return vec3_sub(i, vec3_mulf(n, 2.0 * vec3_dot(n, i)));
}

vec3 getSkyColor(vec3 rd) {
    const float t = 0.5 * (rd.y + 1.0);
    return mix((vec3) {0.8, 0.9, 1.0}, (vec3) {0.2, 0.4, 0.8}, t);
}

/* https://mathworld.wolfram.com/SpherePointPicking.html */
/* TODO: `rand()` -> `pseudoRand()` */
vec3 randomOnSphere(void) {
    const float z = 2.0 * rand() / RAND_MAX - 1.0f;
    const float a = 2.0 * M_PI * rand() / RAND_MAX;
    const float r = sqrtf(fmaxf(0.0, 1.0 - z*z));
    return (vec3) { r * cosf(a), r * sinf(a), z };
}

/* https://math.stackexchange.com/questions/4010111/how-to-generate-a-random-vector-guaranteed-to-be-within-the-hemisphere-with-res */
vec3 randomOnHemisphere(vec3 n) {
    assert(fabs(vec3_length(n)) - 1.0 < EPSILON);

    vec3 p = randomOnSphere();
    if (vec3_dot(p, n) < 0.0) return vec3_neg(p);
    return p;
}

/* https://iquilezles.org/articles/distfunctions/ */

float sdSphere(vec3 p, float r) {
    return vec3_length(p) - r;
}

float sdRoundBox(vec3 p, vec3 b, float r) {
    vec3 q = vec3_sub(vec3_abs(p), b);
    return vec3_length(vec3_maxf(q, 0.0)) + fminf(fmaxf(q.x, fmaxf(q.y,q.z)), 0.0) - r;
}

float sdBox(vec3 p, vec3 b) {
    return sdRoundBox(p, b, 0.0);
}

Fetch map(vec3 p) {
    assert(MATERIAL_COUNT == 2 && "update this");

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

/* https://iquilezles.org/articles/normalsSDF/ */
vec3 getNormal(vec3 p) {
    const float e = EPSILON;
    const vec3 k1 = { 1, -1, -1};
    const vec3 k2 = {-1, -1,  1};
    const vec3 k3 = {-1,  1, -1};
    const vec3 k4 = { 1,  1,  1};

    vec3 g = {0, 0, 0};
    g = vec3_add(g, vec3_mulf(k1, map(vec3_add(p, vec3_mulf(k1, e))).dist));
    g = vec3_add(g, vec3_mulf(k2, map(vec3_add(p, vec3_mulf(k2, e))).dist));
    g = vec3_add(g, vec3_mulf(k3, map(vec3_add(p, vec3_mulf(k3, e))).dist));
    g = vec3_add(g, vec3_mulf(k4, map(vec3_add(p, vec3_mulf(k4, e))).dist));
    return vec3_norm(g);
}

vec3 trace(vec3 ro, vec3 rd, int depth) {
    if (depth <= 0) return (vec3) {0.0, 0.0, 0.0};

    const vec3 sky = getSkyColor(rd);

    const Hit h = rayMarch(ro, rd);
    if (!h.hit) return sky;

    const vec3 p = vec3_add(ro, vec3_mulf(rd, h.dist));
    const vec3 n = getNormal(p);
    const vec3 o = vec3_add(p, vec3_mulf(n, 0.01));

    assert(MATERIAL_COUNT == 2 && "update this");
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
        default: assert(!"unreachable");
    }

    return mix(h.color, col, 0.5);
}

vec4 shader(vec2 iResolution, vec2 fragCoord, float time) {
    const vec2 uv = vec2_divf(vec2_sub(vec2_mulf(fragCoord, 2.0), iResolution), iResolution.y);
    const vec3 ro = {0.0, 0.0, -3.0};
    const vec3 rd = vec3_norm((vec3) {uv.x, uv.y, 1.0});

    const vec3 avg = trace(ro, rd, MAX_REFLECTION);
    const vec3 col = avg;

    return (vec4) {col.x, col.y, col.z, 1.0};
}

/* TODO: add sdf for triangle */
/* TODO: make it deterministic (don't use standard rand() function) */
