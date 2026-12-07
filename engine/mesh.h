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

   mesh(mesh&&) = delete;
   mesh& operator=(mesh&&) = delete;

   void setMaterial(material *mat);
   material *getMaterial() const;

   void setVertices(const std::vector<glm::vec3> &vertices);
   void setFaces(const std::vector<unsigned int> &faces);
   const std::vector<glm::vec3> &getVertices() const;
   const std::vector<unsigned int> &getFaces() const;

   void setNormals(const std::vector<glm::vec3> &normals);
   void setTexCoords(const std::vector<glm::vec2> &texCoords);
   const std::vector<glm::vec3> &getNormals() const;
   const std::vector<glm::vec2> &getTexCoords() const; 

   /** Computes smooth per-vertex normals, used when the mesh provides none */
   void computeNormals();

   void makeCube(float size = 1.0f);

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

   /**
    * Draws only the triangles of the mesh (no material, normals or texture coordinates).
    * @param modelview modelview matrix to use
    */
   void renderGeometry(const glm::mat4 &modelview) const;

   /** Returns the minimum corner of the axis-aligned bounding box of the vertices (local coordinates) */
   const glm::vec3 &getBoundingBoxMin() const;

   /** Returns the maximum corner of the axis-aligned bounding box of the vertices (local coordinates) */
   const glm::vec3 &getBoundingBoxMax() const;

private:
   /** Recomputes the axis-aligned bounding box of the vertices */
   void updateBoundingBox();

   std::vector<glm::vec3> vertices;
   std::vector<unsigned int> faces;
   std::vector<glm::vec3> normals;
   std::vector<glm::vec2> texCoords;
   material *mat;
   glm::vec3 bboxMin{ 0.0f };
   glm::vec3 bboxMax{ 0.0f };
};

using Mesh = mesh;

} // end of namespace Eng::
