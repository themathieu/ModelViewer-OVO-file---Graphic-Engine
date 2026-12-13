/**
 * @file		material.cpp
 * @brief	Surface material properties implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "material.h"
#include <glm/gtc/type_ptr.hpp>
#ifndef FREEGLUT_STATIC
   #define FREEGLUT_STATIC
#endif
#include <GL/freeglut.h>
#include <iostream>
#include <source_location>

/**
 * Creates a material with the OpenGL default colors (ambient 0.2, diffuse 0.8, no specular, no emission).
 * @param name name of the material
 */
ENG_API Eng::material::material(const std::string &name)
   : object(name),
     emission{ 0.0f, 0.0f, 0.0f, 1.0f },
     ambient{ 0.2f, 0.2f, 0.2f, 1.0f },
     diffuse{ 0.8f, 0.8f, 0.8f, 1.0f },
     specular{ 0.0f, 0.0f, 0.0f, 1.0f },
     shininess{ 0.0f },
     tex{ nullptr }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

/**
 * Destructor (the texture is not owned, so it is not deleted).
 */
ENG_API Eng::material::~material()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif
}

/**
 * Move constructor: the texture pointer is transferred to the new material.
 * @param other material to move from
 */
ENG_API Eng::material::material(material &&other) noexcept
   : object(std::move(other)),
     emission{ other.emission },
     ambient{ other.ambient },
     diffuse{ other.diffuse },
     specular{ other.specular },
     shininess{ other.shininess },
     tex{ other.tex }
{
   other.tex = nullptr;
}

/**
 * Move assignment: the texture pointer is transferred to this material.
 * @param other material to move from
 * @return reference to this material
 */
Eng::material ENG_API &Eng::material::operator=(material &&other) noexcept
{
   if (this != &other)
   {
      object::operator=(std::move(other));
      emission = other.emission;
      ambient = other.ambient;
      diffuse = other.diffuse;
      specular = other.specular;
      shininess = other.shininess;
      tex = other.tex;

      other.tex = nullptr;
   }
   return *this;
}

/**
 * Sets the emitted color.
 * @param emission emitted color (RGBA)
 */
void ENG_API Eng::material::setEmission(const glm::vec4 &emission) { this->emission = emission; }

/**
 * Sets the ambient reflectance.
 * @param ambient ambient reflectance (RGBA)
 */
void ENG_API Eng::material::setAmbient(const glm::vec4 &ambient) { this->ambient = ambient; }

/**
 * Sets the diffuse reflectance.
 * @param diffuse diffuse reflectance (RGBA)
 */
void ENG_API Eng::material::setDiffuse(const glm::vec4 &diffuse) { this->diffuse = diffuse; }

/**
 * Sets the specular reflectance.
 * @param specular specular reflectance (RGBA)
 */
void ENG_API Eng::material::setSpecular(const glm::vec4 &specular) { this->specular = specular; }

/**
 * Sets the specular exponent: higher values give smaller, sharper highlights.
 * @param shininess specular exponent (0 to 128)
 */
void ENG_API Eng::material::setShininess(float shininess) { this->shininess = shininess; }

/**
 * Sets the texture applied to the surface; the texture is not owned.
 * @param tex texture to apply, or nullptr for none
 */
void ENG_API Eng::material::setTexture(texture *tex) { this->tex = tex; }

/**
 * Gets the emitted color.
 * @return emitted color (RGBA)
 */
const glm::vec4 ENG_API &Eng::material::getEmission() const { return emission; }

/**
 * Gets the ambient reflectance.
 * @return ambient reflectance (RGBA)
 */
const glm::vec4 ENG_API &Eng::material::getAmbient() const { return ambient; }

/**
 * Gets the diffuse reflectance.
 * @return diffuse reflectance (RGBA)
 */
const glm::vec4 ENG_API &Eng::material::getDiffuse() const { return diffuse; }

/**
 * Gets the specular reflectance.
 * @return specular reflectance (RGBA)
 */
const glm::vec4 ENG_API &Eng::material::getSpecular() const { return specular; }

/**
 * Gets the specular exponent.
 * @return specular exponent (0 to 128)
 */
float ENG_API Eng::material::getShininess() const { return shininess; }

/**
 * Gets the texture applied to the surface.
 * @return texture, or nullptr if there is none
 */
Eng::texture ENG_API *Eng::material::getTexture() const { return tex; }

/**
 * Sets the material properties for the following triangles and binds its texture
 * (or disables texturing if the material has no texture).
 * @return always true
 */
bool ENG_API Eng::material::render()
{
   glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glm::value_ptr(emission));
   glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, glm::value_ptr(ambient));
   glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, glm::value_ptr(diffuse));
   glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, glm::value_ptr(specular));
   glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

   if (tex)
      tex->render();
   else
      texture::unbind();

   return true;
}

/**
 * Same as render(): the matrices are not used by a material.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix
 * @return always true
 */
bool ENG_API Eng::material::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return render();
}
