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

ENG_API Eng::mesh::mesh(mesh &&other) noexcept
   : node(std::move(other)),
     vertices{ std::move(other.vertices) },
     faces{ std::move(other.faces) },
     normals { std::move(other.normals) }, 
     texCoords{ std::move(other.texCoords) },
     mat{ other.mat }
{
   other.mat = nullptr;
}

Eng::mesh ENG_API &Eng::mesh::operator=(mesh &&other) noexcept
{
   if (this != &other)
   {
      node::operator=(std::move(other));
      vertices = std::move(other.vertices);
      faces = std::move(other.faces);
      normals = std::move(other.normals);
      texCoords = std::move(other.texCoords); 
      mat = other.mat;

      other.mat = nullptr;
   }
   return *this;
}

void ENG_API Eng::mesh::setMaterial(material *mat) { this->mat = mat; }
Eng::material ENG_API *Eng::mesh::getMaterial() const { return mat; }

void ENG_API Eng::mesh::setVertices(const std::vector<glm::vec3> &vertices) { this->vertices = vertices; }
void ENG_API Eng::mesh::setFaces(const std::vector<unsigned int> &faces) { this->faces = faces; }
const std::vector<glm::vec3> ENG_API &Eng::mesh::getVertices() const { return vertices; }
const std::vector<unsigned int> ENG_API &Eng::mesh::getFaces() const { return faces; }
void ENG_API Eng::mesh::setNormals(const std::vector<glm::vec3>& normals) { this->normals = normals; }
void ENG_API Eng::mesh::setTexCoords(const std::vector<glm::vec2>& texCoords) { this->texCoords = texCoords; }
const std::vector<glm::vec3> ENG_API& Eng::mesh::getNormals() const { return normals; }
const std::vector<glm::vec2> ENG_API& Eng::mesh::getTexCoords() const { return texCoords; }

void ENG_API Eng::mesh::computeNormals()
{
    normals.assign(vertices.size(), glm::vec3(0.0f));

    for (size_t i = 0; i + 2 < faces.size(); i += 3)
    {
        unsigned int i0 = faces[i], i1 = faces[i + 1], i2 = faces[i + 2];
        if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size())
            continue;

        // The cross product length is proportional to the face area: larger faces weigh more
        glm::vec3 n = glm::cross(vertices[i1] - vertices[i0], vertices[i2] - vertices[i0]);
        normals[i0] += n;
        normals[i1] += n;
        normals[i2] += n;
    }

    for (glm::vec3& n : normals)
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
   for (const glm::vec3& n : faceNormals)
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
}

bool ENG_API Eng::mesh::render(const glm::mat4 &C, const glm::mat4 &M)
{
   glm::mat4 modelview = C * M;
   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(modelview));

   if (mat)
      mat->render();

   if (vertices.empty())
      makeCube(2.0f);

   if (normals.size() != vertices.size())
       computeNormals();

   glEnableClientState(GL_VERTEX_ARRAY);
   glVertexPointer(3, GL_FLOAT, 0, vertices.data());

   glEnableClientState(GL_NORMAL_ARRAY);
   glNormalPointer(GL_FLOAT, 0, normals.data());

   bool hasUV = texCoords.size() == vertices.size();
   if (hasUV)
   {
       glEnableClientState(GL_TEXTURE_COORD_ARRAY);
       glTexCoordPointer(2, GL_FLOAT, 0, texCoords.data());
   }

   glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(faces.size() - faces.size() % 3), GL_UNSIGNED_INT, faces.data());

   if (hasUV)
       glDisableClientState(GL_TEXTURE_COORD_ARRAY);
   glDisableClientState(GL_NORMAL_ARRAY);
   glDisableClientState(GL_VERTEX_ARRAY);

   return true;
}
