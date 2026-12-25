#version 120

// OpenGL ES 2.0 (PS4) cannot blit depth buffers: store the depth in an RGBA8 texture instead.
// lib/core/fragment.h.glsl unpacks it in sampleOpaqueDepthTex.

varying vec2 uv;

uniform sampler2D sceneDepth;

void main()
{
    float depth = min(texture2D(sceneDepth, uv).r, 0.9999999);
    vec4 bits = fract(depth * vec4(1.0, 255.0, 65025.0, 16581375.0));
    gl_FragColor = bits - bits.yzww * vec4(1.0 / 255.0, 1.0 / 255.0, 1.0 / 255.0, 0.0);
}
