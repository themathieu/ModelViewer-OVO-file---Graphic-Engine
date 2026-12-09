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
 * Abstract light source: a node that sets up one of the OpenGL fixed-pipeline lights (GL_LIGHT0..7).
 * The light is placed in the scene by its world matrix; the slot (light number) is assigned by the
 * render list each frame.
 */
class ENG_API light : public node
{
public:
   /**
    * Creates an enabled light with black ambient and white diffuse and specular colors.
    * @param name name of the light
    * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
    */
   light(const std::string &name = "Unnamed_Light", int lightNumber = 0);
   virtual ~light();

   /** Sets the ambient color (RGBA) */
   void setAmbient(const glm::vec4 &ambient);

   /** Sets the diffuse color (RGBA) */
   void setDiffuse(const glm::vec4 &diffuse);

   /** Sets the specular color (RGBA) */
   void setSpecular(const glm::vec4 &specular);

   /** Sets the OpenGL light slot used by this light (0 to MAX_LIGHTS - 1, or -1 for no slot) */
   void setLightNumber(int number);

   /** Turns the light on or off */
   void setEnabled(bool enabled);

   /** Returns the ambient color (RGBA) */
   const glm::vec4 &getAmbient() const;

   /** Returns the diffuse color (RGBA) */
   const glm::vec4 &getDiffuse() const;

   /** Returns the specular color (RGBA) */
   const glm::vec4 &getSpecular() const;

   /** Returns the OpenGL light slot used by this light */
   int getLightNumber() const;

   /** Returns true if the light is on */
   bool isEnabled() const;

   /** Turns off all the OpenGL lights (GL_LIGHT0 to GL_LIGHT7) */
   static void disableAll();

   static constexpr int MAX_LIGHTS = 8; ///< number of lights supported by the OpenGL fixed pipeline

   using node::render;

   /**
    * Sets up the light in its slot. Lights must be rendered before the meshes they illuminate.
    * @param C inverse of the camera matrix (view matrix)
    * @param M world matrix of the light
    * @return always true
    */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

   /**
    * Enables the light slot and sets the colors; also restores the default cone and attenuation,
    * so that a slot previously used by another type of light starts clean.
    * Derived classes add their position, direction and specific parameters.
    * @param parentMatrix modelview matrix used to place the light
    */
   virtual void setupLight(const glm::mat4 &parentMatrix);

protected:
   glm::vec4 ambient;  ///< ambient color
   glm::vec4 diffuse;  ///< diffuse color
   glm::vec4 specular; ///< specular color
   int lightNumber;    ///< OpenGL light slot (0 to MAX_LIGHTS - 1)
   bool enabled;       ///< true if the light is on
};

/** Light at infinity (e.g. the sun): all the rays are parallel to a direction (default: downwards) */
class ENG_API directional_light : public light
{
public:
   /**
    * Creates a directional light pointing down (0, -1, 0).
    * @param name name of the light
    * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
    */
   directional_light(const std::string &name = "Unnamed_DirectionalLight", int lightNumber = 0);
   virtual ~directional_light() = default;

   /** Sets the direction in which the light shines (local coordinates of the light) */
   void setDirection(const glm::vec3 &direction);

   /** Returns the direction in which the light shines (local coordinates of the light) */
   const glm::vec3 &getDirection() const;

   using node::render;

   /** Sets up the light in its slot (see light::render()) */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

   /** Sets the position with w = 0 (light at infinity), using the opposite of the direction */
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 direction; ///< direction in which the light shines
};

/** Point light that emits in every direction from its position, with distance attenuation */
class ENG_API omni_light : public light
{
public:
   /**
    * Creates an omni light without attenuation (constant 1, linear 0, quadratic 0).
    * @param name name of the light
    * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
    */
   omni_light(const std::string &name = "Unnamed_OmniLight", int lightNumber = 0);
   virtual ~omni_light() = default;

   /** Sets the attenuation factors: x = constant, y = linear, z = quadratic */
   void setAttenuation(const glm::vec3 &attenuation);

   /** Returns the attenuation factors: x = constant, y = linear, z = quadratic */
   const glm::vec3 &getAttenuation() const;

   /** Sets the radius of the small emissive sphere drawn at the light position, also when the light is off (0 = no sphere) */
   void setMarkerRadius(float radius);

   using node::render;

   /** Sets up the light in its slot (see light::render()) */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

   /** Sets the position with w = 1 at the origin of the node, a 180 degree cutoff and the attenuation */
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 attenuation; ///< constant, linear and quadratic attenuation factors
   float markerRadius{ 0.0f }; ///< radius of the sphere showing the light position (0 = not drawn)
};

/** Point light that emits only inside a cone around a direction */
class ENG_API spot_light : public light
{
public:
   /**
    * Creates a spot light pointing along -z, with a 45 degree cutoff and exponent 0.
    * @param name name of the light
    * @param lightNumber OpenGL light slot (0 to MAX_LIGHTS - 1)
    */
   spot_light(const std::string &name = "Unnamed_SpotLight", int lightNumber = 0);
   virtual ~spot_light() = default;

   /** Sets the direction of the cone axis (local coordinates of the light) */
   void setDirection(const glm::vec3 &direction);

   /** Sets the half-angle of the cone in degrees (0 to 90) */
   void setCutoff(float cutoff);

   /** Sets how fast the intensity decreases from the axis to the border of the cone (0 to 128) */
   void setExponent(float exponent);

   /** Returns the direction of the cone axis (local coordinates of the light) */
   const glm::vec3 &getDirection() const;

   /** Returns the half-angle of the cone in degrees */
   float getCutoff() const;

   /** Returns the spot exponent */
   float getExponent() const;

   using node::render;

   /** Sets up the light in its slot (see light::render()) */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

   /** Sets the position with w = 1 at the origin of the node, the cone direction, cutoff and exponent */
   void setupLight(const glm::mat4 &parentMatrix) override;

private:
   glm::vec3 direction; ///< direction of the cone axis
   float cutoff;        ///< half-angle of the cone in degrees
   float exponent;      ///< spot exponent
};

/** Alias with the class name used in the UML diagram */
using Light = light;
/** Alias with the class name used in the UML diagram */
using DirectionalLight = directional_light;
/** Alias with the class name used in the UML diagram */
using OmniLight = omni_light;
/** Alias with the class name used in the UML diagram */
using SpotLight = spot_light;

} // end of namespace Eng::
