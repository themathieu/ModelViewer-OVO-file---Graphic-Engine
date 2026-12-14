/**
 * @file		ovoloader.cpp
 * @brief	OVO scene loader of the engine
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */

#define _CRT_SECURE_NO_WARNINGS // for fopen/strcpy

#include "reserved.h"
#include <glm/gtc/packing.hpp>
#include "ovo.h"
#include <filesystem>
#include <cstdio>
#include <cstring>
#include <iostream>


// RESERVED

/**
 * Parses the chunk at the current position and, if it is a node, recursively loads its children.
 * @param buffer content of the whole OVO file
 * @param size size of the buffer in bytes
 * @param position current position in the buffer, moved past the parsed chunks
 * @return the loaded node, or nullptr if the chunk is not a node (or on error)
 */
Eng::node *Eng::Base::Reserved::recursiveLoad(const char *buffer, unsigned int size, unsigned int &position)
{
   if (position + sizeof(unsigned int) * 2 > size)
   {
      position = size;
      return nullptr;
   }

   unsigned int chunkId, chunkSize;
   memcpy(&chunkId, buffer + position, sizeof(unsigned int));
   position += sizeof(unsigned int);
   memcpy(&chunkSize, buffer + position, sizeof(unsigned int));
   position += sizeof(unsigned int);

   if (position + chunkSize > size)
   {
      position = size;
      return nullptr;
   }

   // Extract chunk information:
   unsigned int nrOfChildren = 0;
   Eng::node *thisNode = nullptr;

   if ((OvObject::Type)chunkId == OvObject::Type::MATERIAL)
      loadMaterial(buffer + position);
   else
      thisNode = loadNode(chunkId, buffer + position, nrOfChildren);

   position += chunkSize;

   // Recursive when child nodes are available
   if (thisNode && nrOfChildren)
      while (thisNode->getNumberOfChildren() < nrOfChildren && position < size)
      {
         Eng::node *childNode = recursiveLoad(buffer, size, position);
         if (childNode)
            thisNode->addChild(childNode);
      }

   return thisNode;
}

/**
 * Creates an engine material from a material chunk, converting its PBR properties to the fixed-function model.
 * @param data data of the material chunk
 */
void Eng::Base::Reserved::loadMaterial(const char *data)
{
   unsigned int position = 0;

   // Material name
   char materialName[FILENAME_MAX];
   strcpy(materialName, data + position);
   position += (unsigned int)strlen(materialName) + 1;

   // Emission and albedo colors
   glm::vec3 emission, albedo;
   memcpy(&emission, data + position, sizeof(glm::vec3));
   position += sizeof(glm::vec3);
   memcpy(&albedo, data + position, sizeof(glm::vec3));
   position += sizeof(glm::vec3);

   // Roughness factor
   float roughness;
   memcpy(&roughness, data + position, sizeof(float));
   position += sizeof(float);

   // Metalness factor (not used)
   position += sizeof(float);

   // Transparency factor
   float alpha;
   memcpy(&alpha, data + position, sizeof(float));
   position += sizeof(float);

   // Texture file name
   char textureName[FILENAME_MAX];
   strcpy(textureName, data + position);
   position += (unsigned int)strlen(textureName) + 1;

   // PBR properties approximation using Blinn-Phong model
   auto mat = std::make_unique<Eng::material>(materialName);
   mat->setEmission(glm::vec4(emission, 1.0f));
   mat->setAmbient(glm::vec4(albedo * 0.2f, 1.0f));
   mat->setDiffuse(glm::vec4(albedo * 0.6f, alpha));
   mat->setSpecular(glm::vec4(albedo * 0.4f, 1.0f));
   mat->setShininess((1.0f - glm::sqrt(roughness)) * 128.0f);

   if (strcmp(textureName, "[none]") != 0)
      mat->setTexture(loadTexture(textureName));

   materialsByName[materialName] = mat.get();
   loadedMaterials.push_back(std::move(mat));
}

/**
 * Loads a texture from the scene folder; a texture already loaded is reused.
 * @param textureName file name of the texture
 * @return the texture, or nullptr if it cannot be loaded
 */
Eng::texture *Eng::Base::Reserved::loadTexture(const std::string &textureName)
{
   auto it = texturesByName.find(textureName);
   if (it != texturesByName.end())
      return it->second;

   std::string fullPath = (std::filesystem::path(scenePath) / textureName).string();
   auto tex = std::make_unique<Eng::texture>(textureName);

   if (!tex->loadFromFile(fullPath))
   {
      std::cout << "WARNING: texture '" << fullPath << "' not loaded" << std::endl;
      return nullptr;
   }

   Eng::texture *result = tex.get();
   texturesByName[textureName] = result;
   loadedTextures.push_back(std::move(tex));
   return result;
}

/**
 * Detaches the textures from the materials and deletes them.
 */
void Eng::Base::Reserved::releaseTextures()
{
   for (auto &mat : loadedMaterials)
      mat->setTexture(nullptr);

   texturesByName.clear();
   loadedTextures.clear();
}

