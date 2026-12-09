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
 * Triangle mesh: a node with vertices, triangle indices, per-vertex normals and texture coordinates,
 * and a material. Rendered with the OpenGL fixed pipeline.
 */
class ENG_API mesh : public node
{
public:
   /**
    * Creates an empty mesh without material.
    * @param name name of the mesh
    */
   mesh(const std::string &name = "Unnamed_Mesh");
   virtual ~mesh();

   mesh(const mesh &) = delete;
   mesh &operator=(const mesh &) = delete;

   mesh(mesh&&) = delete;
   mesh& operator=(mesh&&) = delete;

   /** Sets the material of the mesh (nullptr for a default material); the material is not owned */
   void setMaterial(material *mat);

   /** Returns the material of the mesh, or nullptr if there is none */
   material *getMaterial() const;

   /** Sets the vertex positions (local coordinates) and updates the bounding box */
   void setVertices(const std::vector<glm::vec3> &vertices);

   /** Sets the triangles: three vertex indices for each triangle */
   void setFaces(const std::vector<unsigned int> &faces);

   /** Returns the vertex positions (local coordinates) */
   const std::vector<glm::vec3> &getVertices() const;

   /** Returns the triangle indices (three per triangle) */
   const std::vector<unsigned int> &getFaces() const;

   /** Sets the normals, one for each vertex */
   void setNormals(const std::vector<glm::vec3> &normals);

   /** Sets the texture coordinates, one pair for each vertex */
   void setTexCoords(const std::vector<glm::vec2> &texCoords);

   /** Returns the per-vertex normals */
   const std::vector<glm::vec3> &getNormals() const;

   /** Returns the per-vertex texture coordinates */
   const std::vector<glm::vec2> &getTexCoords() const;

   /** Computes smooth per-vertex normals, used when the mesh provides none */
   void computeNormals();

   /**
    * Replaces the geometry with a cube centered at the origin. Each face has its own 4 vertices,
    * normal and texture coordinates, so the edges stay sharp and every face maps the whole texture.
    * @param size edge length of the cube
    */
   void makeCube(float size = 1.0f);

   /**
    * Replaces the geometry with a square grid on the XZ plane, centered at the origin and facing up (+Y).
    * The grid is split into many small triangles, so that per-vertex lighting can show the light spots.
    * @param size edge length of the grid
    * @param tessellation number of cells on each side
    */
   void makeGrid(float size, int tessellation);

   using node::render;

   /**
    * Draws the triangles with the material, the normals and the texture coordinates.
    * Triangles with an out-of-range index are skipped.
    * @param C inverse of the camera matrix (view matrix)
    * @param M world matrix of the mesh
    * @return always true
    */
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

   std::vector<glm::vec3> vertices;  ///< vertex positions (local coordinates)
   std::vector<unsigned int> faces;  ///< triangle indices (three per triangle)
   std::vector<glm::vec3> normals;   ///< per-vertex normals
   std::vector<glm::vec2> texCoords; ///< per-vertex texture coordinates
   material *mat;                    ///< material of the mesh (not owned, may be nullptr)
   glm::vec3 bboxMin{ 0.0f };        ///< minimum corner of the bounding box (local coordinates)
   glm::vec3 bboxMax{ 0.0f };        ///< maximum corner of the bounding box (local coordinates)
};

/** Alias with the class name used in the UML diagram */
using Mesh = mesh;

} // end of namespace Eng::
