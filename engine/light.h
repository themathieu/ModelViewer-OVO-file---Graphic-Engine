/**
 * @file		light.h
 * @brief	Light classes (abstract light, directional light, omni light, spot light)
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include "node.h"
#include <glm/glm.hpp>
#include <string>

namespace Eng {

/**
 * @brief Abstract light source: a node that sets up one of the OpenGL fixed-pipeline lights (GL_LIGHT0..7).
 * The light is placed in the scene by its world matrix; the slot is assigned by the
 * render list each frame.
 */
class ENG_API light : public node
{
public:
   // Const/dest:
   light(const std::string &name = "Unnamed_Light", int lightNumber = 0);
   virtual ~light();

   // Get/set:
   void setAmbient(const glm::vec4 &ambient);
   void setDiffuse(const glm::vec4 &diffuse);
   void setSpecular(const glm::vec4 &specular);
   void setLightNumber(int number);
   void setEnabled(bool enabled);
   const glm::vec4 &getAmbient() const;
   const glm::vec4 &getDiffuse() const;
   const glm::vec4 &getSpecular() const;
   int getLightNumber() const;
   bool isEnabled() const;

   // OpenGL lights:
   static void disableAll();
   static constexpr int MAX_LIGHTS = 8; ///< number of lights supported by the OpenGL fixed pipeline

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   virtual void setupLight(const glm::mat4 &parentMatrix);

protected:
   glm::vec4 ambient;  ///< ambient color
   glm::vec4 diffuse;  ///< diffuse color
   glm::vec4 specular; ///< specular color
   int lightNumber;    ///< OpenGL light slot (0 to MAX_LIGHTS - 1)
   bool enabled;       ///< true if the light is on
};

/**
 * @brief Directional light: a light at infinite distance, whose rays are all parallel.
 * It has no position, only a direction.
 */
class ENG_API directional_light : public light
{
public:
   // Const/dest:
   directional_light(const std::string &name = "Unnamed_DirectionalLight", int lightNumber = 0);
   virtual ~directional_light() = default;

   // Get/set:
   void setDirection(const glm::vec3 &direction);
   const glm::vec3 &getDirection() const;

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 direction; ///< direction in which the light shines
};

/**
 * @brief Omnidirectional light: point light that emits in every direction from its position, with distance attenuation.
 */
class ENG_API omni_light : public light
{
public:
   // Const/dest:
   omni_light(const std::string &name = "Unnamed_OmniLight", int lightNumber = 0);
   virtual ~omni_light() = default;

   // Get/set:
   void setAttenuation(const glm::vec3 &attenuation);
   const glm::vec3 &getAttenuation() const;
   void setMarkerRadius(float radius);

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 attenuation; ///< constant, linear and quadratic attenuation factors
   float markerRadius{ 0.0f }; ///< radius of the sphere showing the light position (0 = not drawn)
};

/**
 * @brief Spot light: emits only inside a cone around a direction.
 */
class ENG_API spot_light : public light
{
public:
   // Const/dest:
   spot_light(const std::string &name = "Unnamed_SpotLight", int lightNumber = 0);
   virtual ~spot_light() = default;

   // Get/set:
   void setDirection(const glm::vec3 &direction);
   void setCutoff(float cutoff);
   void setExponent(float exponent);
   const glm::vec3 &getDirection() const;
   float getCutoff() const;
   float getExponent() const;

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 direction; ///< direction of the cone axis
   float cutoff;        ///< half-angle of the cone in degrees
   float exponent;      ///< spot exponent
};

} // end of namespace Eng::
