/**
 * @file		engine.cpp
 * @brief	Graphics engine main file
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */

#define _CRT_SECURE_NO_WARNINGS // for fopen/strcpy

#include "engine.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/packing.hpp>
#ifndef FREEGLUT_STATIC
#define FREEGLUT_STATIC
#endif
#include <GL/freeglut.h>
#include <FreeImage.h>
#include "ovo.h"
#include <filesystem>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <map>
#include <source_location>
#include <vector>

// key and mouse codes control
static_assert(Eng::KEY_F1 == GLUT_KEY_F1 && Eng::KEY_F12 == GLUT_KEY_F12, "function key codes differ from FreeGLUT");
static_assert(Eng::KEY_LEFT == GLUT_KEY_LEFT && Eng::KEY_INSERT == GLUT_KEY_INSERT, "special key codes differ from FreeGLUT");
static_assert(Eng::MOUSE_LEFT_BUTTON == GLUT_LEFT_BUTTON && Eng::MOUSE_RIGHT_BUTTON == GLUT_RIGHT_BUTTON, "mouse button codes differ from FreeGLUT");
static_assert(Eng::MOUSE_DOWN == GLUT_DOWN && Eng::MOUSE_UP == GLUT_UP, "mouse state codes differ from FreeGLUT");


// RESERVED

/**
 * @brief Base class reserved structure (PIMPL): holds the FreeGLUT/OpenGL state and the loaded scene.
 */
struct Eng::Base::Reserved
{
   // Flags and window:
   bool initFlag;             ///< true after a successful init()
   bool running;              ///< false once the window has been closed
   int windowId;              ///< FreeGLUT window ID
   int width;                 ///< window width in pixels
   int height;                ///< window height in pixels
   glm::vec3 backgroundColor; ///< color used to clear the window
   glm::mat4 ortho;           ///< projection in pixels used for the text
   int fps;                   ///< frames rendered during the last second
   int frames;                ///< frames rendered since the last timer tick

   // Shadows:
   bool shadows;              ///< true if the planar shadows are drawn
   float shadowHeight;        ///< height (y) of the plane that receives the shadows
   float shadowOffset;        ///< shadows are lifted above the plane by this amount to avoid z-fighting

   // Client callbacks:
   Eng::Base::KeyboardCallback keyboardFunc; ///< client keyboard callback 
   Eng::Base::SpecialCallback specialFunc;   ///< client special keys callback 
   Eng::Base::MouseCallback mouseFunc;       ///< client mouse buttons callback 
   Eng::Base::MotionCallback motionFunc;     ///< client mouse motion callback 

   // Created by load(), released by free():
   std::vector<std::unique_ptr<Eng::node>> loadedNodes;         ///< nodes of the loaded scene
   std::vector<std::unique_ptr<Eng::material>> loadedMaterials; ///< materials of the loaded scene
   std::map<std::string, Eng::material *> materialsByName;      ///< materials indexed by name, used to link the meshes

   std::vector<std::unique_ptr<Eng::texture>> loadedTextures;   ///< textures of the loaded scene
   std::map<std::string, Eng::texture *> texturesByName;        ///< textures indexed by file name
   std::string scenePath;                                       ///< folder of the OVO file, where the textures are searched

   /**
    * Constructor: no window, no callbacks, shadows off.
    */
   Reserved()
      : initFlag{ false }, running{ false }, windowId{ 0 }, width{ 1 }, height{ 1 },
      backgroundColor{ 0.0f, 0.0f, 0.0f }, ortho{ 1.0f }, fps{ 0 }, frames{ 0 },
      shadows{ false }, shadowHeight{ 0.0f }, shadowOffset{ 0.5f }, keyboardFunc{ nullptr }, specialFunc{ nullptr }, mouseFunc{ nullptr }, motionFunc{ nullptr }
   {
   }

   /**
    * Display callback: empty, the frame is drawn by the client loop.
    */
   static void displayCallback() {}

