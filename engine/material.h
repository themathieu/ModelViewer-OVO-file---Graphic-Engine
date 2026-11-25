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

class ENG_API material : public object
{
public:
   material(const std::string &name = "Unnamed_Material");
   virtual ~material();

   material(const material &) = delete;
   material &operator=(const material &) = delete;

   material(material &&other) noexcept;
   material &operator=(material &&other) noexcept;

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

   using object::render;
   bool render();
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   glm::vec4 emission;
   glm::vec4 ambient;
   glm::vec4 diffuse;
   glm::vec4 specular;
   float shininess;
   texture *tex;
};

using Material = material;

} // end of namespace Eng::
