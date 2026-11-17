#version 330

// Scenes 1 a 3 : sommets 2D en coordonnees normalisees (NDC).
// Les deux attributs sont lus dans le meme VBO (donnees entrelacees).
layout(location = 0) in vec2 a_Position;
layout(location = 1) in vec3 a_Color;

uniform mat4 u_WorldMatrix;     // place l'objet dans l'ecran (identite en scenes 1 et 2)

out vec3 v_Color;

void main(void)
{
    v_Color = a_Color;
    gl_Position = u_WorldMatrix * vec4(a_Position, 0.0, 1.0);
}
