/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

/* DESCRIPTION:
    a checkerboard pattern.
*/

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z, w; } vec4;

const vec4 RED   = {1.0, 0.0, 0.0, 1.0};
const vec4 BLACK = {0.0, 0.0, 0.0, 1.0};

vec4 shader(vec2 iResolution, vec2 fragCoord, float time) {
    /* some cursed math i can't explain */
    int is_even = ((int)(fragCoord.x * 0.05) + (int)(fragCoord.y * 0.05)) % 2 == 0;

    if (is_even) {
        return RED;
    } else {
        return BLACK;
    }
}
