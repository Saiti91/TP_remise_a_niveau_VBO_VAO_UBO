// Classe GLShader du cours, avec quelques corrections :
//  - si le fichier du shader est introuvable, on affiche une erreur au lieu de planter ;
//  - les trois fonctions Load...Shader utilisent la meme fonction LoadShader ;
//  - Destroy() ne detache que les shaders qui existent.
#include "GLShader.h"
#include <GL/glew.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

// Verifie qu'un shader a bien compile. Sinon, affiche le message d'erreur.
static bool ValidateShader(GLuint shader, const char* filename)
{
	GLint compiled = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

	if (!compiled)
	{
		char message[1024];
		glGetShaderInfoLog(shader, 1024, nullptr, message);
		std::cerr << "Erreur de compilation de " << filename << " :" << std::endl << message << std::endl;

		// on supprime le shader object car il est inutilisable
		glDeleteShader(shader);
		return false;
	}
	return true;
}

// Lit un fichier .glsl, cree le shader du type demande et le compile
bool GLShader::LoadShader(uint32_t type, const char* filename, uint32_t& shader)
{
	// 1. Ouvrir le fichier
	std::ifstream file(filename);
	if (!file.is_open())
	{
		std::cerr << "Fichier de shader introuvable : " << filename << std::endl;
		return false;
	}

	// 2. Lire tout le fichier dans une std::string
	std::stringstream content;
	content << file.rdbuf();
	std::string source = content.str();
	const char* text = source.c_str();

	// 3. Creer le shader object, lui donner le texte, le compiler
	shader = glCreateShader(type);
	glShaderSource(shader, 1, &text, nullptr);
	glCompileShader(shader);

	// 4. Verifier la compilation
	if (!ValidateShader(shader, filename))
	{
		shader = 0;
		return false;
	}
	return true;
}

bool GLShader::LoadVertexShader(const char* filename)
{
	return LoadShader(GL_VERTEX_SHADER, filename, m_VertexShader);
}

bool GLShader::LoadGeometryShader(const char* filename)
{
	return LoadShader(GL_GEOMETRY_SHADER, filename, m_GeometryShader);
}

bool GLShader::LoadFragmentShader(const char* filename)
{
	return LoadShader(GL_FRAGMENT_SHADER, filename, m_FragmentShader);
}

// Relie le vertex shader et le fragment shader dans un programme
bool GLShader::Create()
{
	if (m_VertexShader == 0 || m_FragmentShader == 0)
		return false;

	m_Program = glCreateProgram();
	glAttachShader(m_Program, m_VertexShader);
	if (m_GeometryShader != 0)
		glAttachShader(m_Program, m_GeometryShader);
	glAttachShader(m_Program, m_FragmentShader);
	glLinkProgram(m_Program);

	// verification du lien
	GLint linked = 0;
	glGetProgramiv(m_Program, GL_LINK_STATUS, &linked);

	if (!linked)
	{
		char message[1024];
		glGetProgramInfoLog(m_Program, 1024, nullptr, message);
		std::cerr << "Erreur de lien du programme :" << std::endl << message << std::endl;

		glDeleteProgram(m_Program);
		m_Program = 0;
		return false;
	}
	return true;
}

void GLShader::Destroy()
{
	if (m_VertexShader != 0)
	{
		glDetachShader(m_Program, m_VertexShader);
		glDeleteShader(m_VertexShader);
	}
	if (m_GeometryShader != 0)
	{
		glDetachShader(m_Program, m_GeometryShader);
		glDeleteShader(m_GeometryShader);
	}
	if (m_FragmentShader != 0)
	{
		glDetachShader(m_Program, m_FragmentShader);
		glDeleteShader(m_FragmentShader);
	}
	glDeleteProgram(m_Program);

	m_Program = 0;
	m_VertexShader = 0;
	m_GeometryShader = 0;
	m_FragmentShader = 0;
}
