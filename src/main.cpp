// TP remise a niveau : VBO, IBO, VAO et UBO
// Enonce : "Remise a niveau en OpenGL moderne" (M. Bengougam), parties A et B.
//
// Une seule fenetre, cinq scenes. Les touches 1 a 5 changent de scene :
//   1. VBO       : le triangle est stocke dans la carte graphique,
//                  mais on redit a chaque image comment lire ses sommets.
//   2. VBO + IBO : le meme triangle, dessine avec une liste d'indices (exercice B.1).
//   3. VAO       : un VAO par objet. Pour dessiner, il suffit de lier le VAO.
//   4. Uniforms  : dix triangles de positions et de couleurs differentes (exercice A.2).
//   5. UBO       : les matrices de la camera sont rangees dans un buffer
//                  partage par deux programmes de shaders.

#include <GL/glew.h>        // toujours AVANT GLFW
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>     // translate, rotate, scale, perspective, lookAt
#include <glm/gtc/type_ptr.hpp>             // value_ptr

#include "GLShader.h"

#include <cmath>            // sin, cos
#include <cstddef>          // offsetof
#include <cstdint>          // uint16_t
#include <iostream>
#include <string>
#include <vector>

// Dossier des shaders, a cote de l'executable (CMake l'y copie a chaque compilation).
// CLion lance le programme depuis cmake-build-debug, donc ce chemin court suffit.
const std::string SHADER_DIR = "shaders/";

// ===========================================================================
// Les types
// ===========================================================================

// Un sommet : une position 2D (x, y) et une couleur (r, g, b).
// Dans le buffer, les sommets sont ranges les uns apres les autres :
//   [x y r g b] [x y r g b] [x y r g b] ...
// Un sommet fait donc 5 floats = 20 octets.
struct Vertex2D
{
    glm::vec2 position;
    glm::vec3 color;
};

// Numeros des attributs, les memes que layout(location = ...) dans les vertex shaders
const GLuint POSITION = 0;
const GLuint COLOR = 1;

// Numero du "point d'ancrage" qui relie l'UBO de la camera aux shaders (numero au choix)
const GLuint CAMERA_BINDING = 0;

// Un objet a dessiner : ses deux buffers et le VAO qui retient comment les lire
struct Mesh
{
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint IBO = 0;
    int indexCount = 0;
};

// ===========================================================================
// Les variables globales
// ===========================================================================

GLFWwindow* g_Window = nullptr;
int g_Width = 1280;
int g_Height = 720;
int g_Scene = 1;
float g_Time = 0.f;         // temps ecoule en secondes, pour animer

// Les programmes de shaders
GLShader g_VertexColorShader;       // scenes 1 a 3 : couleur lue dans chaque sommet
GLShader g_UniformColorShader;      // scene 4      : couleur donnee par un uniform
GLShader g_UboUniformColorShader;   // scene 5      : couleur uniform + camera dans l'UBO
GLShader g_UboVertexColorShader;    // scene 5      : couleur des sommets + camera dans l'UBO

// Les emplacements des uniforms (demandes une seule fois, dans Initialise)
GLint g_VertexColor_World = -1;
GLint g_UniformColor_World = -1;
GLint g_UniformColor_View = -1;
GLint g_UniformColor_Projection = -1;
GLint g_UniformColor_Color = -1;
GLint g_UboUniformColor_World = -1;
GLint g_UboUniformColor_Color = -1;
GLint g_UboVertexColor_World = -1;

// Scenes 1 et 2 : un VBO et un IBO, sans VAO a eux
GLuint g_TriangleVBO = 0;
GLuint g_TriangleIBO = 0;
GLuint g_EmptyVAO = 0;      // voir Initialise : OpenGL 3.3 "core" refuse de dessiner sans VAO

// Scene 3 (et 5) : trois objets, chacun avec son VAO
Mesh g_Triangle;
Mesh g_Quad;
Mesh g_Grid;

