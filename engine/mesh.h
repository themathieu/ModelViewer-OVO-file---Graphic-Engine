/**
 * @file		mesh.h
 * @brief	3D geometric mesh rendering class
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include "node.h"
#include "material.h"
#include <glm/glm.hpp>
#include <vector>
#include <string>

namespace Eng {

class ENG_API mesh : public node
{
public:
   mesh(const std::string &name = "Unnamed_Mesh");
   virtual ~mesh();

   mesh(const mesh &) = delete;
   mesh &operator=(const mesh &) = delete;

   mesh(mesh &&other) noexcept;
   mesh &operator=(mesh &&other) noexcept;

   void setMaterial(material *mat);
   material *getMaterial() const;

   void setVertices(const std::vector<glm::vec3> &vertices);
   void setFaces(const std::vector<unsigned int> &faces);
   const std::vector<glm::vec3> &getVertices() const;
   const std::vector<unsigned int> &getFaces() const;

   void makeCube(float size = 1.0f);

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   std::vector<glm::vec3> vertices;
   std::vector<unsigned int> faces;
   material *mat;
};

using Mesh = mesh;

} // end of namespace Eng::
