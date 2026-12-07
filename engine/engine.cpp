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

 // OVO
namespace {

   /** Chunk ids of the OVO file format */
   class OvObject
   {
   public:
      enum class Type : int
      {
         // Foundation types:
         OBJECT = 0,
         NODE,
         OBJECT2D,
         OBJECT3D,
         LIST,

         // Derived classes:
         BUFFER,
         SHADER,
         TEXTURE,
         FILTER,
         MATERIAL,
         FBO,
         QUAD,
         BOX,
         SKYBOX,
         FONT,
         CAMERA,
         LIGHT,
         BONE,
         MESH,
         SKINNED,
         INSTANCED,
         PIPELINE,
         EMITTER,

         // Animation type:
         ANIM,

         // Physics related:
         PHYSICS,

         // Terminator:
         LAST,
      };
   };

   /** Light subtypes of the OVO file format */
   class OvLight
   {
   public:
      enum class Subtype : int
      {
         // Foundation types:
         OMNI = 0,
         DIRECTIONAL,
         SPOT,

         // Terminator:
         LAST,
      };
   };

   /** Mesh physics properties, as stored in the file */
   struct PhysProps
   {
      unsigned char type;
      unsigned char contCollisionDetection;
      unsigned char collideWithRBodies;
      unsigned char hullType;

      // Vector data
      glm::vec3 massCenter;

      // Mesh properties
      float mass;
      float staticFriction;
      float dynamicFriction;
      float bounciness;
      float linearDamping;
      float angularDamping;
      unsigned int nrOfHulls;
      unsigned int _pad;

      void *physObj;
      void *hull;
   };
} // end of anonymous namespace

// RESERVED
struct Eng::Base::Reserved
{
   bool initFlag;
   bool running;
   int windowId;
   int width;
   int height;
   glm::vec3 backgroundColor;
   glm::mat4 ortho; // used for text
   int fps;
   int frames;
   bool shadows;
   float shadowHeight;

   static constexpr float SHADOW_OFFSET = 0.5f; // shadows are lifted above the plane to avoid z-fighting

   Eng::Base::KeyboardCallback keyboardFunc;
   Eng::Base::SpecialCallback specialFunc;
   Eng::Base::MouseCallback mouseFunc;
   Eng::Base::MotionCallback motionFunc;

   // Created by load(), released by free()
   std::vector<std::unique_ptr<Eng::node>> loadedNodes;
   std::vector<std::unique_ptr<Eng::material>> loadedMaterials;
   std::map<std::string, Eng::material *> materialsByName;

   std::vector<std::unique_ptr<Eng::texture>> loadedTextures;
   std::map<std::string, Eng::texture *> texturesByName;
   std::string scenePath; // folder of OVO file, with textures

   Reserved()
      : initFlag{ false }, running{ false }, windowId{ 0 }, width{ 1 }, height{ 1 },
      backgroundColor{ 0.0f, 0.0f, 0.0f }, ortho{ 1.0f }, fps{ 0 }, frames{ 0 },
      shadows{ false }, shadowHeight{ 0.0f }, keyboardFunc{ nullptr }, specialFunc{ nullptr }, mouseFunc{ nullptr }, motionFunc{ nullptr }
   {
   }

   static void displayCallback() {}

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

   static void keyboardCallback(unsigned char key, int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->keyboardFunc)
         eng.reserved->keyboardFunc(key, mouseX, mouseY);
   }

   static void specialCallback(int key, int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->specialFunc)
         eng.reserved->specialFunc(key, mouseX, mouseY);
   }

   static void mouseCallback(int button, int state, int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->mouseFunc)
         eng.reserved->mouseFunc(button, state, mouseX, mouseY);
   }

   static void motionCallback(int mouseX, int mouseY)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->motionFunc)
         eng.reserved->motionFunc(mouseX, mouseY);
   }

   static void timerCallback(int value)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      eng.reserved->fps = eng.reserved->frames;
      eng.reserved->frames = 0;

      glutTimerFunc(1000, timerCallback, 0);
   }

   /** Tells whether a mesh has a height in world space */
   static bool castsShadow(const Eng::mesh &m, const glm::mat4 &M)
   {
      const glm::vec3 &bMin = m.getBoundingBoxMin();
      const glm::vec3 &bMax = m.getBoundingBoxMax();

      float minY = (M * glm::vec4(bMin, 1.0f)).y;
      float maxY = minY;

      for (int c = 1; c < 8; c++)
      {
         glm::vec3 corner((c & 1) ? bMax.x : bMin.x, (c & 2) ? bMax.y : bMin.y, (c & 4) ? bMax.z : bMin.z);

         float y = (M * glm::vec4(corner, 1.0f)).y;
         minY = glm::min(minY, y);
         maxY = glm::max(maxY, y);
      }

      return maxY - minY > 0.01f;
   }

   void renderShadows(const glm::mat4 &view, const Eng::list &lst)
   {
      // y is set to zero, then the result is moved onto the shadow plane
      glm::mat4 flatten = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, shadowHeight + SHADOW_OFFSET, 0.0f));

      flatten = glm::scale(flatten, glm::vec3(1.0f, 0.0f, 1.0f));

      glDisable(GL_LIGHTING);
      glDisable(GL_TEXTURE_2D);
      glColor3f(0.05f, 0.05f, 0.05f);

      for (const auto &inst : lst.getInstances())
      {
         auto *m = dynamic_cast<Eng::mesh *>(inst.nodePtr);
         if (m && castsShadow(*m, inst.nodeWorldMatrix))
            m->renderGeometry(view * flatten * inst.nodeWorldMatrix);
      }

      glEnable(GL_LIGHTING);

   }

   static void closeCallback()
   {
      Eng::Base &eng = Eng::Base::getInstance();

      // release OpenGL resources
      eng.reserved->releaseTextures();

      eng.reserved->running = false;
      eng.reserved->windowId = 0;
   }

   Eng::node *recursiveLoad(const char *buffer, unsigned int size, unsigned int &position);
   void loadMaterial(const char *data);
   Eng::node *loadNode(unsigned int chenkId, const char *data, unsigned int &children);
   Eng::texture *loadTexture(const std::string &textureName);
   void releaseTextures();
};