// Scenes 4 et 5 : un deuxieme VAO qui lit le VBO de g_Triangle (position seulement)
GLuint g_TrianglePositionOnlyVAO = 0;

// Scene 5 : la camera et son UBO
glm::mat4 g_ViewMatrix = glm::mat4(1.f);
glm::mat4 g_ProjectionMatrix = glm::mat4(1.f);
GLuint g_CameraUBO = 0;

// ===========================================================================
// La geometrie
// ===========================================================================

// Le triangle : 3 sommets (rouge, vert, bleu)
const std::vector<Vertex2D> kTriangle = {
    { glm::vec2(-0.5f, -0.5f), glm::vec3(1.0f, 0.2f, 0.2f) },
    { glm::vec2( 0.5f, -0.5f), glm::vec3(0.2f, 1.0f, 0.2f) },
    { glm::vec2( 0.0f,  0.5f), glm::vec3(0.2f, 0.4f, 1.0f) },
};
const std::vector<uint16_t> kTriangleIndices = { 0, 1, 2 };

// Le carre : 4 sommets et 6 indices (2 triangles), au lieu de 6 sommets dont 2 en double
//   3 ---- 2
//   |    / |
//   |  /   |
//   0 ---- 1
const std::vector<Vertex2D> kQuad = {
    { glm::vec2(-0.5f, -0.5f), glm::vec3(1.0f, 0.8f, 0.1f) },
    { glm::vec2( 0.5f, -0.5f), glm::vec3(1.0f, 0.5f, 0.1f) },
    { glm::vec2( 0.5f,  0.5f), glm::vec3(0.9f, 0.2f, 0.4f) },
    { glm::vec2(-0.5f,  0.5f), glm::vec3(1.0f, 0.9f, 0.6f) },
};
const std::vector<uint16_t> kQuadIndices = { 0, 1, 2,    0, 2, 3 };

// Les dix couleurs de l'exercice A.2
const glm::vec3 kColors[10] = {
    glm::vec3(1.0f, 0.3f, 0.3f), glm::vec3(1.0f, 0.6f, 0.2f), glm::vec3(1.0f, 0.9f, 0.2f),
    glm::vec3(0.6f, 0.9f, 0.2f), glm::vec3(0.2f, 0.8f, 0.3f), glm::vec3(0.2f, 0.8f, 0.8f),
    glm::vec3(0.2f, 0.6f, 1.0f), glm::vec3(0.3f, 0.3f, 1.0f), glm::vec3(0.6f, 0.3f, 0.9f),
    glm::vec3(0.9f, 0.3f, 0.7f),
};

// Carre decoupe en 5 x 5 cases (exercice complementaire b).
// Il y a 6 x 6 = 36 sommets et 25 cases x 2 triangles x 3 indices = 150 indices.
void BuildGrid(std::vector<Vertex2D>& vertices, std::vector<uint16_t>& indices)
{
    const int cases = 5;            // cases par cote
    const int side = cases + 1;     // sommets par cote

    // Les sommets, ligne par ligne, de bas en haut
    for (int row = 0; row < side; row++)
    {
        for (int col = 0; col < side; col++)
        {
            float u = (float)col / cases;   // de 0 a 1 de gauche a droite
            float v = (float)row / cases;   // de 0 a 1 de bas en haut

            Vertex2D vertex;
            vertex.position = glm::vec2(u - 0.5f, v - 0.5f);           // carre centre sur 0
            vertex.color = glm::vec3(u, 0.35f + 0.5f * v, 1.f - u);    // degrade
            vertices.push_back(vertex);
        }
    }

    // Les indices : 2 triangles par case
    //   c ---- d       a = sommet en bas a gauche de la case
    //   |    / |       b = a + 1 (a droite)
    //   |  /   |       c = a + side (au-dessus)
    //   a ---- b       d = c + 1
    for (int row = 0; row < cases; row++)
    {
        for (int col = 0; col < cases; col++)
        {
            uint16_t a = row * side + col;
            uint16_t b = a + 1;
            uint16_t c = a + side;
            uint16_t d = c + 1;

            indices.push_back(a); indices.push_back(b); indices.push_back(d);   // triangle 1
            indices.push_back(a); indices.push_back(d); indices.push_back(c);   // triangle 2
        }
    }
}