   /**
    * Window resize callback: stores the new size, updates the viewport and the projection used for the text.
    * @param width new window width in pixels
    * @param height new window height in pixels
    */
   static void reshapeCallback(int width, int height)
   {
      if (height == 0)
         height = 1;

      // Remember the window size
      Eng::Base &eng = Eng::Base::getInstance();
      eng.reserved->width = width;
      eng.reserved->height = height;

      glViewport(0, 0, width, height);

      eng.reserved->ortho = glm::ortho(0.0f, (float)width, 0.0f, (float)height, -1.0f, 1.0f); // origin in the bottom-left corner
   }

   /**
    * Keyboard callback: forwards the event to the client callback, if any.
    * @param key ASCII code of the key
    * @param mouseX mouse x position in pixels
    * @param mouseY mouse y position in pixels
    */
   static void keyboardCallback(unsigned char key, int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->keyboardFunc)
         eng.reserved->keyboardFunc(key, mouseX, mouseY);
   }

   /**
    * Special keys callback: forwards the event to the client callback, if any.
    * @param key code of the key (see Eng::Key)
    * @param mouseX mouse x position in pixels
    * @param mouseY mouse y position in pixels
    */
   static void specialCallback(int key, int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->specialFunc)
         eng.reserved->specialFunc(key, mouseX, mouseY);
   }

   /**
    * Mouse buttons callback: forwards the event to the client callback, if any.
    * @param button mouse button (see Eng::MouseButton)
    * @param state button state (see Eng::MouseState)
    * @param mouseX mouse x position in pixels
    * @param mouseY mouse y position in pixels
    */
   static void mouseCallback(int button, int state, int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->mouseFunc)
         eng.reserved->mouseFunc(button, state, mouseX, mouseY);
   }

   /**
    * Mouse motion callback: forwards the event to the client callback, if any.
    * @param mouseX mouse x position in pixels
    * @param mouseY mouse y position in pixels
    */
   static void motionCallback(int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->motionFunc)
         eng.reserved->motionFunc(mouseX, mouseY);
   }

   /**
    * Timer callback, called every second: stores the frames counted during the last second as FPS.
    * @param value unused
    */
   static void timerCallback(int value)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      eng.reserved->fps = eng.reserved->frames;
      eng.reserved->frames = 0;

      glutTimerFunc(1000, timerCallback, 0);
   }

   /**
    * Transforms the 8 corners of the local bounding box of a mesh and returns the world-space box.
    * @param m mesh
    * @param M world matrix of the mesh
    * @param wMin minimum corner in world coordinates (output)
    * @param wMax maximum corner in world coordinates (output)
    */
   static void worldBoundingBox(const Eng::mesh &m, const glm::mat4 &M, glm::vec3 &wMin, glm::vec3 &wMax)
   {
      const glm::vec3 &bMin = m.getBoundingBoxMin();
      const glm::vec3 &bMax = m.getBoundingBoxMax();

      wMin = wMax = glm::vec3(M * glm::vec4(bMin, 1.0f));

      for (int c = 1; c < 8; c++)
      {
         glm::vec3 corner((c & 1) ? bMax.x : bMin.x, (c & 2) ? bMax.y : bMin.y, (c & 4) ? bMax.z : bMin.z);

         glm::vec3 p = glm::vec3(M * glm::vec4(corner, 1.0f));
         wMin = glm::min(wMin, p);
         wMax = glm::max(wMax, p);
      }
   }

   /**
    * Tells whether a mesh has a height in world space (relative to its size): flat meshes cast no shadow.
    * @param m mesh
    * @param M world matrix of the mesh
    * @return true if the mesh casts a shadow
    */
   static bool castsShadow(const Eng::mesh &m, const glm::mat4 &M)
   {
      glm::vec3 wMin, wMax;

      worldBoundingBox(m, M, wMin, wMax);
      return wMax.y - wMin.y > 0.001f * glm::length(wMax - wMin);
   }

   /**
    * Draws the planar shadows: renders again the meshes of the list flattened onto the shadow plane, dark and unlit.
    * @param view view matrix (inverse of the camera world matrix)
    * @param lst list filled for the current frame
    */
   void renderShadows(const glm::mat4 &view, const Eng::list &lst)
   {
      // y is set to zero, then the result is moved onto the shadow plane
      glm::mat4 flatten = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, shadowHeight + shadowOffset, 0.0f));

      flatten = glm::scale(flatten, glm::vec3(1.1f, 0.0f, 1.1f));

      glDisable(GL_LIGHTING);
      glDisable(GL_TEXTURE_2D);
      glColor3f(0.05f, 0.05f, 0.05f);

      GLboolean culling = glIsEnabled(GL_CULL_FACE);
      glDisable(GL_CULL_FACE); // draw all the flattened triangles

      // draw shadows
      for (const auto &inst : lst.getInstances())
      {
         auto *m = dynamic_cast<Eng::mesh *>(inst.nodePtr);
         if (m && castsShadow(*m, inst.nodeWorldMatrix))
            m->renderGeometry(view * flatten * inst.nodeWorldMatrix);
      }

      if (culling)
         glEnable(GL_CULL_FACE);
      glEnable(GL_LIGHTING);
   }

   /**
    * Window close callback: releases the textures while the OpenGL context is still alive and stops the loop.
    */
   static void closeCallback()
   {
      Eng::Base &eng = Eng::Base::getInstance();

      // release OpenGL resources
      eng.reserved->releaseTextures();

      eng.reserved->running = false;
      eng.reserved->windowId = 0;
   }

   // OVO loading:
   Eng::node *recursiveLoad(const char *buffer, unsigned int size, unsigned int &position);
   void loadMaterial(const char *data);
   Eng::node *loadNode(unsigned int chunkId, const char *data, unsigned int &children);
   Eng::texture *loadTexture(const std::string &textureName);
   void releaseTextures();
};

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
 * Constructor (private: the engine is a singleton).
 */
