/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

#include <math.h>

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z, w; } vec4;

vec4 shader(vec2 iResolution, vec2 fragCoord, float time) {
    float x = (fragCoord.x / iResolution.x) * 2.0 - 1.0;
    float y = (fragCoord.y / iResolution.y) * 2.0 - 1.0;

    /* multiply `x` by aspect so the scale of both coordinates is same */
    x *= iResolution.x / iResolution.y;

    /* tip: sqrtf is slow-ish. you could do it better */
    float dist = sqrtf(x * x + y * y);

    if (dist > 0.5) {
        return (vec4) { 1, 1, 1, 1 };
    } else {
        return (vec4) {};
    }
}