// Cree le VBO, l'IBO et le VAO d'un objet. Appelee une seule fois par objet, dans Initialise.
Mesh CreateMesh(const std::vector<Vertex2D>& vertices, const std::vector<uint16_t>& indices)
{
    Mesh mesh;
    mesh.indexCount = (int)indices.size();

    // 1. On cree le VAO et on le lie : a partir de maintenant, il "enregistre".
    glGenVertexArrays(1, &mesh.VAO);
    glBindVertexArray(mesh.VAO);

    // 2. Le VBO : on copie les sommets dans la carte graphique.
    //    .data() donne l'adresse du premier element du vector.
    glGenBuffers(1, &mesh.VBO);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex2D), vertices.data(), GL_STATIC_DRAW);

    // 3. L'IBO : on copie les indices. Le VAO retient cet IBO.
    glGenBuffers(1, &mesh.IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint16_t), indices.data(), GL_STATIC_DRAW);

    // 4. Comment lire un sommet dans le VBO. Le VAO retient aussi ces reglages.
    //    glVertexAttribPointer(numero, nb de floats, type, normaliser ?,
    //                          taille d'un sommet en octets, position de la donnee dans le sommet)
    //    offsetof(Vertex2D, color) = 8 : la couleur commence 8 octets apres le debut du sommet.
    glEnableVertexAttribArray(POSITION);
    glVertexAttribPointer(POSITION, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, position));
    glEnableVertexAttribArray(COLOR);
    glVertexAttribPointer(COLOR, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, color));

    // 5. On arrete l'enregistrement. TOUJOURS le faire, sinon les appels suivants
    //    modifieraient encore ce VAO.
    glBindVertexArray(0);
    return mesh;
}

void DestroyMesh(Mesh& mesh)
{
    glDeleteVertexArrays(1, &mesh.VAO);
    glDeleteBuffers(1, &mesh.VBO);
    glDeleteBuffers(1, &mesh.IBO);
}

// ===========================================================================
// Petites fonctions utiles
// ===========================================================================

// Charge "nom.vs.glsl" et "nom.fs.glsl" puis cree le programme
bool LoadProgram(GLShader& shader, std::string name)
{
    std::string vsFile = SHADER_DIR + name + ".vs.glsl";
    std::string fsFile = SHADER_DIR + name + ".fs.glsl";

    if (!shader.LoadVertexShader(vsFile.c_str())) return false;
    if (!shader.LoadFragmentShader(fsFile.c_str())) return false;
    if (!shader.Create()) return false;
    return true;
}

// Relie le bloc "Camera" d'un programme au point d'ancrage CAMERA_BINDING
bool ConnectCameraBlock(GLuint program)
{
    GLuint blockIndex = glGetUniformBlockIndex(program, "Camera");
    if (blockIndex == GL_INVALID_INDEX)
    {
        std::cerr << "Le shader n'a pas de bloc Camera" << std::endl;
        return false;
    }
    glUniformBlockBinding(program, blockIndex, CAMERA_BINDING);

    // Verification : le bloc doit faire 2 matrices de 64 octets = 128 octets
    GLint blockSize = 0;
    glGetActiveUniformBlockiv(program, blockIndex, GL_UNIFORM_BLOCK_DATA_SIZE, &blockSize);
    std::cout << "  bloc Camera du programme " << program << " : " << blockSize << " octets" << std::endl;
    return true;
}

