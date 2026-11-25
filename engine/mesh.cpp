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

   glBegin(GL_TRIANGLES);
   for (size_t i = 0; i + 2 < faces.size(); i += 3)
   {
      unsigned int idx0 = faces[i];
      unsigned int idx1 = faces[i + 1];
      unsigned int idx2 = faces[i + 2];

      if (idx0 < vertices.size() && idx1 < vertices.size() && idx2 < vertices.size())
      {
         const glm::vec3 &v0 = vertices[idx0];
         const glm::vec3 &v1 = vertices[idx1];
         const glm::vec3 &v2 = vertices[idx2];

         glm::vec3 normal = glm::normalize(glm::cross(v1 - v0, v2 - v0));
         glNormal3fv(glm::value_ptr(normal));

         glVertex3fv(glm::value_ptr(v0));
         glVertex3fv(glm::value_ptr(v1));
         glVertex3fv(glm::value_ptr(v2));
      }
   }
   glEnd();

   return true;
}
