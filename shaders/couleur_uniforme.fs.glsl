#version 330

uniform vec3 u_Color;           // exercice A.2 : la couleur est passee en uniform
out vec4 o_FragColor;

void main(void)
{
    o_FragColor = vec4(u_Color, 1.0);
}