// Matrice qui place un objet dans la fenetre (scene 3) : deplacement en x puis mise a l'echelle.
// On divise la largeur par le rapport largeur/hauteur pour que le carre reste carre.
glm::mat4 Place2D(float x, float size)
{
    float ratio = (float)g_Width / (float)g_Height;
    glm::mat4 world = glm::mat4(1.f);                                   // matrice identite
    world = glm::translate(world, glm::vec3(x, 0.f, 0.f));
    world = glm::scale(world, glm::vec3(size / ratio, size, 1.f));
    return world;
}

// Affiche les erreurs OpenGL en attente (0 erreur = rien ne s'affiche)
void CheckGLErrors(const char* where)
{
    GLenum error = glGetError();
    while (error != GL_NO_ERROR)
    {
        std::cerr << "Erreur OpenGL " << error << " dans " << where << " (scene " << g_Scene << ")" << std::endl;
        error = glGetError();
    }
}

void ShowSceneName()
{
    std::string name;
    if (g_Scene == 1) name = "1 - VBO";
    if (g_Scene == 2) name = "2 - VBO + IBO (exercice B.1)";
    if (g_Scene == 3) name = "3 - VAO, un par objet";
    if (g_Scene == 4) name = "4 - Dix triangles, couleur en uniform (exercice A.2)";
    if (g_Scene == 5) name = "5 - UBO de la camera, partage par deux programmes";

    std::string title = "TP VBO / VAO / UBO  -  Scene " + name + "   (touches 1 a 5)";
    glfwSetWindowTitle(g_Window, title.c_str());
    std::cout << "Scene " << name << std::endl;
}

// ===========================================================================
// Initialise : tout ce qui ne se fait qu'une fois
// ===========================================================================

