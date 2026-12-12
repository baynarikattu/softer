/* Distributed under the MIT license.
   The full text is available in the LICENSE file. */

/* DESCRIPTION:
    the famous UV shader that shows values of x and y by pixel color.
*/

typedef struct { float x, y; } vec2;
typedef struct { float x, y, z, w; } vec4;

vec4 shader(vec2 iResolution, vec2 fragCoord, float time) {
    /*
      `x` is in range
      [0.0, WIDTH]  | / WIDTH
      [0.0, 1.0]    | * 2.0
      [0.0, 2.0]    | - 1.0
      [-1.0, 1.0]

      the same logic applies to y
    */
    return (vec4) {
      .x = (fragCoord.x / iResolution.x) * 2.0 - 1.0,
      .y = (fragCoord.y / iResolution.y) * 2.0 - 1.0,
      .z = 0.0,
      .w = 1.0,
    };
}
