#version 450
/* EASU, from our vector port in features/fsr1/fsr1.c (AMD copyright and MIT licence there).
 * The input is the scaled display area, clamped at its edges. Keep full precision until RCAS. */
layout(push_constant) uniform Push { ivec4 place; ivec2 window; ivec2 picture; } pc;
layout(set=0, binding=0) uniform sampler2D src;
layout(location=0) out vec4 color;

float reciprocal(float x) {
    return uintBitsToFloat(0x7ef07ebbu - floatBitsToUint(x));
}

float edge(float a, float b, float c) {
    float v = min(1.0, abs(c-a) * reciprocal(max(abs(b-a), abs(c-b))));
    return v*v;
}

vec3 direction(float up, float left, float here, float right, float down) {
    return vec3(right-left, down-up, edge(left,here,right) + edge(up,here,down));
}

// b c / e f g h / i j k l / n o
const ivec2 offset[12] = ivec2[](ivec2(0,-1), ivec2(1,-1), ivec2(-1,0), ivec2(0,0), ivec2(1,0), ivec2(2,0),
                                ivec2(-1,1), ivec2(0,1), ivec2(1,1), ivec2(2,1), ivec2(0,2), ivec2(1,2));
const int order[12] = int[](0,1,6,7,3,2,8,9,5,4,11,10);

void main() {
    vec2 inv = 1.0 / vec2(pc.window);
    precise vec2 pos = floor(gl_FragCoord.xy) * (vec2(pc.picture)*inv) + (0.5*vec2(pc.picture)*inv - 0.5);
    vec2 p = fract(pos);
    vec3 c[12];
    float y[12];
    for (int i=0; i<12; ++i) {
        ivec2 at = clamp(ivec2(floor(pos))+offset[i], ivec2(0), pc.picture-1);
        c[i] = texelFetch(src, at, 0).rgb;
        y[i] = c[i].b*0.5 + (c[i].r*0.5 + c[i].g);
    }
    vec3 d = (1-p.x)*(1-p.y)*direction(y[0],y[2],y[3],y[4],y[7])
           + p.x*(1-p.y)*direction(y[1],y[3],y[4],y[5],y[8])
           + (1-p.x)*p.y*direction(y[3],y[6],y[7],y[8],y[10])
           + p.x*p.y*direction(y[4],y[7],y[8],y[9],y[11]);
    float r = dot(d.xy,d.xy);
    vec2 axis = r < 1.0/32768.0 ? vec2(1,d.y) : d.xy*uintBitsToFloat(0x5f347d74u - (floatBitsToUint(r)>>1));
    float len = (d.z*0.5)*(d.z*0.5);
    float stretch = dot(axis,axis) * reciprocal(max(abs(axis.x),abs(axis.y)));
    vec2 shape = vec2(1+(stretch-1)*len, 1-0.5*len);
    float lobe = 0.5 - 0.29*len;
    vec4 sum = vec4(0);
    for (int j=0; j<12; ++j) {
        int i = order[j];
        vec2 delta = vec2(offset[i])-p;
        vec2 v = vec2(dot(delta,axis),dot(delta,vec2(-axis.y,axis.x))) * shape;
        float dist = min(dot(v,v), reciprocal(lobe));
        float base = 0.4*dist-1;
        float win = lobe*dist-1;
        sum += vec4(c[i],1) * ((1.5625*(base*base)-0.5625)*(win*win));
    }
    vec3 lo = min(min(c[3],c[4]),min(c[7],c[8]));
    vec3 hi = max(max(c[3],c[4]),max(c[7],c[8]));
    color = vec4(clamp(sum.rgb/sum.w,lo,hi),1);
}