bool Initialise()
{
    std::cout << "OpenGL " << glGetString(GL_VERSION) << std::endl;

    // --- Les shaders ------------------------------------------------------
    if (!LoadProgram(g_VertexColorShader, "couleur_sommet")) return false;
    if (!LoadProgram(g_UniformColorShader, "couleur_uniforme")) return false;
    if (!LoadProgram(g_UboUniformColorShader, "ubo_couleur_uniforme")) return false;
    if (!LoadProgram(g_UboVertexColorShader, "ubo_couleur_sommet")) return false;

    // Les emplacements des uniforms ne changent jamais : on les demande ici, une fois.
    GLuint program = g_VertexColorShader.GetProgram();
    g_VertexColor_World = glGetUniformLocation(program, "u_WorldMatrix");

    program = g_UniformColorShader.GetProgram();
    g_UniformColor_World      = glGetUniformLocation(program, "u_WorldMatrix");
    g_UniformColor_View       = glGetUniformLocation(program, "u_ViewMatrix");
    g_UniformColor_Projection = glGetUniformLocation(program, "u_ProjectionMatrix");
    g_UniformColor_Color      = glGetUniformLocation(program, "u_Color");

    program = g_UboUniformColorShader.GetProgram();
    g_UboUniformColor_World = glGetUniformLocation(program, "u_WorldMatrix");
    g_UboUniformColor_Color = glGetUniformLocation(program, "u_Color");

    program = g_UboVertexColorShader.GetProgram();
    g_UboVertexColor_World = glGetUniformLocation(program, "u_WorldMatrix");

    // --- Scenes 1 et 2 : un VBO et un IBO "seuls" -------------------------
    // En OpenGL 3.3 core, il faut TOUJOURS un VAO lie pour dessiner. Pour montrer
    // un VBO sans VAO dedie, on utilise un VAO vide, et on refait les reglages a chaque image.
    glGenVertexArrays(1, &g_EmptyVAO);

    // Le VBO : glBufferData reserve la memoire dans la carte graphique ET y copie
    // les 3 sommets (3 x 20 = 60 octets). Ensuite, plus besoin de les renvoyer.
    glGenBuffers(1, &g_TriangleVBO);
    glBindBuffer(GL_ARRAY_BUFFER, g_TriangleVBO);
    glBufferData(GL_ARRAY_BUFFER, kTriangle.size() * sizeof(Vertex2D), kTriangle.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // L'IBO (exercice B.1) : meme chose avec le type GL_ELEMENT_ARRAY_BUFFER.
    // (On lie le VAO vide pendant ce temps, car un IBO se range toujours dans un VAO.)
    glBindVertexArray(g_EmptyVAO);
    glGenBuffers(1, &g_TriangleIBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_TriangleIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, kTriangleIndices.size() * sizeof(uint16_t), kTriangleIndices.data(), GL_STATIC_DRAW);
    glBindVertexArray(0);

    // --- Scene 3 : un VAO par objet ---------------------------------------
    g_Triangle = CreateMesh(kTriangle, kTriangleIndices);
    g_Quad = CreateMesh(kQuad, kQuadIndices);

    std::vector<Vertex2D> gridVertices;
    std::vector<uint16_t> gridIndices;
    BuildGrid(gridVertices, gridIndices);
    g_Grid = CreateMesh(gridVertices, gridIndices);
    std::cout << "Carre 5x5 : " << gridVertices.size() << " sommets, " << gridIndices.size() << " indices" << std::endl;

    // --- Scenes 4 et 5 : un deuxieme VAO sur le VBO du triangle -------------
    // Un VAO ne contient pas les sommets, seulement la facon de les lire.
    // Ce VAO lit le meme VBO que g_Triangle, mais seulement la position.
    glGenVertexArrays(1, &g_TrianglePositionOnlyVAO);
    glBindVertexArray(g_TrianglePositionOnlyVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_Triangle.VBO);
    glEnableVertexAttribArray(POSITION);
    glVertexAttribPointer(POSITION, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, position));
    glBindVertexArray(0);

    // --- Scene 5 : l'UBO de la camera ---------------------------------------
    // On reserve la place de 2 matrices (2 x 64 = 128 octets), sans donnees pour l'instant.
    glGenBuffers(1, &g_CameraUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, g_CameraUBO);
    glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), nullptr, GL_STREAM_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    // Liaison 1 : l'UBO est branche sur le point d'ancrage 0
    glBindBufferBase(GL_UNIFORM_BUFFER, CAMERA_BINDING, g_CameraUBO);

    // Liaison 2 : le bloc "Camera" de chaque programme lit le point d'ancrage 0
    std::cout << "UBO Camera :" << std::endl;
    if (!ConnectCameraBlock(g_UboUniformColorShader.GetProgram())) return false;
    if (!ConnectCameraBlock(g_UboVertexColorShader.GetProgram())) return false;

    CheckGLErrors("Initialise");
    return true;
}

// ===========================================================================
// Render : une fonction par scene
// ===========================================================================

// Scene 1 : VBO. Le triangle est deja dans la carte graphique,
// mais on redit a chaque image comment lire ses sommets.
void RenderScene1()
{
    glUseProgram(g_VertexColorShader.GetProgram());
    glm::mat4 identity = glm::mat4(1.f);
    glUniformMatrix4fv(g_VertexColor_World, 1, GL_FALSE, glm::value_ptr(identity));

    glBindVertexArray(g_EmptyVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_TriangleVBO);
    // Le dernier parametre n'est plus une adresse en memoire :
    // c'est une position (en octets) a l'interieur du VBO.
    glVertexAttribPointer(POSITION, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, position));
    glEnableVertexAttribArray(POSITION);
    glVertexAttribPointer(COLOR, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, color));
    glEnableVertexAttribArray(COLOR);

    glDrawArrays(GL_TRIANGLES, 0, 3);       // 3 sommets, lus dans l'ordre

    glBindVertexArray(0);
}

