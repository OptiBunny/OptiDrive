"""OptiDrive's own passthrough and NTSC stages for the four DOS Flat modes.

The fixed profiles use one of two horizontal responses, a two-phase carrier,
no field mixing and no luma/chroma crosstalk. See licenses/CRT.md.
"""

from math import floor


# Normalized luminance responses, center out. Calibrated with a gray pedestal
# and a moving unit impulse at the intermediate raster. Clean's non-integral
# sampling is folded onto the texel grid so it only needs 13 pairs of samples.
CLEAN = (
    .445291, .284513, .059156, -.055037, -.023574, .006477, .004127,
    .000741, .001992, .000041, -.000946, -.000175, -.000347, -.000226,
)
DIRTY = (
    .182355, .171617, .141991, .100426, .056086, .027850, -.029475, -.022101,
    -.023400, -.017256, -.008550, -.001125, .003091, .004068, .002995,
    .001368, .000259, .000014, .000371, .000821, .000964, .000702, .000203,
    -.000258, -.000483, -.000442, -.000250, -.000068, 0, -.000053,
    -.000153, -.000210, -.000179,
)


def kernel(weights, scale, color):
    """Fold a triangular chroma filter into the same taps as luminance."""
    chroma = [0.0] * len(weights)
    for i in range(33):
        strength = 1 + 32 / color - i
        if strength <= 0:
            break
        position = i / scale
        left = floor(position)
        part = position - left
        chroma[left] += strength * (1 - part) * (2 if i and left == 0 else 1)
        chroma[left + 1] += strength * part

    def normalized(taps):
        gain = 2 * sum(taps) - taps[0]
        return [v / gain for v in taps]

    return list(zip(normalized(weights), normalized(chroma)))


VERTEX = """#version 450
#pragma stage vertex
layout(location=0) in vec4 corner;
layout(location=1) in vec2 coord;
layout(location=0) out vec2 uv;
void main() {
    gl_Position = corner;
    uv = coord;
}
#pragma stage fragment
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
layout(binding=2) uniform sampler2D Source;
"""

SIGNAL = VERTEX + """
#pragma parameter ntsc_scale "Horizontal scale" 1.0 0.1 3.0 0.1
layout(push_constant) uniform Raster {
    vec4 OriginalSize;
    float ntsc_scale;
    uint FrameCount;
} raster;
"""

ENCODE = SIGNAL + """
void main() {
    vec3 rgb = texture(Source, uv).rgb;
    float y = dot(rgb, vec3(.2989, .5870, .1140));
    vec2 iq = vec2(dot(rgb, vec3(.5959, -.2744, -.3216)),
                   dot(rgb, vec3(.2115, -.5229, .3114)));
    vec2 pixel = uv * raster.OriginalSize.xy * min(raster.ntsc_scale, 1.0);
    float phase = 3.14159265 * (mod(pixel.y, 2.0) + float(raster.FrameCount & 1u))
                + (16.0 * 3.14159265 / 15.0) * pixel.x;
    vec2 carrier = vec2(cos(phase), sin(phase));
    result = vec4(y, 2.0 * iq * carrier * carrier, y);
}
"""


def filter_program():
    tables = ""
    for name, response in (("fast", kernel(CLEAN, 2.5, 4)), ("soft", kernel(DIRTY, .999999, 1.5))):
        values = ",".join(f"vec2({y:.10f},{c:.10f})" for y, c in response)
        tables += f"const vec2 {name}[] = vec2[]({values});\n"
    return SIGNAL + tables + """
void main() {
    vec2 stepX = vec2(raster.OriginalSize.z * .25, 0);
    vec2 mid = uv + .5 * stepX;
    vec4 center = texture(Source, mid);
    bool clean = raster.ntsc_scale > 1.0;
    vec3 yiq = center.rgb * (clean ? fast[0] : soft[0]).xyy;
    int count = clean ? fast.length() : soft.length();
    for (int k = 1; k < count; ++k) {
        vec2 radius = float(k) * stepX;
        vec3 pair = textureLod(Source, mid - radius, 0).rgb
                  + textureLod(Source, mid + radius, 0).rgb;
        vec2 gain = clean ? fast[min(k, fast.length()-1)] : soft[k];
        yiq += gain.xyy * pair;
    }
    vec2 limits = center.aa;
    for (int n = -2; n <= 2; ++n) {
        float value = texture(Source, mid + stepX * float(4*n)).a;
        limits = vec2(min(limits.x, value), max(limits.y, value));
    }
    float y = clamp(yiq.x, 0.0, 1.0);
    result = vec4(mix(y, clamp(y, limits.x, limits.y), .5), yiq.yz, center.a);
}
"""


