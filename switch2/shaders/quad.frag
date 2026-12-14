#version 450
// SPDX-License-Identifier: ISC
// Copyright 2026 nx-hbmenu Switch 2 port contributors
// Texel times vertex colour; blending is fixed function.

layout(set = 0, binding = 0) uniform sampler2D image;

layout(location = 0) in vec2 v_texcoord;
layout(location = 1) in vec4 v_color;
layout(location = 2) flat in vec4 v_shape;
layout(location = 3) in vec2 v_screen;

layout(location = 0) out vec4 out_color;

void main() {
    if (v_shape.w < 0.5) {
        out_color = texture(image, v_texcoord) * v_color;
        return;
    }
    vec2 half_size = v_shape.xy * 0.5;
    float radius = clamp(v_shape.z, 1.0, min(half_size.x, half_size.y));
    vec2 p = (v_texcoord - 0.5) * v_shape.xy;
    vec2 q = abs(p) - half_size + radius;
    vec2 corner = max(q, vec2(0.0));
    float sdf = length(corner) + min(max(q.x, q.y), 0.0) - radius;
    float aa = max(fwidth(sdf) * 0.65, 0.07);
    float cover = 1.0 - smoothstep(-aa, aa, sdf);
    if (v_shape.w < 1.5) {
        out_color = vec4(v_color.rgb, v_color.a * cover);
        return;
    }
    if (v_shape.w > 3.5) {
        vec4 icon = texture(image, clamp(v_texcoord, 0.0, 1.0));
        out_color = vec4(icon.rgb, icon.a * cover);
        return;
    }
    vec2 normal = dot(corner,corner)>0.001 ? normalize(corner)*sign(p)
                      : abs(q.x-q.y)<0.001 ? vec2(0.0)
                      : q.x>q.y ? vec2(sign(p.x),0.0) : vec2(0.0,sign(p.y));
    float depth = max(-sdf, 0.0);
    float lens = 1.0 - smoothstep(0.0, 20.0, depth);
    vec2 unit = 1.0 / vec2(1280.0,720.0);
    vec2 shifted = v_screen - normal * (5.0 + 26.0*lens*lens) * unit;
    vec3 core = texture(image, shifted).rgb;
    // The blurred body and brighter, refracting bevel sample the actual
    // palette backdrop. Content (text and app icons) is drawn untouched.
    vec3 frost = (texture(image, shifted + vec2(7.0,-5.0)*unit).rgb +
                  texture(image, shifted + vec2(-7.0,5.0)*unit).rgb) * 0.5;
    vec3 glass = mix(core, frost, 0.40);
    glass = mix(glass, v_color.rgb, v_color.a);
    float rim = (1.0 - smoothstep(0.45, 1.7, depth));
    float top_light = 0.5 + 0.5*max(-normal.y, 0.0);
    float shine = max(0.0,1.0-v_texcoord.y*4.1) * 0.09;
    vec3 edge = mix(v_color.rgb, vec3(0.91,0.96,1.0), 0.62);
    float focus = v_shape.w > 2.5 ? 1.0 : 0.46;
    glass += edge * (lens*0.14*top_light + shine);
    glass = mix(glass, edge, rim*top_light*focus);
    out_color = vec4(clamp(glass, 0.0, 1.0), cover);
}
