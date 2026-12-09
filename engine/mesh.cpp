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

ENG_API Eng::mesh::mesh(const std::string &name)
   : node(name), mat{ nullptr }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

ENG_API Eng::mesh::~mesh()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif
}

void ENG_API Eng::mesh::setMaterial(material *mat) { this->mat = mat; }
Eng::material ENG_API *Eng::mesh::getMaterial() const { return mat; }

void ENG_API Eng::mesh::setVertices(const std::vector<glm::vec3> &vertices) { this->vertices = vertices; updateBoundingBox(); }
void ENG_API Eng::mesh::setFaces(const std::vector<unsigned int> &faces) { this->faces = faces; }
const std::vector<glm::vec3> ENG_API &Eng::mesh::getVertices() const { return vertices; }
const std::vector<unsigned int> ENG_API &Eng::mesh::getFaces() const { return faces; }
void ENG_API Eng::mesh::setNormals(const std::vector<glm::vec3> &normals) { this->normals = normals; }
void ENG_API Eng::mesh::setTexCoords(const std::vector<glm::vec2> &texCoords) { this->texCoords = texCoords; }
const std::vector<glm::vec3> ENG_API &Eng::mesh::getNormals() const { return normals; }
const std::vector<glm::vec2> ENG_API &Eng::mesh::getTexCoords() const { return texCoords; }

const glm::vec3 ENG_API &Eng::mesh::getBoundingBoxMin() const { return bboxMin; }
const glm::vec3 ENG_API &Eng::mesh::getBoundingBoxMax() const { return bboxMax; }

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

void ENG_API Eng::mesh::makeCube(float size)
{
   float h = size * 0.5f;

   vertices = {
      { -h, -h,  h }, {  h, -h,  h }, {  h,  h,  h }, { -h,  h,  h },
      { -h, -h, -h }, { -h,  h, -h }, {  h,  h, -h }, {  h, -h, -h },
      { -h,  h, -h }, { -h,  h,  h }, {  h,  h,  h }, {  h,  h, -h },
      { -h, -h, -h }, {  h, -h, -h }, {  h, -h,  h }, { -h, -h,  h },
      {  h, -h, -h }, {  h,  h, -h }, {  h,  h,  h }, {  h, -h,  h },
      { -h, -h, -h }, { -h, -h,  h }, { -h,  h,  h }, { -h,  h, -h }
   };

   faces = {
      0, 1, 2,  0, 2, 3,
      4, 5, 6,  4, 6, 7,
      8, 9, 10,  8, 10, 11,
      12, 13, 14, 12, 14, 15,
      16, 17, 18, 16, 18, 19,
      20, 21, 22, 20, 22, 23
   };

   // One normal per face (vertices are not shared between faces -> edges stay sharp)
   normals.clear();
   const glm::vec3 faceNormals[6] = {
      { 0,  0,  1 },{ 0,  0, -1 },{ 0,  1,  0 },
      { 0, -1,  0 },{ 1,  0,  0 },{ -1,  0,  0 }
   };

   for (const glm::vec3 &n : faceNormals)
      normals.insert(normals.end(), 4, n);

   // Each face maps the whole texture
   texCoords = {
      { 0, 0 },{ 1, 0 },{ 1, 1 },{ 0, 1 },
      { 1, 0 },{ 1, 1 },{ 0, 1 },{ 0, 0 },
      { 0, 0 },{ 0, 1 },{ 1, 1 },{ 1, 0 },
      { 0, 0 },{ 1, 0 },{ 1, 1 },{ 0, 1 },
      { 1, 0 },{ 1, 1 },{ 0, 1 },{ 0, 0 },
      { 0, 0 },{ 1, 0 },{ 1, 1 },{ 0, 1 }
   };

   updateBoundingBox();
}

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
