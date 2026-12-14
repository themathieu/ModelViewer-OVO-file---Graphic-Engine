/**
 * @file		reserved.h
 * @brief	Private implementation (PIMPL) of the engine main class, used only inside the engine
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "engine.h"
#include <glm/gtc/matrix_transform.hpp>
#ifndef FREEGLUT_STATIC
#define FREEGLUT_STATIC
#endif
#include <GL/freeglut.h>
#include <map>
#include <memory>
#include <string>
#include <vector>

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