// Scene 2 : VBO + IBO (exercice B.1). Memes reglages, mais on dessine avec les indices.
void RenderScene2()
{
    glUseProgram(g_VertexColorShader.GetProgram());
    glm::mat4 identity = glm::mat4(1.f);
    glUniformMatrix4fv(g_VertexColor_World, 1, GL_FALSE, glm::value_ptr(identity));

    glBindVertexArray(g_EmptyVAO);
    glBindBuffer(GL_ARRAY_BUFFER, g_TriangleVBO);
    glVertexAttribPointer(POSITION, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, position));
    glEnableVertexAttribArray(POSITION);
    glVertexAttribPointer(COLOR, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, color));
    glEnableVertexAttribArray(COLOR);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_TriangleIBO);

    // 3 indices de type uint16_t, donc GL_UNSIGNED_SHORT.
    // Le poly ecrit glDrawElements(GL_TRIANGLES, 3, 0, 0) : 0 n'est pas un type valide.
    glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, nullptr);

    glBindVertexArray(0);
}

// Dessine un objet : le VAO remet en place le VBO, les reglages et l'IBO en un seul appel
void DrawMesh(const Mesh& mesh)
{
    glBindVertexArray(mesh.VAO);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_SHORT, nullptr);
    glBindVertexArray(0);
}

// Scene 3 : VAO. Plus aucun reglage dans le rendu.
void RenderScene3()
{
    glUseProgram(g_VertexColorShader.GetProgram());

    glm::mat4 world = Place2D(-0.6f, 0.9f);     // a gauche
    glUniformMatrix4fv(g_VertexColor_World, 1, GL_FALSE, glm::value_ptr(world));
    DrawMesh(g_Triangle);

    world = Place2D(0.0f, 0.8f);                // au milieu
    glUniformMatrix4fv(g_VertexColor_World, 1, GL_FALSE, glm::value_ptr(world));
    DrawMesh(g_Quad);

    world = Place2D(0.6f, 0.8f);                // a droite
    glUniformMatrix4fv(g_VertexColor_World, 1, GL_FALSE, glm::value_ptr(world));
    DrawMesh(g_Grid);

    // Les aretes du carre 5x5, pour voir les cases. On redessine le MEME VAO
    // avec l'autre programme (couleur unie) et en mode "fil de fer" (GL_LINE).
    // Ce programme ne lit que la position : la couleur des sommets est ignoree.
    glUseProgram(g_UniformColorShader.GetProgram());
    glm::mat4 identity = glm::mat4(1.f);
    glUniformMatrix4fv(g_UniformColor_Projection, 1, GL_FALSE, glm::value_ptr(identity));
    glUniformMatrix4fv(g_UniformColor_View, 1, GL_FALSE, glm::value_ptr(identity));
    glUniformMatrix4fv(g_UniformColor_World, 1, GL_FALSE, glm::value_ptr(world));
    glUniform3f(g_UniformColor_Color, 0.1f, 0.1f, 0.1f);       // gris tres fonce

    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);     // dessiner les aretes au lieu de remplir
    DrawMesh(g_Grid);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);     // revenir au remplissage normal
}

// Calcule les matrices de la camera (scenes 4 et 5)
void UpdateCamera(glm::vec3 eye, glm::vec3 target)
{
    // perspectiveFov attend un angle en RADIANS (le poly passe 45.f directement)
    g_ProjectionMatrix = glm::perspectiveFov(glm::radians(45.f), (float)g_Width, (float)g_Height, 0.1f, 100.f);
    g_ViewMatrix = glm::lookAt(eye, target, glm::vec3(0.f, 1.f, 0.f));
}

