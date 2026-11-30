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

class ENG_API light : public node
{
public:
   light(const std::string &name = "Unnamed_Light", int lightNumber = 0);
   virtual ~light();

   void setAmbient(const glm::vec4 &ambient);
   void setDiffuse(const glm::vec4 &diffuse);
   void setSpecular(const glm::vec4 &specular);
   void setLightNumber(int number);
   void setEnabled(bool enable);

   const glm::vec4 &getAmbient() const;
   const glm::vec4 &getDiffuse() const;
   const glm::vec4 &getSpecular() const;
   int getLightNumber() const;
   bool isEnabled() const;
   static void disableAll();

   static constexpr int MAX_LIGHTS = 8;
   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   virtual void setupLight(const glm::mat4 &parentMatrix);

protected:
   glm::vec4 ambient;
   glm::vec4 diffuse;
   glm::vec4 specular;
   int lightNumber;
   bool enabled;
};

class ENG_API directional_light : public light
{
public:
   directional_light(const std::string &name = "Unnamed_DirectionalLight", int lightNumber = 0);
   virtual ~directional_light() = default;

   void setDirection(const glm::vec3 &direction);
   const glm::vec3 &getDirection() const;

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 direction;
};

class ENG_API omni_light : public light
{
public:
   omni_light(const std::string &name = "Unnamed_OmniLight", int lightNumber = 0);
   virtual ~omni_light() = default;

   void setAttenuation(const glm::vec3 &attenuation);
   const glm::vec3 &getAttenuation() const;

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 attenuation;
};

class ENG_API spot_light : public light
{
public:
   spot_light(const std::string &name = "Unnamed_SpotLight", int lightNumber = 0);
   virtual ~spot_light() = default;

   void setDirection(const glm::vec3 &direction);
   void setCutoff(float cutoff);
   void setExponent(float exponent);

   const glm::vec3 &getDirection() const;
   float getCutoff() const;
   float getExponent() const;

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 direction;
   float cutoff;
   float exponent;
};

using Light = light;
using DirectionalLight = directional_light;
using OmniLight = omni_light;
using SpotLight = spot_light;

} 
