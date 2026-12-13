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

/**
 * @brief Triangle mesh: a node with vertices, triangle indices, per-vertex normals and texture coordinates,
 * and a material. Rendered with the OpenGL fixed pipeline.
 */
class ENG_API mesh : public node
{
public:
   // Const/dest:
   mesh(const std::string &name = "Unnamed_Mesh");
   virtual ~mesh();

   // Copy and move are not allowed:
   mesh(const mesh &) = delete;
   mesh &operator=(const mesh &) = delete;
   mesh(mesh&&) = delete;
   mesh& operator=(mesh&&) = delete;

   // Material:
   void setMaterial(material *mat);
   material *getMaterial() const;

   // Geometry:
   void setVertices(const std::vector<glm::vec3> &vertices);
   void setFaces(const std::vector<unsigned int> &faces);
   const std::vector<glm::vec3> &getVertices() const;
   const std::vector<unsigned int> &getFaces() const;
   void setNormals(const std::vector<glm::vec3> &normals);
   void setTexCoords(const std::vector<glm::vec2> &texCoords);
   const std::vector<glm::vec3> &getNormals() const;
   const std::vector<glm::vec2> &getTexCoords() const;
   void computeNormals();

   // Procedural shapes:
   void makeGrid(float size, int tessellation);

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   void renderGeometry(const glm::mat4 &modelview) const;

   // Bounding box:
   const glm::vec3 &getBoundingBoxMin() const;
   const glm::vec3 &getBoundingBoxMax() const;

private:
   // Bounding box:
   void updateBoundingBox();

   std::vector<glm::vec3> vertices;  ///< vertex positions 
   std::vector<unsigned int> faces;  ///< triangle indices (three per triangle)
   std::vector<glm::vec3> normals;   ///< per-vertex normals
   std::vector<glm::vec2> texCoords; ///< per-vertex texture coordinates
   material *mat;                    ///< material of the mesh
   glm::vec3 bboxMin{ 0.0f };        ///< minimum corner of the bounding box 
   glm::vec3 bboxMax{ 0.0f };        ///< maximum corner of the bounding box 
};

} // end of namespace Eng::
