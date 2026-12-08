/* Distributed under the MIT license.
   Full text could be found in LICENSE file. */

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z; } vec3;
typedef struct { float x, y, z, w; } vec4;

vec4 shader(vec2 iResolution, vec2 fragCoord) {
    if (((int)(fragCoord.x * 0.05) + (int)(fragCoord.y * 0.05)) % 2 == 0) {
        return (vec4) {1.0};
    } else {
        return (vec4) {0.0};
    }
}