DECODE = SIGNAL + """
layout(binding=3) uniform sampler2D NPass1;

float blendLight(float x, float y, float amount) {
    vec2 pair = max(vec2(x,y), vec2(0));
    vec2 weights = vec2(1.0 - amount, amount);
    float low = dot(weights, sqrt(pair));
    low *= low;
    float high = sqrt(dot(weights, pair * pair));
    float mean = dot(weights, pair);
    vec2 gaps = abs(vec2(mean) - vec2(low,high)) + .00001;
    float mapped = dot(gaps, vec2(high,low)) / (gaps.x + gaps.y);
    return clamp(x, .8 * min(mapped, 1.0), min(mapped, 1.0));
}

void main() {
    vec2 dx = vec2(raster.OriginalSize.z, 0);
    vec3 yiq = texture(Source, uv).rgb;
    vec3 left = texture(Source, uv - .5 * dx).rgb;
    vec3 right = texture(Source, uv + .5 * dx).rgb;
    vec3 edge = abs(left-right);
    float span = max(max(edge.x, edge.y), max(edge.z, edge.x*(left.x+right.x)));

    // Protect both single-pixel features and alternating patterns.
    vec2 origin = uv + .125 * dx;
    vec2 anchor = (floor(origin * raster.OriginalSize.xy) + .5) * raster.OriginalSize.zw;
    float a = texture(NPass1, anchor - 2*dx).a;
    float b = texture(NPass1, anchor - dx).a;
    float c = texture(NPass1, anchor).a;
    float d = texture(NPass1, anchor + dx).a;
    float e = texture(NPass1, anchor + 2*dx).a;
    float inner = min(abs(b-c), abs(d-c));
    float outer = min(min(abs(a-b), abs(e-d)), min(abs(a-d), abs(e-b)));
    vec2 detail = clamp(40.0 * vec2(inner,min(inner,outer)), 0.0, 1.0);
    float ref = min(texture(NPass1, origin - .0625 * dx).a,
                    texture(NPass1, origin + .0625 * dx).a);
    float bias = clamp(2.0 - 10.0 * abs(yiq.x-ref), 0.0, 1.0) * pow(span, .125);
    float fade = clamp((span - .05 + .03*bias) / (.375 - .345*bias), 0.0, 1.0);
    vec2 amount = mix(vec2(sqrt(sqrt((fade + .1)/1.1))), vec2(fade), detail);
    float luma = blendLight(yiq.x, ref, amount.x);
    vec3 rgb = vec3(luma) + yiq.y * vec3(.956, -.272, -1.106) + yiq.z * vec3(.621, -.6474, 1.7046);
    result = vec4(clamp(rgb, 0.0, 1.0), amount.y);
}
"""


def signal_passes(presets):
    fixed = {"ntsc_phase": 2, "ntsc_fields": 0, "cust_artifacting": 0,
             "cust_fringing": 0, "ntsc_sharp": -10}
    supported = set(fixed) | {"ntsc_scale", "ntsc_cscale"}
    for preset in presets:
        keys = {k for k in preset if k.startswith(("ntsc_", "cust_"))}
        if keys != supported:
            raise ValueError("Unexpected NTSC parameters")
        pair = float(preset["ntsc_scale"]), float(preset["ntsc_cscale"])
        if (pair not in ((2.5, 4), (.999999, 1.5)) or
                any(float(preset[k]) != v for k, v in fixed.items())):
            raise ValueError("Unsupported NTSC parameters")
    return {
        "stock.slang": VERTEX + "void main() { result = vec4(texture(Source, uv).rgb, 1); }\n",
        "ntsc/ntsc-pass1.slang": ENCODE,
        "ntsc/ntsc-pass2.slang": filter_program(),
        "ntsc/ntsc-pass3.slang": DECODE,
    }
