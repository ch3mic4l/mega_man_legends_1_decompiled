#version 450
/* FSR 2.3 or 3.1's picture in the window, and the game's text over it as the presenter draws it without FSR: sharp, the
 * nearest pixel (src/pc/gpu/vk/present.c, "FSR 2.3 and 3.1"). The text's equation is rcas.frag's. */
layout(push_constant) uniform Push { ivec4 place; ivec2 window; ivec2 picture; int text; } pc;
layout(set=0, binding=0) uniform sampler2D src;
layout(set=1, binding=0) uniform sampler2D ink;
layout(set=2, binding=0) uniform sampler2D world;
layout(set=3, binding=0) uniform sampler2D finished;
layout(location=0) out vec4 color;

void main() {
    ivec2 at = ivec2(gl_FragCoord.xy) - pc.place.xy;

    /* one to one, but while the window is being resized */
    if (pc.picture == pc.place.zw) color = vec4(texelFetch(src, at, 0).rgb, 1.0);
    else color = vec4(textureLod(src, (vec2(at) + 0.5) / vec2(pc.place.zw), 0.0).rgb, 1.0);
    if (pc.text != 0) {
        ivec2 point = ((2 * at + 1) * textureSize(ink, 0)) / (2 * pc.place.zw);
        vec4 layer = texelFetch(ink, point, 0);
        vec3 c = (round(layer.rgb * 255.0) - 128.0) * 0.25;
        float k = 1.0 - layer.a;
        vec3 last = texelFetch(finished, point, 0).rgb;

        if (k == 0.0) {
            color.rgb = last;
        } else {
            vec3 old = round(texelFetch(world, point, 0).rgb * 31.0);
            vec3 predicted = clamp(k * old + c, 0.0, 31.0);
            bvec3 clipped = greaterThan(abs(predicted - round(last * 31.0)), vec3(0.5));
            color.rgb = mix(clamp(k * color.rgb + c / 31.0, 0.0, 1.0), last, clipped);
        }
    }
}
