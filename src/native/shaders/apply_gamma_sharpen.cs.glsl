#version 450
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The swap's last pass with picture settings: contrast-adaptive sharpening (the no-scaling form of
// AMD FidelityFX CAS: a cross of five texels, sharpened more where the local contrast is low, so
// edges do not ring) and saturation, then the game's 256-entry gamma ramp, exactly as the SDK's
// apply_gamma_table compute shader does it (same bindings, the ramp's 10-bit values read as
// .b .g .r of the texel for red, green, blue).
//
// Rebuild apply_gamma_sharpen_cs.h after editing:
//   glslangValidator -S comp -V --target-env vulkan1.1
//     --vn kApplyGammaSharpenCs -o apply_gamma_sharpen_cs.h apply_gamma_sharpen.cs.glsl
#extension GL_EXT_samplerless_texture_functions : require
layout(local_size_x = 16, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform textureBuffer ramp;
layout(set = 1, binding = 0) uniform texture2D source;
layout(set = 2, binding = 0, rgb10_a2) uniform writeonly image2D dest;
layout(push_constant) uniform Params {
  uvec2 size;
  float sharpness;   // 0 = none, 1 = the most CAS gives
  float saturation;  // 1 = as the game outputs it
};

vec3 Load(ivec2 p) {
  return texelFetch(source, clamp(p, ivec2(0), ivec2(size) - 1), 0).rgb;
}

void main() {
  uvec2 p = gl_GlobalInvocationID.xy;
  if (p.x >= size.x || p.y >= size.y) {
    return;
  }
  ivec2 c = ivec2(p);
  vec3 e = Load(c);
  vec3 color = e;
  if (sharpness > 0.0) {
    vec3 b = Load(c + ivec2(0, -1));
    vec3 d = Load(c + ivec2(-1, 0));
    vec3 f = Load(c + ivec2(1, 0));
    vec3 h = Load(c + ivec2(0, 1));
    vec3 mn = min(min(min(d, e), min(f, b)), h);
    vec3 mx = max(max(max(d, e), max(f, b)), h);
    vec3 amp = clamp(min(mn, 1.0 - mx) / max(mx, vec3(1.0 / 1024.0)), 0.0, 1.0);
    amp = sqrt(amp);
    float peak = -1.0 / mix(8.0, 5.0, clamp(sharpness, 0.0, 1.0));
    vec3 w = amp * peak;
    color = clamp(((b + d + f + h) * w + e) / (1.0 + 4.0 * w), 0.0, 1.0);
  }
  if (saturation != 1.0) {
    float luma = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = clamp(mix(vec3(luma), color, saturation), 0.0, 1.0);
  }
  uvec3 index = uvec3(color * 255.0 + 0.5);
  imageStore(dest, c,
             vec4(texelFetch(ramp, int(index.r)).b, texelFetch(ramp, int(index.g)).g,
                  texelFetch(ramp, int(index.b)).r, 1.0));
}
