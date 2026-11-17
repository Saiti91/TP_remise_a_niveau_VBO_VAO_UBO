#version 330

in vec3 v_Color;                // interpolee entre les sommets du triangle
out vec4 o_FragColor;

void main(void)
{
    o_FragColor = vec4(v_Color, 1.0);
}
