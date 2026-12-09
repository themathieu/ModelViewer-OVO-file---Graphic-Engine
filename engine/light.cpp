/**
 * @file		light.cpp
 * @brief	Light classes implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "light.h"
#include <glm/gtc/type_ptr.hpp>
#ifndef FREEGLUT_STATIC
   #define FREEGLUT_STATIC
#endif
#include <GL/freeglut.h>
#include <iostream>
#include <source_location>

ENG_API Eng::light::light(const std::string &name, int lightNumber)
   : node(name),
     ambient{ 0.0f, 0.0f, 0.0f, 1.0f },
     diffuse{ 1.0f, 1.0f, 1.0f, 1.0f },
     specular{ 1.0f, 1.0f, 1.0f, 1.0f },
     lightNumber{ lightNumber },
     enabled{ true }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ", light " << lightNumber << ") invoked" << std::endl;
#endif
}

ENG_API Eng::light::~light()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif
}

void ENG_API Eng::light::setAmbient(const glm::vec4 &ambient) { this->ambient = ambient; }
void ENG_API Eng::light::setDiffuse(const glm::vec4 &diffuse) { this->diffuse = diffuse; }
void ENG_API Eng::light::setSpecular(const glm::vec4 &specular) { this->specular = specular; }
void ENG_API Eng::light::setLightNumber(int number) { this->lightNumber = number; }
void ENG_API Eng::light::setEnabled(bool enabled) { this->enabled = enabled; }

const glm::vec4 ENG_API &Eng::light::getAmbient() const { return ambient; }
const glm::vec4 ENG_API &Eng::light::getDiffuse() const { return diffuse; }
const glm::vec4 ENG_API &Eng::light::getSpecular() const { return specular; }
int ENG_API Eng::light::getLightNumber() const { return lightNumber; }
bool ENG_API Eng::light::isEnabled() const { return enabled; }

void ENG_API Eng::light::setupLight(const glm::mat4 &parentMatrix)
{
   if (lightNumber < 0 || lightNumber >= MAX_LIGHTS)
      return;

   GLenum glLightId = GL_LIGHT0 + lightNumber;

   if (!enabled)
   {
      glDisable(glLightId);
      return;
   }

   glEnable(glLightId);
   glLightfv(glLightId, GL_AMBIENT, glm::value_ptr(ambient));
   glLightfv(glLightId, GL_DIFFUSE, glm::value_ptr(diffuse));
   glLightfv(glLightId, GL_SPECULAR, glm::value_ptr(specular));

   // restore the default cone and attenuation
   glLightf(glLightId, GL_SPOT_CUTOFF, 180.0f);
   glLightf(glLightId, GL_CONSTANT_ATTENUATION, 1.0f);
   glLightf(glLightId, GL_LINEAR_ATTENUATION, 0.0f);
   glLightf(glLightId, GL_QUADRATIC_ATTENUATION, 0.0f);
}

bool ENG_API Eng::light::render(const glm::mat4 &C, const glm::mat4 &M)
{
   setupLight(C * M);
   return true;
}

ENG_API Eng::directional_light::directional_light(const std::string &name, int lightNumber)
   : light(name, lightNumber), direction{ 0.0f, -1.0f, 0.0f }
{
}

void ENG_API Eng::directional_light::setDirection(const glm::vec3 &direction) { this->direction = direction; }
const glm::vec3 ENG_API &Eng::directional_light::getDirection() const { return direction; }

void ENG_API Eng::directional_light::setupLight(const glm::mat4 &parentMatrix)
{
   light::setupLight(parentMatrix);

   if (!enabled || lightNumber < 0 || lightNumber >= MAX_LIGHTS)
      return;

   GLenum glLightId = GL_LIGHT0 + lightNumber;

   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glLoadMatrixf(glm::value_ptr(parentMatrix));

   // w = 0 -> light at infinity: GL_POSITION holds the vector L (surface -> light),
   // i.e. the opposite of the direction in which the light shines
   glm::vec4 toLight(-direction, 0.0f);
   glLightfv(glLightId, GL_POSITION, glm::value_ptr(toLight));
   glPopMatrix();
}

bool ENG_API Eng::directional_light::render(const glm::mat4 &C, const glm::mat4 &M)
{
   setupLight(C * M);
   return true;
}

ENG_API Eng::omni_light::omni_light(const std::string &name, int lightNumber)
   : light(name, lightNumber), attenuation{ 1.0f, 0.0f, 0.0f }
{
}

void ENG_API Eng::omni_light::setAttenuation(const glm::vec3 &attenuation) { this->attenuation = attenuation; }
const glm::vec3 ENG_API &Eng::omni_light::getAttenuation() const { return attenuation; }
void ENG_API Eng::omni_light::setMarkerRadius(float radius) { this->markerRadius = radius; }

void ENG_API Eng::omni_light::setupLight(const glm::mat4 &parentMatrix)
{
   light::setupLight(parentMatrix);

   if (!enabled || lightNumber < 0 || lightNumber >= MAX_LIGHTS)
      return;

   GLenum glLightId = GL_LIGHT0 + lightNumber;

   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glLoadMatrixf(glm::value_ptr(parentMatrix));

   glm::vec4 pos(0.0f, 0.0f, 0.0f, 1.0f);
   glLightfv(glLightId, GL_POSITION, glm::value_ptr(pos));
   glLightf(glLightId, GL_SPOT_CUTOFF, 180.0f);
   glLightf(glLightId, GL_CONSTANT_ATTENUATION, attenuation.x);
   glLightf(glLightId, GL_LINEAR_ATTENUATION, attenuation.y);
   glLightf(glLightId, GL_QUADRATIC_ATTENUATION, attenuation.z);

   glPopMatrix();
}

bool ENG_API Eng::omni_light::render(const glm::mat4 &C, const glm::mat4 &M)
{
   // Small emissive sphere showing the light position, drawn also when the light is off
   if (markerRadius > 0.0f)
   {
      glMatrixMode(GL_MODELVIEW);
      glLoadMatrixf(glm::value_ptr(C * M));

      glDisable(GL_TEXTURE_2D);
      glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glm::value_ptr(glm::vec4(1.0f)));
      glutSolidSphere(markerRadius, 8, 8);
      glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glm::value_ptr(glm::vec4(0.0f)));
   }

   setupLight(C * M);
   return true;
}

ENG_API Eng::spot_light::spot_light(const std::string &name, int lightNumber)
   : light(name, lightNumber), direction{ 0.0f, 0.0f, -1.0f }, cutoff{ 45.0f }, exponent{ 0.0f }
{
}

void ENG_API Eng::spot_light::setDirection(const glm::vec3 &direction) { this->direction = direction; }
void ENG_API Eng::spot_light::setCutoff(float cutoff) { this->cutoff = cutoff; }
void ENG_API Eng::spot_light::setExponent(float exponent) { this->exponent = exponent; }

const glm::vec3 ENG_API &Eng::spot_light::getDirection() const { return direction; }
float ENG_API Eng::spot_light::getCutoff() const { return cutoff; }
float ENG_API Eng::spot_light::getExponent() const { return exponent; }

void ENG_API Eng::spot_light::setupLight(const glm::mat4 &parentMatrix)
{
   light::setupLight(parentMatrix);

   if (!enabled || lightNumber < 0 || lightNumber >= MAX_LIGHTS)
      return;

   GLenum glLightId = GL_LIGHT0 + lightNumber;

   glMatrixMode(GL_MODELVIEW);
   glPushMatrix();
   glLoadMatrixf(glm::value_ptr(parentMatrix));

   glm::vec4 pos(0.0f, 0.0f, 0.0f, 1.0f);
   glLightfv(glLightId, GL_POSITION, glm::value_ptr(pos));
   glLightfv(glLightId, GL_SPOT_DIRECTION, glm::value_ptr(direction));
   glLightf(glLightId, GL_SPOT_CUTOFF, cutoff);
   glLightf(glLightId, GL_SPOT_EXPONENT, exponent);

   glPopMatrix();
}

bool ENG_API Eng::spot_light::render(const glm::mat4 &C, const glm::mat4 &M)
{
   setupLight(C * M);
   return true;
}

void ENG_API Eng::light::disableAll()
{
   for (int i = 0; i < MAX_LIGHTS; ++i)
      glDisable(GL_LIGHT0 + i);
}
