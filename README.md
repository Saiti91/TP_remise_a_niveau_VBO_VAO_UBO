# TP remise à niveau : VBO, IBO, VAO et UBO

Énoncé : *OpenGL – Remise à niveau en OpenGL moderne* (M. Bengougam), parties A et B.

But du TP : comprendre à quoi servent les quatre sortes de buffers d'OpenGL.

## Le programme

Une seule fenêtre, cinq scènes. On change de scène avec les touches **1 à 5**. Échap quitte.

| Touche | Scène | Ce qu'on voit | Énoncé |
|---|---|---|---|
| `1` | VBO | un triangle | partie B, VBO |
| `2` | VBO + IBO | le même triangle, dessiné avec des indices | exercice B.1 |
| `3` | VAO | un triangle, un carré et un carré découpé en 5×5 cases | partie B, VAO |
| `4` | Uniforms | dix triangles de couleurs différentes | exercice A.2 |
| `5` | UBO | une petite scène 3D, la caméra tourne autour | partie B, UBO |

![Les 5 scènes](docs/scenes.png)

## Lancer le projet dans CLion

1. *File → Open*, puis choisir ce dossier.
2. CLion lit le `CMakeLists.txt`. La première fois, il télécharge GLFW, GLEW et glm. Il faut internet et Git.
3. Lancer `TP_VBO_VAO_UBO`.

À chaque compilation, CMake copie le dossier `shaders/` à côté de l'exécutable, dans `cmake-build-debug/`. CLion lance le programme depuis ce dossier, donc le chemin court `shaders/...` suffit. Pas besoin de régler le *working directory*.

Si tu modifies un shader, relance simplement la compilation : il est recopié.

> Pourquoi pas un chemin complet ? Sous Windows, `std::ifstream` n'ouvre pas un chemin qui contient un accent, comme le « à » de « remise à niveau ». Le programme affichait alors « Fichier de shader introuvable ».

## Les fichiers

| Fichier | Contenu |
|---|---|
| `src/main.cpp` | tout le programme : `Initialise`, `Render`, `Terminate`, une fonction par scène |
| `common/GLShader.cpp` | la classe du cours qui charge et compile les shaders |
| `shaders/couleur_sommet.*` | scènes 1 à 3 : chaque sommet a sa couleur |
| `shaders/couleur_uniforme.*` | scène 4 : une seule couleur, donnée par le C++ |
| `shaders/ubo_*.*` | scène 5 : les mêmes, mais la caméra est lue dans l'UBO |

## Petit lexique

- **Sommet** (*vertex*) : un coin d'un triangle. Ici, un sommet = une position (x, y) + une couleur (r, g, b).
- **Attribut** : une donnée d'un sommet (sa position, sa couleur). Chaque sommet a la sienne.
- **Uniform** : une donnée commune à tout un dessin (une matrice, une couleur). Le C++ l'envoie avec `glUniform...`.
- **Buffer** : un bloc de mémoire **dans la carte graphique**.
- **Lier** (*bind*) : dire à OpenGL « maintenant, je travaille sur cet objet-là ».

## Scène 1 : le VBO (Vertex Buffer Object)

**Le problème.** Dans la partie A du poly, les sommets restent dans la mémoire du PC. Ils sont renvoyés à la carte graphique à chaque image, 60 fois par seconde.

**La solution.** Le VBO est un buffer qui contient les sommets. On le remplit **une seule fois**, au démarrage :

```cpp
glGenBuffers(1, &vbo);                         // créer le buffer
glBindBuffer(GL_ARRAY_BUFFER, vbo);            // le lier
glBufferData(GL_ARRAY_BUFFER, taille, sommets, GL_STATIC_DRAW);   // réserver la place et copier
```

Il faut aussi dire à OpenGL **comment lire** un sommet. C'est le rôle de `glVertexAttribPointer` :

```cpp
glVertexAttribPointer(COLOR, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, color));
//                    numéro  3 floats              taille d'un       où commence la couleur
//                                                  sommet (20 oct.)  dans le sommet (8 oct.)
```

Quand un VBO est lié, le dernier paramètre n'est plus une adresse en mémoire. C'est une **position en octets dans le VBO**.

Dans cette scène, on refait encore ces réglages à chaque image. C'est ce que le VAO va supprimer (scène 3).

> **À savoir.** En OpenGL 3.3 *core*, il faut toujours un VAO lié pour dessiner. Pour cette raison, le code de la partie A du poly ne marche pas tel quel. Les scènes 1 et 2 lient donc un VAO vide (`g_EmptyVAO`).

## Scène 2 : l'IBO (Index Buffer Object), exercice B.1

L'IBO contient des **indices** : des numéros de sommets. Ils disent quels sommets forment chaque triangle.

On le crée comme un VBO, avec le type `GL_ELEMENT_ARRAY_BUFFER`. Pour dessiner, `glDrawArrays` devient `glDrawElements` :

```cpp
glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, nullptr);
//                           3 indices, de type uint16_t (= GL_UNSIGNED_SHORT)
```

**Pourquoi c'est utile.** Un sommet est souvent partagé par plusieurs triangles. Avec des indices, on ne le stocke qu'une fois :

- le carré : 4 sommets au lieu de 6 ;
- le carré 5×5 : 36 sommets au lieu de 150.

## Scène 3 : le VAO (Vertex Array Object)

