/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <math.h>

#define UNREACHABLE(...) assert(!"unreachable")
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

vec2 vec2_sub(vec2 a, vec2 b) { return (vec2) { .x = a.x - b.x, .y = a.y - b.y, }; }
vec2 vec2_mulf(vec2 a, float f) { return (vec2) { .x = a.x * f, .y = a.y * f, }; }
vec2 vec2_divf(vec2 a, float f) { return (vec2) { .x = a.x / f, .y = a.y / f, }; }

vec3 vec3_add(vec3 a, vec3 b) { return (vec3) { .x = a.x + b.x, .y = a.y + b.y, .z = a.z + b.z, }; }
vec3 vec3_sub(vec3 a, vec3 b) { return (vec3) { .x = a.x - b.x, .y = a.y - b.y, .z = a.z - b.z, }; }
vec3 vec3_neg(vec3 v) { return (vec3) { .x = -v.x, .y = -v.y, .z = -v.z, }; }
vec3 vec3_mulf(vec3 v, float f) { return (vec3) { .x = v.x * f, .y = v.y * f, .z = v.z * f, }; }
vec3 vec3_divf(vec3 v, float f) { return (vec3) { .x = v.x / f, .y = v.y / f, .z = v.z / f, }; }

float vec3_dot(vec3 a, vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
float vec3_length(vec3 v) { return sqrtf(vec3_dot(v, v)); }
vec3 vec3_norm(vec3 v) { return vec3_divf(v, vec3_length(v)); }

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

vec3 getSkyColor(vec3 rd) {
    const float t = 0.5 * (rd.y + 1.0);
    return mix((vec3) {0.8, 0.9, 1.0}, (vec3) {0.2, 0.4, 0.8}, t);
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
    assert(fabs(vec3_length(n)) - 1.0 < EPSILON);

    vec3 p = randomOnSphere();
    if (vec3_dot(p, n) < 0.0) return vec3_neg(p);
    return p;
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

float sdSphere(vec3 p, float r) {
    return vec3_length(p) - r;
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
        default: UNREACHABLE();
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
