#version 330

// Scene 5 : les matrices vue et projection viennent de l'UBO "Camera",
// partage avec ubo_couleur_sommet.vs.glsl. Seule la matrice monde reste un uniform.
layout(location = 0) in vec2 a_Position;

layout(std140) uniform Camera
{
    mat4 u_ViewMatrix;
    mat4 u_ProjectionMatrix;
};

uniform mat4 u_WorldMatrix;

void main(void)
{
    gl_Position = u_ProjectionMatrix * u_ViewMatrix * u_WorldMatrix * vec4(a_Position, 0.0, 1.0);
}
