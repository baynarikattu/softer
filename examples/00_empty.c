/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

/* DESCRIPTION:
    the smallest shader possible.
    output is just black screen.
*/

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z, w; } vec4;

const vec4 BLACK = {0.0, 0.0, 0.0, 1.0};

/*
    iResolution.x = width of the screen
    iResoltuion.y = height of the screen

    fragCoord.x = x coordinate of the point
    fragCoord.y = y coordinate of the point

    the point is unique for each shader instance
*/
vec4 shader(vec2 iResolution, vec2 fragCoord, float time) {
    return BLACK;
}