/** Parses the chunk at the current position and, if it is a node, recursively loads its children */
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

   // Extract chunk inforamtion:
   unsigned int nrOfChildern = 0;
   Eng::node *thisNode = nullptr;

   if ((OvObject::Type)chunkId == OvObject::Type::MATERIAL)
      loadMaterial(buffer + position);
   else
      thisNode = loadNode(chunkId, buffer + position, nrOfChildern);

   position += chunkSize;

   // Recursive when child nodes are available
   if (thisNode && nrOfChildern)
      while (thisNode->getNumberOfChildren() < nrOfChildern && position < size)
      {
         Eng::node *childNode = recursiveLoad(buffer, size, position);
         if (childNode)
            thisNode->addChild(childNode);
      }

   return thisNode;
}

/** Creates an engine material from a material chunk, converting its PBR properties to the fixed-function model */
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

   // Roughness facotr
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

/** Loads a texture from the scene folder */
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

/** Detaches the textures from the materials and deletes them */
void Eng::Base::Reserved::releaseTextures()
{
   for (auto &mat : loadedMaterials)
      mat->setTexture(nullptr);

   texturesByName.clear();
   loadedTextures.clear();
}

/** Creates an engine node from a chunk of the scene graph */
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
         PhysProps mp;
         memcpy(&mp, data + position, sizeof(PhysProps));
         position += sizeof(PhysProps);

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

      // Number of LODs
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
ENG_API Eng::Base::Base() : reserved(std::make_unique<Eng::Base::Reserved>())
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}

ENG_API Eng::Base::~Base()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}

Eng::Base ENG_API &Eng::Base::getInstance()
{
   static Base instance;
   return instance;
}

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

bool ENG_API Eng::Base::isRunning()
{
   return reserved->running;
}

void ENG_API Eng::Base::clearWindow()
{
   glClearColor(reserved->backgroundColor.r, reserved->backgroundColor.g, reserved->backgroundColor.b, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void ENG_API Eng::Base::swapBuffers()
{
   reserved->frames++;
   glutSwapBuffers();
   glutMainLoopEvent();
}

void ENG_API Eng::Base::setKeyboardCallback(KeyboardCallback callback)
{
   reserved->keyboardFunc = callback;
}

void ENG_API Eng::Base::setSpecialCallback(SpecialCallback callback)
{
   reserved->specialFunc = callback;
}

void ENG_API Eng::Base::setMouseCallback(MouseCallback callback)
{
   reserved->mouseFunc = callback;
}

void ENG_API Eng::Base::setMotionCallback(MotionCallback callback)
{
   reserved->motionFunc = callback;
}

void ENG_API Eng::Base::setBackgroundColor(const glm::vec3 &color)
{
   reserved->backgroundColor = color;
}

void ENG_API Eng::Base::setTextureFiltering(texture::Filter filter)
{
   for (auto &tex : reserved->loadedTextures)
      tex->setFiltering(filter);
}

void ENG_API Eng::Base::setAnisotropicFiltering(bool enabled)
{
   for (auto &tex : reserved->loadedTextures)
      tex->setAnisotropic(enabled);
}

void ENG_API Eng::Base::setWireframe(bool enabled)
{
   glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
}

void ENG_API Eng::Base::setFlatShading(bool enabled)
{
   glShadeModel(enabled ? GL_FLAT : GL_SMOOTH);
}

void ENG_API Eng::Base::setFaceCulling(bool enabled)
{
   enabled ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE);
}

void ENG_API Eng::Base::setShadows(bool enabled)
{
   reserved->shadows = enabled;
}

void ENG_API Eng::Base::setShadowPlaneHeight(float height)
{
   reserved->shadowHeight = height;
}

int ENG_API Eng::Base::getFps() const
{
   return reserved->fps;
}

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

bool ENG_API Eng::Base::render(camera *cam, list *lst)
{
   if (!cam || !lst)
      return false;
   return render(*cam, *lst);
}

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
