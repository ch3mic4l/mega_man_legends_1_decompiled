#version 450
/* RCAS, from features/fsr1/fsr1.c (AMD copyright and MIT licence there). One texel per window pixel. */
layout(push_constant) uniform Push { ivec4 place; ivec2 window; ivec2 picture; } pc;
layout(set=0, binding=0) uniform sampler2D src;
layout(location=0) out vec4 color;

vec3 read_at(ivec2 at) {
    if (any(lessThan(at,ivec2(0))) || any(greaterThanEqual(at,pc.picture))) return vec3(0);
    return texelFetch(src,at,0).rgb;
}

void main() {
    ivec2 at = ivec2(gl_FragCoord.xy) - pc.place.xy;
    vec3 up = read_at(at-ivec2(0,1)), left = read_at(at-ivec2(1,0)), here = read_at(at);
    vec3 right = read_at(at+ivec2(1,0)), down = read_at(at+ivec2(0,1));
    vec3 lo = min(min(up,left),min(right,down)), hi = max(max(up,left),max(right,down));
    float lobe = -0.1875;
    for (int i=0; i<3; ++i) {
        if (hi[i]>0) lobe = max(lobe,-min(lo[i],here[i])/(4*hi[i]));
        if (lo[i]<1) lobe = max(lobe,(1-max(hi[i],here[i]))/(4*lo[i]-4));
    }
    lobe = min(lobe,0.0)*0.8408964;
    float a = 4*lobe+1;
    float b = uintBitsToFloat(0x7ef19fffu - floatBitsToUint(a));
    vec3 rgb = (lobe*up+lobe*left+lobe*down+lobe*right+here)*(b*(-b*a+2));
    color = vec4(floor(clamp(rgb,0,1)*255+0.5)/255,1);
}
