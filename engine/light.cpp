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

/**
 * Creates an enabled light with black ambient and white diffuse and specular colors.
 * @param name name of the light
 * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
 */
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

/**
 * Destructor.
 */
ENG_API Eng::light::~light()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif
}

/**
 * Sets the ambient color.
 * @param ambient ambient color (RGBA)
 */
void ENG_API Eng::light::setAmbient(const glm::vec4 &ambient) { this->ambient = ambient; }

/**
 * Sets the diffuse color.
 * @param diffuse diffuse color (RGBA)
 */
void ENG_API Eng::light::setDiffuse(const glm::vec4 &diffuse) { this->diffuse = diffuse; }

/**
 * Sets the specular color.
 * @param specular specular color (RGBA)
 */
void ENG_API Eng::light::setSpecular(const glm::vec4 &specular) { this->specular = specular; }

/**
 * Sets the OpenGL light slot used by this light.
 * @param number light slot (0 to MAX_LIGHTS - 1, or -1 for no slot)
 */
void ENG_API Eng::light::setLightNumber(int number) { this->lightNumber = number; }

/**
 * Turns the light on or off.
 * @param enabled true to turn the light on
 */
void ENG_API Eng::light::setEnabled(bool enabled) { this->enabled = enabled; }

/**
 * Gets the ambient color.
 * @return ambient color (RGBA)
 */
const glm::vec4 ENG_API &Eng::light::getAmbient() const { return ambient; }

/**
 * Gets the diffuse color.
 * @return diffuse color (RGBA)
 */
const glm::vec4 ENG_API &Eng::light::getDiffuse() const { return diffuse; }

/**
 * Gets the specular color.
 * @return specular color (RGBA)
 */
const glm::vec4 ENG_API &Eng::light::getSpecular() const { return specular; }

/**
 * Gets the OpenGL light slot used by this light.
 * @return light slot (-1 if the light has no slot)
 */
int ENG_API Eng::light::getLightNumber() const { return lightNumber; }

/**
 * Tells whether the light is on.
 * @return true if the light is on
 */
bool ENG_API Eng::light::isEnabled() const { return enabled; }

/**
 * Enables the light slot and sets the colors; also restores the default cone and attenuation,
 * so that a slot previously used by another type of light starts clean.
 * Derived classes add their position, direction and specific parameters.
 * @param parentMatrix modelview matrix used to place the light
 */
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

/**
 * Sets up the light in its slot. Lights must be rendered before the meshes they illuminate.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the light
 * @return always true
 */
bool ENG_API Eng::light::render(const glm::mat4 &C, const glm::mat4 &M)
{
   setupLight(C * M);
   return true;
}

/**
 * Creates a directional light pointing down (0, -1, 0).
 * @param name name of the light
 * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
 */
ENG_API Eng::directional_light::directional_light(const std::string &name, int lightNumber)
   : light(name, lightNumber), direction{ 0.0f, -1.0f, 0.0f }
{
}

/**
 * Sets the direction in which the light shines.
 * @param direction direction in local coordinates of the light
 */
void ENG_API Eng::directional_light::setDirection(const glm::vec3 &direction) { this->direction = direction; }

/**
 * Gets the direction in which the light shines.
 * @return direction in local coordinates of the light
 */
const glm::vec3 ENG_API &Eng::directional_light::getDirection() const { return direction; }

/**
 * Sets the position with w = 0 (light at infinity), using the opposite of the direction.
 * @param parentMatrix modelview matrix used to place the light
 */
void ENG_API Eng::directional_light::setupLight(const glm::mat4 &parentMatrix)
{
   light::setupLight(parentMatrix);

   if (!enabled || lightNumber < 0 || lightNumber >= MAX_LIGHTS)
      return;

   GLenum glLightId = GL_LIGHT0 + lightNumber;

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(parentMatrix));

   // w = 0 -> light at infinity: GL_POSITION holds the vector L (surface -> light),
   // i.e. the opposite of the direction in which the light shines
   glm::vec4 toLight(-direction, 0.0f);
   glLightfv(glLightId, GL_POSITION, glm::value_ptr(toLight));
}

/**
 * Sets up the light in its slot.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the light
 * @return always true
 */
bool ENG_API Eng::directional_light::render(const glm::mat4 &C, const glm::mat4 &M)
{
   setupLight(C * M);
   return true;
}

/**
 * Creates an omni light without attenuation (constant 1, linear 0, quadratic 0).
 * @param name name of the light
 * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
 */
ENG_API Eng::omni_light::omni_light(const std::string &name, int lightNumber)
   : light(name, lightNumber), attenuation{ 1.0f, 0.0f, 0.0f }
{
}

/**
 * Sets the attenuation factors.
 * @param attenuation x = constant, y = linear, z = quadratic
 */