ENG_API Eng::Base::Base() : reserved(std::make_unique<Eng::Base::Reserved>())
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}

/**
 * Destructor.
 */
ENG_API Eng::Base::~Base()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}

/**
 * Gets a reference to the singleton instance
 * @return reference to the singleton instance
 */
Eng::Base ENG_API &Eng::Base::getInstance()
{
   static Base instance;
   return instance;
}

/**
 * Creates the window and the OpenGL context, registers the callbacks and sets the default
 * OpenGL state (depth test, lighting, back-face culling); also initializes FreeImage.
 * @param title title of the window
 * @param width width of the window in pixels
 * @param height height of the window in pixels
 * @return true on success, false if already initialized or if the window cannot be created
 */
bool ENG_API Eng::Base::init(const char *title, int width, int height)
{
   if (reserved->initFlag)
   {
      std::cout << "ERROR: engine already initialized" << std::endl;
      return false;
   }

   int argc = 1;
   char programName[] = "engine";
   char *argv[] = { programName, nullptr };

   glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
   glutInitWindowPosition(100, 100);
   glutInitWindowSize(width, height);
   glutInit(&argc, argv);
   glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);

   reserved->windowId = glutCreateWindow(title);
   if (reserved->windowId <= 0)
   {
      std::cout << "ERROR: unable to create the window" << std::endl;
      return false;
   }

   glutDisplayFunc(Reserved::displayCallback);
   glutReshapeFunc(Reserved::reshapeCallback);
   glutKeyboardFunc(Reserved::keyboardCallback);
   glutSpecialFunc(Reserved::specialCallback);
   glutMouseFunc(Reserved::mouseCallback);
   glutMotionFunc(Reserved::motionCallback);
   glutCloseFunc(Reserved::closeCallback);
   glutTimerFunc(1000, Reserved::timerCallback, 0);

   glEnable(GL_DEPTH_TEST);
   glEnable(GL_LIGHTING);
   glEnable(GL_NORMALIZE);
   glLightModelf(GL_LIGHT_MODEL_LOCAL_VIEWER, 1.0f);
   glShadeModel(GL_SMOOTH);

   // Back-face culling on by default
   glFrontFace(GL_CCW);
   glCullFace(GL_BACK);
   glEnable(GL_CULL_FACE);

   Reserved::reshapeCallback(width, height);

   std::cout << "OpenGL context" << std::endl;
   std::cout << "   version  . . : " << glGetString(GL_VERSION) << std::endl;
   std::cout << "   vendor . . . : " << glGetString(GL_VENDOR) << std::endl;
   std::cout << "   renderer . . : " << glGetString(GL_RENDERER) << std::endl;
   std::cout << "[>] " << LIB_NAME << " initialized" << std::endl;

   FreeImage_Initialise();

   reserved->initFlag = true;
   reserved->running = true;
   return true;
}

