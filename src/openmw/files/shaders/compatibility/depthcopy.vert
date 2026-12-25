#version 120

uniform vec2 scaling; // sin valor inicial: GLSL ES 1.00 no lo permite, lo fija el motor

varying vec2 uv;

#include "lib/core/vertex.h.glsl"

void main()
{
    gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0);
    uv = (gl_Position.xy * 0.5 + 0.5) * (scaling == vec2(0.0) ? vec2(1.0) : scaling);
}