/**
 * Creates an engine node from a chunk of the scene graph.
 * @param chunkId type of the chunk
 * @param data data of the chunk
 * @param children number of children of the node (output)
 * @return the new node, or nullptr if the chunk is not a node
 */
Eng::node *Eng::Base::Reserved::loadNode(unsigned int chunkId, const char *data, unsigned int &children)
{
   unsigned int position = 0;
   children = 0;

   switch ((OvObject::Type)chunkId)
   {
   case OvObject::Type::NODE:
   case OvObject::Type::BONE:
   {
      // Node name
      char nodeName[FILENAME_MAX];
      strcpy(nodeName, data + position);
      position += (unsigned int)strlen(nodeName) + 1;

      // Node matrix
      glm::mat4 matrix;
      memcpy(&matrix, data + position, sizeof(glm::mat4));
      position += sizeof(glm::mat4);

      // Nr. of children nodes
      memcpy(&children, data + position, sizeof(unsigned int));
      position += sizeof(unsigned int);

      auto n = std::make_unique<Eng::node>(nodeName);
      n->setMatrix(matrix);
      Eng::node *result = n.get();
      loadedNodes.push_back(std::move(n));
      return result;
   }

   case OvObject::Type::MESH:
   case OvObject::Type::SKINNED:
   {
      // Mesh name
      char meshName[FILENAME_MAX];
      strcpy(meshName, data + position);
      position += (unsigned int)strlen(meshName) + 1;

      // Mesh matrix
      glm::mat4 matrix;
      memcpy(&matrix, data + position, sizeof(glm::mat4));
      position += sizeof(glm::mat4);

      // Mesh nr. of children nodes
      memcpy(&children, data + position, sizeof(unsigned int));
      position += sizeof(unsigned int);

      // Optional target node (not used)
      position += (unsigned int)strlen(data + position) + 1;

      // Mesh subtype (not used)
      position += sizeof(unsigned char);

      // Material name
      char materialName[FILENAME_MAX];
      strcpy(materialName, data + position);
      position += (unsigned int)strlen(materialName) + 1;

      // Bounding sphere radius and bounding box (not used)
      position += sizeof(float) + sizeof(glm::vec3) * 2;

      // Optional physics properties (skipped)
      unsigned char hasPhysics;
      memcpy(&hasPhysics, data + position, sizeof(unsigned char));
      position += sizeof(unsigned char);
      if (hasPhysics)
      {
         OvMesh::PhysProps mp;
         memcpy(&mp, data + position, sizeof(OvMesh::PhysProps));
         position += sizeof(OvMesh::PhysProps);

         // Custom hulls
         for (unsigned int c = 0; c < mp.nrOfHulls; c++)
         {
            unsigned int nrOfVertices, nrOfFaces;
            memcpy(&nrOfVertices, data + position, sizeof(unsigned int));
            position += sizeof(unsigned int);
            memcpy(&nrOfFaces, data + position, sizeof(unsigned int));
            position += sizeof(unsigned int);

            // Centroid, vertices and faces
            position += sizeof(glm::vec3);
            position += nrOfVertices * sizeof(glm::vec3);
            position += nrOfFaces * sizeof(unsigned int) * 3;
         }
      }

      // Number of LODs: only the first level is loaded
      unsigned int LODs;
      memcpy(&LODs, data + position, sizeof(unsigned int));
      position += sizeof(unsigned int);

      std::vector<glm::vec3> vertices, normals;
      std::vector<glm::vec2> texCoords;
      std::vector<unsigned int> faces;
      if (LODs > 0)
      {
         // Number of vertices and faces
         unsigned int nrOfVertices, nrOfFaces;
         memcpy(&nrOfVertices, data + position, sizeof(unsigned int));
         position += sizeof(unsigned int);
         memcpy(&nrOfFaces, data + position, sizeof(unsigned int));
         position += sizeof(unsigned int);

         for (unsigned int c = 0; c < nrOfVertices; c++)
         {
            // Vertex coords
            glm::vec3 vertex;
            memcpy(&vertex, data + position, sizeof(glm::vec3));
            position += sizeof(glm::vec3);
            vertices.push_back(vertex);

            // Vertex normal
            unsigned int normalData;
            memcpy(&normalData, data + position, sizeof(unsigned int));
            position += sizeof(unsigned int);
            normals.push_back(glm::vec3(glm::unpackSnorm3x10_1x2(normalData)));

            // Texture coordinates
            unsigned int textureData;
            memcpy(&textureData, data + position, sizeof(unsigned int));
            position += sizeof(unsigned int);
            texCoords.push_back(glm::unpackHalf2x16(textureData));

            // Tangent vector (not used)
            position += sizeof(unsigned int);
         }

         // Faces
         for (unsigned int c = 0; c < nrOfFaces; c++)
         {
            unsigned int face[3];
            memcpy(face, data + position, sizeof(unsigned int) * 3);
            position += sizeof(unsigned int) * 3;
            faces.push_back(face[0]);
            faces.push_back(face[1]);
            faces.push_back(face[2]);
         }
      }

      auto m = std::make_unique<Eng::mesh>(meshName);
      m->setMatrix(matrix);
      m->setVertices(vertices);
      m->setNormals(normals);
      m->setTexCoords(texCoords);
      m->setFaces(faces);

      auto it = materialsByName.find(materialName);
      if (it != materialsByName.end())
         m->setMaterial(it->second);

      Eng::node *result = m.get();
      loadedNodes.push_back(std::move(m));
      return result;
   }

   case OvObject::Type::LIGHT:
   {
      // Light name
      char lightName[FILENAME_MAX];
      strcpy(lightName, data + position);
      position += (unsigned int)strlen(lightName) + 1;

      // Light matrix
      glm::mat4 matrix;
      memcpy(&matrix, data + position, sizeof(glm::mat4));
      position += sizeof(glm::mat4);

      // Number of children nodes
      memcpy(&children, data + position, sizeof(unsigned int));
      position += sizeof(unsigned int);

      // Optional target node name (not used)
      position += (unsigned int)strlen(data + position) + 1;

      // Light subtype
      unsigned char subtype;
      memcpy(&subtype, data + position, sizeof(unsigned char));
      position += sizeof(unsigned char);

      // Light color
      glm::vec3 color;
      memcpy(&color, data + position, sizeof(glm::vec3));
      position += sizeof(glm::vec3);

      // Influence radius (not used)
      position += sizeof(float);

      // Direction
      glm::vec3 direction;
      memcpy(&direction, data + position, sizeof(glm::vec3));
      position += sizeof(glm::vec3);

      // Cutoff
      float cutoff;
      memcpy(&cutoff, data + position, sizeof(float));
      position += sizeof(float);

      // Exponent
      float spotExponent;
      memcpy(&spotExponent, data + position, sizeof(float));
      position += sizeof(float);

      // Cast shadow and volumetric flags follow (not used)

      std::unique_ptr<Eng::light> l;
      switch ((OvLight::Subtype)subtype)
      {
      case OvLight::Subtype::DIRECTIONAL:
      {
         auto d = std::make_unique<Eng::directional_light>(lightName);
         d->setDirection(direction);
         l = std::move(d);
         break;
      }

      case OvLight::Subtype::SPOT:
      {
         auto s = std::make_unique<Eng::spot_light>(lightName);
         s->setDirection(direction);
         s->setCutoff(cutoff > 90.0f ? 90.0f : cutoff); // cutoff must be in [0, 90]
         s->setExponent(spotExponent);
         l = std::move(s);
         break;
      }

      case OvLight::Subtype::OMNI:
         l = std::make_unique<Eng::omni_light>(lightName);
         break;

      default:
         // fall back to an omni light
         std::cout << "WARNING: unknown light type for '" << lightName << "', using an omni light" << std::endl;
         l = std::make_unique<Eng::omni_light>(lightName);
         break;
      }

      l->setMatrix(matrix);
      l->setDiffuse(glm::vec4(color, 1.0f));
      l->setSpecular(glm::vec4(color, 1.0f));

      Eng::node *result = l.get();
      loadedNodes.push_back(std::move(l));
      return result;
   }

   default:
      return nullptr;
   }
}