// Scene 4 : exercice A.2. Dix triangles, la couleur est un uniform.
void RenderScene4()
{
    glUseProgram(g_UniformColorShader.GetProgram());

    // Camera placee en z = 6, qui regarde le centre
    UpdateCamera(glm::vec3(0.f, 0.f, 6.f), glm::vec3(0.f, 0.f, 0.f));

    // Sans UBO, on envoie les matrices de la camera a CE programme.
    // Un autre programme aurait besoin des memes appels.
    glUniformMatrix4fv(g_UniformColor_Projection, 1, GL_FALSE, glm::value_ptr(g_ProjectionMatrix));
    glUniformMatrix4fv(g_UniformColor_View, 1, GL_FALSE, glm::value_ptr(g_ViewMatrix));

    glBindVertexArray(g_TrianglePositionOnlyVAO);
    for (int i = 0; i < 10; i++)
    {
        // les triangles sont places sur un cercle, tous les 36 degres
        float angle = glm::radians(36.f * i);
        float x = 1.8f * std::cos(angle);
        float y = 1.8f * std::sin(angle);

        glm::mat4 world = glm::mat4(1.f);
        world = glm::translate(world, glm::vec3(x, y, 0.f));
        world = glm::rotate(world, g_Time, glm::vec3(0.f, 0.f, 1.f));    // tourne sur lui-meme
        world = glm::scale(world, glm::vec3(0.6f));

        glUniformMatrix4fv(g_UniformColor_World, 1, GL_FALSE, glm::value_ptr(world));
        glUniform3fv(g_UniformColor_Color, 1, glm::value_ptr(kColors[i]));
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    glBindVertexArray(0);
}

// Scene 5 : UBO. La camera tourne autour de la scene.
void RenderScene5()
{
    // 1. La camera tourne sur un cercle de rayon 7, a 3,5 de hauteur
    float angle = 0.4f * g_Time;
    glm::vec3 eye = glm::vec3(7.f * std::sin(angle), 3.5f, 7.f * std::cos(angle));
    UpdateCamera(eye, glm::vec3(0.f, 0.5f, 0.f));

    // 2. On copie les 2 matrices dans l'UBO, UNE fois pour toute l'image.
    //    Ordre = ordre du bloc Camera dans les shaders : vue, puis projection.
    glBindBuffer(GL_UNIFORM_BUFFER, g_CameraUBO);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), glm::value_ptr(g_ViewMatrix));
    glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(g_ProjectionMatrix));
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    // 3. Premier programme (couleur des sommets) : le sol et le panneau.
    //    Aucune matrice de camera envoyee : le shader la lit dans l'UBO.
    glUseProgram(g_UboVertexColorShader.GetProgram());

    glm::mat4 world = glm::mat4(1.f);
    world = glm::rotate(world, glm::radians(-90.f), glm::vec3(1.f, 0.f, 0.f));  // couche a plat
    world = glm::scale(world, glm::vec3(6.f));
    glUniformMatrix4fv(g_UboVertexColor_World, 1, GL_FALSE, glm::value_ptr(world));
    DrawMesh(g_Grid);

    world = glm::mat4(1.f);
    world = glm::translate(world, glm::vec3(0.f, 1.2f, 0.f));
    world = glm::scale(world, glm::vec3(1.2f));
    glUniformMatrix4fv(g_UboVertexColor_World, 1, GL_FALSE, glm::value_ptr(world));
    DrawMesh(g_Quad);

    // 4. Deuxieme programme (couleur uniforme) : les dix triangles, debout en cercle.
    //    Toujours aucune matrice de camera envoyee : meme UBO.
    glUseProgram(g_UboUniformColorShader.GetProgram());
    glBindVertexArray(g_TrianglePositionOnlyVAO);
    for (int i = 0; i < 10; i++)
    {
        float a = glm::radians(36.f * i);
        float x = 2.4f * std::cos(a);
        float z = 2.4f * std::sin(a);

        world = glm::mat4(1.f);
        world = glm::translate(world, glm::vec3(x, 0.6f, z));
        world = glm::rotate(world, g_Time, glm::vec3(0.f, 1.f, 0.f));    // tourne autour de l'axe vertical
        world = glm::scale(world, glm::vec3(1.1f));

        glUniformMatrix4fv(g_UboUniformColor_World, 1, GL_FALSE, glm::value_ptr(world));
        glUniform3fv(g_UboUniformColor_Color, 1, glm::value_ptr(kColors[i]));
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    glBindVertexArray(0);
}

