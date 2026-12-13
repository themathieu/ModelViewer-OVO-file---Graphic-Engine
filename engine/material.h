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
 * @brief Surface properties of a mesh for the OpenGL fixed-pipeline lighting model
 * (emission, ambient, diffuse, specular, shininess) plus an optional texture.
 */
class ENG_API material : public object
{
public:
   // Const/dest:
   material(const std::string &name = "Unnamed_Material");
   virtual ~material();

   // Copy is not allowed, move is:
   material(const material &) = delete;
   material &operator=(const material &) = delete;
   material(material &&other) noexcept;
   material &operator=(material &&other) noexcept;

   // Get/set:
   void setEmission(const glm::vec4 &emission);
   void setAmbient(const glm::vec4 &ambient);
   void setDiffuse(const glm::vec4 &diffuse);
   void setSpecular(const glm::vec4 &specular);
   void setShininess(float shininess);
   void setTexture(texture *tex);
   const glm::vec4 &getEmission() const;
   const glm::vec4 &getAmbient() const;
   const glm::vec4 &getDiffuse() const;
   const glm::vec4 &getSpecular() const;
   float getShininess() const;
   texture *getTexture() const;

   // Rendering:
   bool render();
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   glm::vec4 emission; ///< emitted color
   glm::vec4 ambient;  ///< ambient reflectance
   glm::vec4 diffuse;  ///< diffuse reflectance
   glm::vec4 specular; ///< specular reflectance
   float shininess;    ///< specular exponent (0 to 128)
   texture *tex;       ///< texture applied to the surface
};

} // end of namespace Eng::