void ENG_API Eng::omni_light::setAttenuation(const glm::vec3 &attenuation) { this->attenuation = attenuation; }

/**
 * Gets the attenuation factors.
 * @return x = constant, y = linear, z = quadratic
 */
const glm::vec3 ENG_API &Eng::omni_light::getAttenuation() const { return attenuation; }

/**
 * Sets the radius of the small emissive sphere drawn at the light position, also when the light is off.
 * @param radius radius of the sphere (0 = no sphere)
 */
void ENG_API Eng::omni_light::setMarkerRadius(float radius) { this->markerRadius = radius; }

/**
 * Sets the position with w = 1 at the origin of the node, a 180 degree cutoff and the attenuation.
 * @param parentMatrix modelview matrix used to place the light
 */
void ENG_API Eng::omni_light::setupLight(const glm::mat4 &parentMatrix)
{
   light::setupLight(parentMatrix);

   if (!enabled || lightNumber < 0 || lightNumber >= MAX_LIGHTS)
      return;

   GLenum glLightId = GL_LIGHT0 + lightNumber;

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(parentMatrix));

   glm::vec4 pos(0.0f, 0.0f, 0.0f, 1.0f);
   glLightfv(glLightId, GL_POSITION, glm::value_ptr(pos));
   glLightf(glLightId, GL_SPOT_CUTOFF, 180.0f);
   glLightf(glLightId, GL_CONSTANT_ATTENUATION, attenuation.x);
   glLightf(glLightId, GL_LINEAR_ATTENUATION, attenuation.y);
   glLightf(glLightId, GL_QUADRATIC_ATTENUATION, attenuation.z);
}

/**
 * Draws the marker sphere (if any) and sets up the light in its slot.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the light
 * @return always true
 */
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

/**
 * Creates a spot light pointing along -z, with a 45 degree cutoff and exponent 0.
 * @param name name of the light
 * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
 */
ENG_API Eng::spot_light::spot_light(const std::string &name, int lightNumber)
   : light(name, lightNumber), direction{ 0.0f, 0.0f, -1.0f }, cutoff{ 45.0f }, exponent{ 0.0f }
{
}

/**
 * Sets the direction of the cone axis.
 * @param direction direction in local coordinates of the light
 */
void ENG_API Eng::spot_light::setDirection(const glm::vec3 &direction) { this->direction = direction; }

/**
 * Sets the half-angle of the cone.
 * @param cutoff half-angle in degrees (0 to 90)
 */
void ENG_API Eng::spot_light::setCutoff(float cutoff) { this->cutoff = cutoff; }

/**
 * Sets how fast the intensity decreases from the axis to the border of the cone.
 * @param exponent spot exponent (0 to 128)
 */
void ENG_API Eng::spot_light::setExponent(float exponent) { this->exponent = exponent; }

/**
 * Gets the direction of the cone axis.
 * @return direction in local coordinates of the light
 */
const glm::vec3 ENG_API &Eng::spot_light::getDirection() const { return direction; }

/**
 * Gets the half-angle of the cone.
 * @return half-angle in degrees
 */
float ENG_API Eng::spot_light::getCutoff() const { return cutoff; }

/**
 * Gets the spot exponent.
 * @return spot exponent
 */
float ENG_API Eng::spot_light::getExponent() const { return exponent; }

/**
 * Sets the position with w = 1 at the origin of the node, the cone direction, cutoff and exponent.
 * @param parentMatrix modelview matrix used to place the light
 */
void ENG_API Eng::spot_light::setupLight(const glm::mat4 &parentMatrix)
{
   light::setupLight(parentMatrix);

   if (!enabled || lightNumber < 0 || lightNumber >= MAX_LIGHTS)
      return;

   GLenum glLightId = GL_LIGHT0 + lightNumber;

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(parentMatrix));

   glm::vec4 pos(0.0f, 0.0f, 0.0f, 1.0f);
   glLightfv(glLightId, GL_POSITION, glm::value_ptr(pos));
   glLightfv(glLightId, GL_SPOT_DIRECTION, glm::value_ptr(direction));
   glLightf(glLightId, GL_SPOT_CUTOFF, cutoff);
   glLightf(glLightId, GL_SPOT_EXPONENT, exponent);
}

/**
 * Sets up the light in its slot.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the light
 * @return always true
 */
bool ENG_API Eng::spot_light::render(const glm::mat4 &C, const glm::mat4 &M)
{
   setupLight(C * M);
   return true;
}

/**
 * Turns off all the OpenGL lights (GL_LIGHT0 to GL_LIGHT7).
 */
void ENG_API Eng::light::disableAll()
{
   for (int i = 0; i < MAX_LIGHTS; ++i)
      glDisable(GL_LIGHT0 + i);
}
