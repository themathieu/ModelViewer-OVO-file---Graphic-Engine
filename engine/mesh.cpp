/**
 * @file		mesh.cpp
 * @brief	3D geometric mesh rendering implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "mesh.h"
#include <glm/gtc/type_ptr.hpp>
#ifndef FREEGLUT_STATIC
   #define FREEGLUT_STATIC
#endif
#include <GL/freeglut.h>
#include <iostream>
#include <source_location>

/**
 * Creates an empty mesh without material.
 * @param name name of the mesh
 */
ENG_API Eng::mesh::mesh(const std::string &name)
   : node(name), mat{ nullptr }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

/**
 * Destructor (the material is not owned, so it is not deleted).
 */
ENG_API Eng::mesh::~mesh()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif
}

/**
 * Sets the material of the mesh; the material is not owned.
 * @param mat material to use, or nullptr for the default OpenGL material
 */
void ENG_API Eng::mesh::setMaterial(material *mat) { this->mat = mat; }

/**
 * Gets the material of the mesh.
 * @return material, or nullptr if there is none
 */
Eng::material ENG_API *Eng::mesh::getMaterial() const { return mat; }

/**
 * Sets the vertex positions and updates the bounding box.
 * @param vertices vertex positions (local coordinates)
 */
void ENG_API Eng::mesh::setVertices(const std::vector<glm::vec3> &vertices) { this->vertices = vertices; updateBoundingBox(); }

/**
 * Sets the triangles.
 * @param faces three vertex indices for each triangle
 */
void ENG_API Eng::mesh::setFaces(const std::vector<unsigned int> &faces) { this->faces = faces; }

/**
 * Gets the vertex positions.
 * @return vertex positions (local coordinates)
 */
const std::vector<glm::vec3> ENG_API &Eng::mesh::getVertices() const { return vertices; }

/**
 * Gets the triangle indices.
 * @return three vertex indices for each triangle
 */
const std::vector<unsigned int> ENG_API &Eng::mesh::getFaces() const { return faces; }

/**
 * Sets the per-vertex normals.
 * @param normals one normal for each vertex
 */
void ENG_API Eng::mesh::setNormals(const std::vector<glm::vec3> &normals) { this->normals = normals; }

/**
 * Sets the per-vertex texture coordinates.
 * @param texCoords one (u, v) pair for each vertex
 */
void ENG_API Eng::mesh::setTexCoords(const std::vector<glm::vec2> &texCoords) { this->texCoords = texCoords; }

/**
 * Gets the per-vertex normals.
 * @return one normal for each vertex
 */
const std::vector<glm::vec3> ENG_API &Eng::mesh::getNormals() const { return normals; }

/**
 * Gets the per-vertex texture coordinates.
 * @return one (u, v) pair for each vertex
 */
const std::vector<glm::vec2> ENG_API &Eng::mesh::getTexCoords() const { return texCoords; }

/**
 * Gets the minimum corner of the axis-aligned bounding box of the vertices.
 * @return minimum corner (local coordinates)
 */
const glm::vec3 ENG_API &Eng::mesh::getBoundingBoxMin() const { return bboxMin; }

/**
 * Gets the maximum corner of the axis-aligned bounding box of the vertices.
 * @return maximum corner (local coordinates)
 */
const glm::vec3 ENG_API &Eng::mesh::getBoundingBoxMax() const { return bboxMax; }

/**
 * Computes smooth per-vertex normals, used when the mesh provides none.
 */
void ENG_API Eng::mesh::computeNormals()
{
   normals.assign(vertices.size(), glm::vec3(0.0f));

   // Each vertex accumulates the normals of the faces that share it
   for (size_t i = 0; i + 2 < faces.size(); i += 3)
   {
      unsigned int i0 = faces[i], i1 = faces[i + 1], i2 = faces[i + 2];

      if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size())
         continue;

      glm::vec3 v1 = vertices[i1] - vertices[i0];
      glm::vec3 v2 = vertices[i2] - vertices[i0];
      glm::vec3 n = glm::normalize(glm::cross(v1, v2));

      normals[i0] += n;
      normals[i1] += n;
      normals[i2] += n;
   }

   for (glm::vec3 &n : normals)
   {
      float len = glm::length(n);
      n = (len > 0.0f) ? n / len : glm::vec3(0.0f, 1.0f, 0.0f);
   }
}

/**
 * Replaces the geometry with a square grid on the XZ plane, centered at the origin and facing up (+Y).
 * The grid is split into many small triangles, so that per-vertex lighting can show the light spots.
 * @param size edge length of the grid
 * @param tessellation number of cells on each side
 */
