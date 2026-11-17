#version 330

// Scene 5 : meme bloc "Camera" que ubo_couleur_uniforme.vs.glsl.
// Le meme UBO alimente les deux programmes.
layout(location = 0) in vec2 a_Position;
layout(location = 1) in vec3 a_Color;

layout(std140) uniform Camera
{
    mat4 u_ViewMatrix;
    mat4 u_ProjectionMatrix;
};

uniform mat4 u_WorldMatrix;

out vec3 v_Color;

void main(void)
{
    v_Color = a_Color;
    gl_Position = u_ProjectionMatrix * u_ViewMatrix * u_WorldMatrix * vec4(a_Position, 0.0, 1.0);
}