/**
 * Releases the loaded scene (nodes, materials, textures), destroys the window and deinitializes FreeImage.
 * @return true on success, false if the engine was not initialized
 */
bool ENG_API Eng::Base::free()
{
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return false;
   }

   // Release the loaded scene
   reserved->releaseTextures();
   reserved->loadedNodes.clear();
   reserved->loadedMaterials.clear();
   reserved->materialsByName.clear();

   if (reserved->windowId != 0)
      glutDestroyWindow(reserved->windowId);
   reserved->windowId = 0;

   FreeImage_DeInitialise();

   std::cout << "[<] " << LIB_NAME << " deinitialized" << std::endl;
   reserved->initFlag = false;
   reserved->running = false;
   return true;
}

/**
 * Tells whether the window is still open.
 * @return false once the window has been closed
 */
bool ENG_API Eng::Base::isRunning()
{
   return reserved->running;
}

/**
 * Clears the color and depth buffers with the background color.
 */
void ENG_API Eng::Base::clearWindow()
{
   glClearColor(reserved->backgroundColor.r, reserved->backgroundColor.g, reserved->backgroundColor.b, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

/**
 * Shows the rendered frame and processes the pending window events.
 */
void ENG_API Eng::Base::swapBuffers()
{
   reserved->frames++;
   glutSwapBuffers();
   glutMainLoopEvent();
}

/**
 * Sets the function called when a key is pressed.
 * @param callback client function (nullptr to remove it)
 */
void ENG_API Eng::Base::setKeyboardCallback(KeyboardCallback callback)
{
   reserved->keyboardFunc = callback;
}

/**
 * Sets the function called when a special key (arrows, function keys, ...) is pressed.
 * @param callback client function (nullptr to remove it)
 */
void ENG_API Eng::Base::setSpecialCallback(SpecialCallback callback)
{
   reserved->specialFunc = callback;
}

/**
 * Sets the function called when a mouse button is pressed or released, or the wheel is used.
 * @param callback client function (nullptr to remove it)
 */
void ENG_API Eng::Base::setMouseCallback(MouseCallback callback)
{
   reserved->mouseFunc = callback;
}

/**
 * Sets the function called when the mouse moves with a button pressed.
 * @param callback client function (nullptr to remove it)
 */
void ENG_API Eng::Base::setMotionCallback(MotionCallback callback)
{
   reserved->motionFunc = callback;
}

/**
 * Sets the color used to clear the window.
 * @param color background color (RGB)
 */
void ENG_API Eng::Base::setBackgroundColor(const glm::vec3 &color)
{
   reserved->backgroundColor = color;
}

/**
 * Applies a minification/magnification filter to all the loaded textures.
 * @param filter filter to use
 */
void ENG_API Eng::Base::setTextureFiltering(texture::Filter filter)
{
   for (auto &tex : reserved->loadedTextures)
      tex->setFiltering(filter);
}

/**
 * Enables or disables anisotropic filtering on all the loaded textures.
 * @param enabled true to enable anisotropic filtering
 */
void ENG_API Eng::Base::setAnisotropicFiltering(bool enabled)
{
   for (auto &tex : reserved->loadedTextures)
      tex->setAnisotropic(enabled);
}

/**
 * Enables or disables wireframe renderin.
 * @param enabled true for wireframe, false for filled polygons
 */
void ENG_API Eng::Base::setWireframe(bool enabled)
{
   glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
}

/**
 * Switches between flat shading and Gouraud shading.
 * @param enabled true for flat shading, false for Gouraud shading
 */
void ENG_API Eng::Base::setFlatShading(bool enabled)
{
   glShadeModel(enabled ? GL_FLAT : GL_SMOOTH);
}

/**
 * Enables or disables back-face culling.
 * @param enabled true to cull the back faces
 */
void ENG_API Eng::Base::setFaceCulling(bool enabled)
{
   enabled ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE);
}

/**
 * Enables or disables the planar shadows cast by the meshes onto the shadow plane.
 * @param enabled true to draw the shadows
 */
void ENG_API Eng::Base::setShadows(bool enabled)
{
   reserved->shadows = enabled;
}

/**
 * Sets the horizontal plane that receives the shadows.
 * @param height height (y) of the plane
 * @param offset distance of the shadows above the plane, to avoid z-fighting
 */
void ENG_API Eng::Base::setShadowPlane(float height, float offset)
{
   reserved->shadowHeight = height;
   reserved->shadowOffset = offset;
}

/**
 * Gets the frame rate.
 * @return number of frames rendered during the last second
 */
int ENG_API Eng::Base::getFps() const
{
   return reserved->fps;
}

/**
 * Writes a line of 2D text on top of the rendered scene.
 * Must be called after render() and before swapBuffers().
 * @param x horizontal position in pixels (from the left border)
 * @param y vertical position in pixels (from the bottom border)
 * @param text text to write
 * @param color text color
 */
void ENG_API Eng::Base::renderText(float x, float y, const std::string &text, const glm::vec3 &color)
{
   // Set orthographic projection
   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(reserved->ortho));

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(glm::mat4(1.0f)));

   glDisable(GL_LIGHTING);
   glDisable(GL_DEPTH_TEST);
   glDisable(GL_TEXTURE_2D);

   glColor3f(color.r, color.g, color.b);
   glRasterPos2f(x, y);
   glutBitmapString(GLUT_BITMAP_8_BY_13, (const unsigned char *)text.c_str());

   glEnable(GL_LIGHTING);
   glEnable(GL_DEPTH_TEST);
}

