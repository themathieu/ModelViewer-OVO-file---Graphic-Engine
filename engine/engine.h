/**
 * @file                engine.h
 * @brief       Graphics engine main include file
 *
 * @author      Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author      Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author      Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once



#include <memory>
#include <string>

#include <glm/glm.hpp>

#include "object.h"
#include "node.h"
#include "camera.h"
#include "light.h"
#include "texture.h"
#include "material.h"
#include "mesh.h"
#include "list.h"

#include "api.h"


#ifdef _DEBUG
#define LIB_NAME      "My Graphics Engine v0.1a (debug)"   ///< Library credits
#else
#define LIB_NAME      "My Graphics Engine v0.1a"   ///< Library credits
#endif
#define LIB_VERSION   10                           ///< Library version (divide by 10)


namespace Eng {

   /** Special key codes passed to the special callback (same values as FreeGLUT) */
   enum Key : int
   {
      KEY_F1 = 1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6,
      KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12,
      KEY_LEFT = 100, KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_PAGE_UP, KEY_PAGE_DOWN, KEY_HOME, KEY_END, KEY_INSERT,
   };

   /** Mouse buttons passed to the mouse callback (same values as FreeGLUT) */
   enum MouseButton : int
   {
      MOUSE_LEFT_BUTTON = 0, ///< left button
      MOUSE_MIDDLE_BUTTON,   ///< middle button
      MOUSE_RIGHT_BUTTON,    ///< right button
      MOUSE_WHEEL_UP,        ///< wheel scrolled up
      MOUSE_WHEEL_DOWN       ///< wheel scrolled down
   };

   /** Mouse button states passed to the mouse callback (same values as FreeGLUT) */
   enum MouseState : int
   {
      MOUSE_DOWN = 0, ///< button pressed
      MOUSE_UP,       ///< button released
   };

   class camera;
   class list;

   /**
    * @brief Main class of the engine (singleton): creates the window and the OpenGL context, runs the
    * event loop, forwards the input to the client, loads OVO scenes and renders a list with a camera.
    */
   class ENG_API Base final
   {
   public:
      /** Keyboard callback: ASCII code of the key and mouse position in pixels */
      using KeyboardCallback = void (*)(unsigned char key, int mouseX, int mouseY);

      /** Special keys callback: code of the key and mouse position in pixels */
      using SpecialCallback = void (*)(int key, int mouseX, int mouseY);

      /** Mouse buttons callback: button, state and mouse position */
      using MouseCallback = void (*)(int button, int state, int mouseX, int mouseY);

      /** Mouse motion callback: mouse position in pixels */
      using MotionCallback = void (*)(int mouseX, int mouseY);

      // Const/dest:
      Base(Base const &) = delete;
      ~Base();

      // Operators:
      void operator=(Base const &) = delete;

      // Singleton:
      static Base &getInstance();

      // Init/free:
      bool init(const char *title, int width, int height);
      bool free();

      // Main loop:
      bool isRunning();
      void clearWindow();
      void swapBuffers();

      // Input callbacks:
      void setKeyboardCallback(KeyboardCallback callback);
      void setSpecialCallback(SpecialCallback callback);
      void setMouseCallback(MouseCallback callback);
      void setMotionCallback(MotionCallback callback);

      // Rendering options:
      void setBackgroundColor(const glm::vec3 &color);
      void setTextureFiltering(texture::Filter filter);
      void setAnisotropicFiltering(bool enabled);
      void setWireframe(bool enabled);
      void setFlatShading(bool enabled);
      void setFaceCulling(bool enabled);
      void setShadows(bool enabled);
      void setShadowPlane(float height, float offset);

      // GUI:
      int getFps() const;
      void renderText(float x, float y, const std::string &text, const glm::vec3 &color = glm::vec3(1.0f));

      // Rendering:
      bool render(camera &cam, list &lst);

      // Scene loading:
      node *load(const std::string &filename);
      bool getBoundingBox(node *root, glm::vec3 &bboxMin, glm::vec3 &bboxMax);

   private:
      // Reserved:
      struct Reserved;
      std::unique_ptr<Reserved> reserved; ///< hidden implementation (FreeGLUT/OpenGL state)

      // Const/dest:
      Base();
   };

} // end of namespace Eng::