void ENG_API Eng::mesh::makeGrid(float size, int tessellation)
{
   if (tessellation < 1)
      tessellation = 1;

   // Starting coordinates and step size
   float startX = -size / 2.0f;
   float startZ = size / 2.0f;
   float cellSize = size / (float)tessellation;
   unsigned int row = (unsigned int)tessellation + 1;

   std::vector<glm::vec3> gridVertices, gridNormals;
   std::vector<glm::vec2> gridTexCoords;
   std::vector<unsigned int> gridFaces;

   // One vertex for each grid corner, row by row from +Z to -Z
   for (int curZ = 0; curZ <= tessellation; curZ++)
      for (int curX = 0; curX <= tessellation; curX++)
      {
         gridVertices.push_back(glm::vec3(startX + curX * cellSize, 0.0f, startZ - curZ * cellSize));
         gridNormals.push_back(glm::vec3(0.0f, 1.0f, 0.0f));
         gridTexCoords.push_back(glm::vec2((float)curX / tessellation, (float)curZ / tessellation));
      }

   // Two counter-clockwise triangles for each cell (seen from above)
   for (int curZ = 0; curZ < tessellation; curZ++)
      for (int curX = 0; curX < tessellation; curX++)
      {
         unsigned int v0 = curZ * row + curX; // (x, z)
         unsigned int v1 = v0 + 1;            // (x + step, z)
         unsigned int v2 = v0 + row;          // (x, z - step)
         unsigned int v3 = v2 + 1;            // (x + step, z - step)

         gridFaces.insert(gridFaces.end(), { v0, v1, v2, v2, v1, v3 });
      }

   setVertices(gridVertices);
   setNormals(gridNormals);
   setTexCoords(gridTexCoords);
   setFaces(gridFaces);
}

/**
 * Draws the triangles with the material, the normals and the texture coordinates.
 * Triangles with an out-of-range index are skipped.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the mesh
 * @return always true
 */
bool ENG_API Eng::mesh::render(const glm::mat4 &C, const glm::mat4 &M)
{
   if (vertices.empty() || faces.empty())
      return true;

   glm::mat4 modelview = C * M;
   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(modelview));

   if (mat)
      mat->render();
   else
   {
      static material defaultMaterial("Default_Material");
      defaultMaterial.render();
   }

   if (normals.size() != vertices.size())
      computeNormals();

   bool hasUV = texCoords.size() == vertices.size();

   glBegin(GL_TRIANGLES);

   for (size_t i = 0; i + 2 < faces.size(); i += 3)
   {
      // Skip the whole triangle if one of its indices is out of range
      if (faces[i] >= vertices.size() || faces[i + 1] >= vertices.size() || faces[i + 2] >= vertices.size())
         continue;

      for (size_t k = 0; k < 3; k++)
      {
         unsigned int idx = faces[i + k];

         glNormal3fv(glm::value_ptr(normals[idx]));

         if (hasUV)
            glTexCoord2fv(glm::value_ptr(texCoords[idx]));

         glVertex3fv(glm::value_ptr(vertices[idx]));
      }
   }

   glEnd();

   return true;
}

/**
 * Draws only the triangles of the mesh (no material, normals or texture coordinates).
 * @param modelview modelview matrix to use
 */
void ENG_API Eng::mesh::renderGeometry(const glm::mat4 &modelview) const
{
   if (vertices.empty() || faces.empty())
      return;

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(modelview));

   glBegin(GL_TRIANGLES);
   for (size_t i = 0; i + 2 < faces.size(); i += 3)
   {
      // Skip the whole triangle if one of its indices is out of range
      if (faces[i] >= vertices.size() || faces[i + 1] >= vertices.size() || faces[i + 2] >= vertices.size())
         continue;

      for (size_t k = 0; k < 3; k++)
         glVertex3fv(glm::value_ptr(vertices[faces[i + k]]));
   }

   glEnd();
}

/**
 * Recomputes the axis-aligned bounding box of the vertices.
 */
void ENG_API Eng::mesh::updateBoundingBox()
{
   if (vertices.empty())
   {
      bboxMin = bboxMax = glm::vec3(0.0f);
      return;
   }

   bboxMin = bboxMax = vertices[0];

   for (const glm::vec3 &v : vertices)
   {
      bboxMin = glm::min(bboxMin, v);
      bboxMax = glm::max(bboxMax, v);
   }
}
