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

ENG_API Eng::material::~material()
{
#ifdef _DEBUG   
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif
}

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

void ENG_API Eng::material::setEmission(const glm::vec4 &emission) { this->emission = emission; }
void ENG_API Eng::material::setAmbient(const glm::vec4 &ambient) { this->ambient = ambient; }
void ENG_API Eng::material::setDiffuse(const glm::vec4 &diffuse) { this->diffuse = diffuse; }
void ENG_API Eng::material::setSpecular(const glm::vec4 &specular) { this->specular = specular; }
void ENG_API Eng::material::setShininess(float shininess) { this->shininess = shininess; }
void ENG_API Eng::material::setTexture(texture *tex) { this->tex = tex; }

const glm::vec4 ENG_API &Eng::material::getEmission() const { return emission; }
const glm::vec4 ENG_API &Eng::material::getAmbient() const { return ambient; }
const glm::vec4 ENG_API &Eng::material::getDiffuse() const { return diffuse; }
const glm::vec4 ENG_API &Eng::material::getSpecular() const { return specular; }
float ENG_API Eng::material::getShininess() const { return shininess; }
Eng::texture ENG_API *Eng::material::getTexture() const { return tex; }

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

bool ENG_API Eng::material::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return render();
}
