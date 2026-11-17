#version 330

// Scene 4 (exercice A.2) : les matrices sont des uniforms classiques,
// envoyees une par une avec glUniformMatrix4fv.
layout(location = 0) in vec2 a_Position;

uniform mat4 u_WorldMatrix;
uniform mat4 u_ViewMatrix;
uniform mat4 u_ProjectionMatrix;   // le poly ecrit "u_PerspectiveMatrix" cote C++ : il faut le meme nom ici et la-bas

void main(void)
{
    gl_Position = u_ProjectionMatrix * u_ViewMatrix * u_WorldMatrix * vec4(a_Position, 0.0, 1.0);
}