void Render()
{
    glViewport(0, 0, g_Width, g_Height);
    glClearColor(0.5f, 0.5f, 0.5f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Les scenes 4 et 5 sont en 3D : il faut le test de profondeur
    if (g_Scene >= 4)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);

    if (g_Scene == 1) RenderScene1();
    if (g_Scene == 2) RenderScene2();
    if (g_Scene == 3) RenderScene3();
    if (g_Scene == 4) RenderScene4();
    if (g_Scene == 5) RenderScene5();

    glUseProgram(0);
}

// ===========================================================================
// Terminate : on libere tout ce qui a ete cree
// ===========================================================================

void Terminate()
{
    glDeleteBuffers(1, &g_CameraUBO);
    glDeleteVertexArrays(1, &g_TrianglePositionOnlyVAO);
    DestroyMesh(g_Triangle);
    DestroyMesh(g_Quad);
    DestroyMesh(g_Grid);
    glDeleteBuffers(1, &g_TriangleIBO);
    glDeleteBuffers(1, &g_TriangleVBO);
    glDeleteVertexArrays(1, &g_EmptyVAO);

    g_UboVertexColorShader.Destroy();
    g_UboUniformColorShader.Destroy();
    g_UniformColorShader.Destroy();
    g_VertexColorShader.Destroy();
}

// ===========================================================================
// Clavier, redimensionnement et boucle principale
// ===========================================================================

// Appelee par GLFW quand la taille de la fenetre change (taille en pixels)
void OnResize(GLFWwindow* window, int width, int height)
{
    // fenetre reduite dans la barre des taches : taille 0, on garde l'ancienne
    if (width == 0 || height == 0)
        return;
    g_Width = width;
    g_Height = height;
}

// Appelee par GLFW a chaque touche
void OnKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS)
        return;

    if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    // touches 1 a 5 (rangee du haut ou pave numerique)
    int newScene = 0;
    if (key == GLFW_KEY_1 || key == GLFW_KEY_KP_1) newScene = 1;
    if (key == GLFW_KEY_2 || key == GLFW_KEY_KP_2) newScene = 2;
    if (key == GLFW_KEY_3 || key == GLFW_KEY_KP_3) newScene = 3;
    if (key == GLFW_KEY_4 || key == GLFW_KEY_KP_4) newScene = 4;
    if (key == GLFW_KEY_5 || key == GLFW_KEY_KP_5) newScene = 5;

    if (newScene != 0)
    {
        g_Scene = newScene;
        ShowSceneName();
    }
}

int main()
{
    if (!glfwInit())
        return -1;

    // On demande OpenGL 3.3 "core" (sans les anciennes fonctions)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);     // obligatoire sous macOS
#endif

    g_Window = glfwCreateWindow(g_Width, g_Height, "TP VBO / VAO / UBO", nullptr, nullptr);
    if (!g_Window)
    {
        std::cerr << "Impossible de creer la fenetre OpenGL 3.3" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(g_Window);       // AVANT glewInit

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cerr << "Erreur GLEW" << std::endl;
        return -1;
    }
    glGetError();       // glewInit laisse parfois une erreur sans importance : on l'efface
    glfwSwapInterval(1);                    // synchronisation verticale (60 images par seconde)

    glfwSetFramebufferSizeCallback(g_Window, OnResize);
    glfwSetKeyCallback(g_Window, OnKey);
    glfwGetFramebufferSize(g_Window, &g_Width, &g_Height);

    if (!Initialise())
    {
        Terminate();
        glfwTerminate();
        return -1;
    }
    ShowSceneName();

    while (!glfwWindowShouldClose(g_Window))
    {
        g_Time = (float)glfwGetTime();      // Update : ici, seulement le temps
        Render();
        CheckGLErrors("Render");
        glfwSwapBuffers(g_Window);
        glfwPollEvents();
    }

    Terminate();
    glfwTerminate();
    return 0;
}