Le VAO **ne contient pas de sommets**. Il **retient des réglages** :

- quel VBO lire ;
- comment lire chaque attribut (les `glVertexAttribPointer`) ;
- quels attributs sont activés ;
- quel IBO utiliser.

On fait les réglages une seule fois, dans `CreateMesh`. Ensuite, dessiner un objet tient en deux lignes :

```cpp
glBindVertexArray(mesh.VAO);
glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_SHORT, nullptr);
```

**Deux pièges** (évités dans `CreateMesh`) :

1. Toujours finir par `glBindVertexArray(0)`. Sinon, les réglages suivants modifient encore ce VAO.
2. Ne pas délier l'IBO tant que le VAO est lié. Sinon, le VAO retient « pas d'IBO ».

**Bonus.** Comme le VAO n'est qu'une liste de réglages, deux VAO peuvent lire **le même VBO**. `g_TrianglePositionOnlyVAO` lit le VBO du triangle, mais seulement la position.

## Scène 4 : dix triangles, exercice A.2

On n'a qu'**un seul** triangle en mémoire. On le dessine dix fois. Avant chaque dessin, on change deux uniforms :

- `u_WorldMatrix` : où placer le triangle ;
- `u_Color` : sa couleur.

On demande l'emplacement des uniforms (`glGetUniformLocation`) une seule fois, dans `Initialise`.

**La limite.** Les matrices de la caméra sont envoyées à **ce programme-là**. Un deuxième programme devrait recevoir les mêmes matrices, avec ses propres appels. L'UBO règle ce problème.

## Scène 5 : l'UBO (Uniform Buffer Object)

L'UBO est un buffer qui contient des **uniforms partagés**. Ici, il contient les deux matrices de la caméra (vue et projection).

Dans les shaders, les deux matrices sont regroupées dans un **bloc** :

```glsl
layout(std140) uniform Camera
{
    mat4 u_ViewMatrix;
    mat4 u_ProjectionMatrix;
};
```

Pour relier le buffer au bloc, on passe par un **point d'ancrage**. C'est un simple numéro, ici 0. On peut le voir comme une prise : l'UBO se branche sur la prise 0, et chaque shader lit la prise 0.

```cpp
glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);              // l'UBO sur la prise 0
blockIndex = glGetUniformBlockIndex(programme, "Camera");
glUniformBlockBinding(programme, blockIndex, 0);           // le bloc Camera lit la prise 0
```

Ensuite, à chaque image, on copie la caméra **une seule fois** dans l'UBO avec `glBufferSubData`. Les deux programmes de la scène la lisent. Aucune matrice de caméra n'est envoyée avec `glUniform...`.

Au démarrage, la console affiche la taille du bloc : 128 octets. C'est bien 2 matrices de 64 octets.

## Ce que j'ai corrigé par rapport au poly

| Dans le poly | Le problème | Dans ce projet |
|---|---|---|
| `glGetUniformLocation(…, "u_PerspectiveMatrix")` | le shader appelle la matrice `u_ProjectionMatrix` : le nom ne correspond pas | le même nom des deux côtés |
| `perspectiveFov(45.f, …)` | glm attend un angle en **radians**, pas en degrés | `glm::radians(45.f)` |
| VBO : `glBufferData(…, sizeof(float) * 3, …)` | copie 12 octets, alors que le triangle en fait 24 | la taille complète des sommets |
| VAO : `glDrawElements(GL_TRIANGLES, 3, 0, 0)` | `0` n'est pas un type d'indice | `GL_UNSIGNED_SHORT` |
| UBO : `uniform mat4 u_worldMatrix` | `w` minuscule, alors que le C++ cherche `u_WorldMatrix` | `u_WorldMatrix` |

La classe `GLShader` fournie plantait si un fichier de shader était introuvable. Elle affiche maintenant un message d'erreur.

## Questions de cours

**Quelle différence entre VBO, IBO et VAO ?**
Le VBO contient les sommets. L'IBO contient les indices. Le VAO ne contient pas de données : il retient quels buffers utiliser et comment les lire.

**Pourquoi utiliser un VBO ?**
Pour envoyer les sommets à la carte graphique une seule fois, au lieu de les renvoyer à chaque image.

**Pourquoi utiliser un IBO ?**
Pour ne pas répéter les sommets partagés par plusieurs triangles.

**Que veut dire le dernier paramètre de `glVertexAttribPointer` quand un VBO est lié ?**
Une position en octets dans le VBO, pas une adresse en mémoire.

**Pourquoi faire `glBindVertexArray(0)` après les réglages ?**
Sinon, les réglages suivants modifient encore ce VAO.

**`glBufferData` ou `glBufferSubData` ?**
`glBufferData` réserve la place (et peut copier des données). `glBufferSubData` remplace une partie d'un buffer déjà réservé.

**`GL_STATIC_DRAW`, `GL_DYNAMIC_DRAW`, `GL_STREAM_DRAW` ?**
Ce sont des indications pour le pilote :

- `GL_STATIC_DRAW` : rempli une seule fois (les sommets d'un objet) ;
- `GL_DYNAMIC_DRAW` : modifié souvent ;
- `GL_STREAM_DRAW` : modifié à chaque image (la caméra).

**À quoi sert un UBO ?**
À partager des uniforms entre plusieurs programmes. On met à jour la caméra une fois par image, au lieu d'une fois par programme.