// BASE

/**
 * Loads a whole scene from an OVO file. Textures are searched in the folder of the file.
 * The loaded objects belong to the engine and are released by free().
 * @param filename path of the OVO file
 * @return the root node of the scene graph, or nullptr on error
 */
Eng::node ENG_API *Eng::Base::load(const std::string &filename)
{
   FILE *dat = fopen(filename.c_str(), "rb");

   if (dat == nullptr)
   {
      std::cout << "ERROR: unable to open file '" << filename << "'" << std::endl;
      return nullptr;
   }

   // copy the whole file content into memory
   fseek(dat, 0, SEEK_END);
   unsigned int size = (unsigned int)ftell(dat);
   fseek(dat, 0, SEEK_SET);
   char *buffer = new char[size];

   if (fread(buffer, sizeof(char), size, dat) != size)
   {
      std::cout << "ERROR: unable to read from file '" << filename << "'" << std::endl;
      fclose(dat);
      delete[] buffer;
      return nullptr;
   }

   fclose(dat);

   // Parse chunks and build the scene graph
   reserved->materialsByName.clear(); // to prevent multiple filenames in the map
   reserved->texturesByName.clear();
   reserved->scenePath = std::filesystem::path(filename).parent_path().string();
   Eng::node *root = nullptr;
   unsigned int position = 0;

   while (position < size)
   {
      Eng::node *n = reserved->recursiveLoad(buffer, size, position);

      if (n == nullptr)
         continue;

      if (root == nullptr)
         root = n;
      else
         root->addChild(n);
   }

   delete[] buffer;

   if (root == nullptr)
   {
      std::cout << "ERROR: no scene graph found in file '" << filename << "'" << std::endl;
      return nullptr;
   }

   std::cout << "[>] scene loaded: " << filename << std::endl;
   return root;
}