/**
 * Renders a list with a camera: adapts the projection to the window, renders the list with the
 * view matrix of the camera and, if enabled, draws the planar shadows.
 * @param cam camera to use
 * @param lst list filled for the current frame
 * @return true on success
 */
bool ENG_API Eng::Base::render(camera &cam, list &lst)
{
   // Keep the projection aspect ratio in sync with the window size
   cam.setViewportAspect((float)reserved->width / (float)reserved->height);

   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(cam.getProjection()));

   glMatrixMode(GL_MODELVIEW);
   glm::mat4 view = cam.getViewMatrix();
   bool result = lst.render(view);

   if (reserved->shadows)
      reserved->renderShadows(view, lst);

   return result;

}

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

/**
 * Computes the axis-aligned bounding box of a scene graph in world coordinates,
 * from the bounding boxes of all its meshes.
 * @param root root node of the scene
 * @param bboxMin minimum corner (output)
 * @param bboxMax maximum corner (output)
 * @return false if the scene contains no mesh with vertices
 */
bool ENG_API Eng::Base::getBoundingBox(node *root, glm::vec3 &bboxMin, glm::vec3 &bboxMax)
{
   // Same visit used for rendering, to get the world matrices
   Eng::list visit("BoundingBoxList");
   visit.pass(root);

   bool found = false;
   for (const auto &inst : visit.getInstances())
   {
      auto *m = dynamic_cast<Eng::mesh *>(inst.nodePtr);
      if (!m || m->getVertices().empty())
         continue;

      glm::vec3 meshMin, meshMax;
      Reserved::worldBoundingBox(*m, inst.nodeWorldMatrix, meshMin, meshMax);

      bboxMin = found ? glm::min(bboxMin, meshMin) : meshMin;
      bboxMax = found ? glm::max(bboxMax, meshMax) : meshMax;

      found = true;
   }

   return found;
}
