/**
 * @file		material.h
 * @brief	Surface material properties class
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include "object.h"
#include "texture.h"
#include <glm/glm.hpp>
#include <string>

namespace Eng {

/**
 * Surface properties of a mesh for the OpenGL fixed-pipeline lighting model
 * (emission, ambient, diffuse, specular, shininess) plus an optional texture.
 */
class ENG_API material : public object
{
public:
   /**
    * Creates a material with the OpenGL default colors (ambient 0.2, diffuse 0.8, no specular, no emission).
    * @param name name of the material
    */
   material(const std::string &name = "Unnamed_Material");
   virtual ~material();

   material(const material &) = delete;
   material &operator=(const material &) = delete;

   /** Move constructor: the texture pointer is transferred to the new material */
   material(material &&other) noexcept;

   /** Move assignment: the texture pointer is transferred to this material */
   material &operator=(material &&other) noexcept;

   /** Sets the emitted color (RGBA) */
   void setEmission(const glm::vec4 &emission);

   /** Sets the ambient reflectance (RGBA) */
   void setAmbient(const glm::vec4 &ambient);

   /** Sets the diffuse reflectance (RGBA) */
   void setDiffuse(const glm::vec4 &diffuse);

   /** Sets the specular reflectance (RGBA) */
   void setSpecular(const glm::vec4 &specular);

   /** Sets the specular exponent (0 to 128): higher values give smaller, sharper highlights */
   void setShininess(float shininess);

   /** Sets the texture applied to the surface (nullptr for none); the texture is not owned */
   void setTexture(texture *tex);

   /** Returns the emitted color (RGBA) */
   const glm::vec4 &getEmission() const;

   /** Returns the ambient reflectance (RGBA) */
   const glm::vec4 &getAmbient() const;

   /** Returns the diffuse reflectance (RGBA) */
   const glm::vec4 &getDiffuse() const;

   /** Returns the specular reflectance (RGBA) */
   const glm::vec4 &getSpecular() const;

   /** Returns the specular exponent */
   float getShininess() const;

   /** Returns the texture applied to the surface, or nullptr if there is none */
   texture *getTexture() const;

   using object::render;

   /**
    * Sets the material properties for the following triangles and binds its texture
    * (or disables texturing if the material has no texture).
    * @return always true
    */
   bool render();

   /** Same as render(): the matrices are not used by a material */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   glm::vec4 emission; ///< emitted color
   glm::vec4 ambient;  ///< ambient reflectance
   glm::vec4 diffuse;  ///< diffuse reflectance
   glm::vec4 specular; ///< specular reflectance
   float shininess;    ///< specular exponent (0 to 128)
   texture *tex;       ///< texture applied to the surface (not owned, may be nullptr)
};

/** Alias with the class name used in the UML diagram */
using Material = material;

} // end of namespace Eng::
