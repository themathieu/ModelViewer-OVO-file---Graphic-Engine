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

   /** Speicla key codes passed to the special callback */
   enum Key : int
   {
      KEY_F1 = 1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6,
      KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12,
      KEY_LEFT = 100, KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_PAGE_UP, KEY_PAGE_DOWN, KEY_HOME, KEY_END, KEY_INSERT,
   };

   /** Mouse buttons passed to the mouse callback */
   enum MouseButton : int
   {
      MOUSE_LEFT_BUTTON = 0,
      MOUSE_MIDDLE_BUTTON,
      MOUSE_RIGHT_BUTTON,
      MOUSE_WHEEL_UP,
      MOUSE_WHEEL_DOWN
   };

   /** Mouse button states passed to the mouse callback */
   enum MouseState : int
   {
      MOUSE_DOWN = 0,
      MOUSE_UP,
   };

   class camera;
   class list;

   class ENG_API Base final
   {
   public:
      using KeyboardCallback = void (*)(unsigned char key, int mouseX, int mouseY);
      using SpecialCallback = void (*)(int key, int mouseX, int mouseY);
      using MouseCallback = void (*)(int button, int state, int mouseX, int mouseY);
      using MotionCallback = void (*)(int mouseX, int mouseY);

      Base(Base const &) = delete;
      ~Base();

      void operator=(Base const &) = delete;

      static Base &getInstance();

      bool init(const char *title, int width, int height);
      bool free();

      bool isRunning();
      void clearWindow();
      void swapBuffers();

      void setKeyboardCallback(KeyboardCallback callback);
      void setSpecialCallback(SpecialCallback callback);
      void setMouseCallback(MouseCallback callback);
      void setMotionCallback(MotionCallback callback);
      void setBackgroundColor(const glm::vec3 &color);

      void setTextureFiltering(texture::Filter filter);
      void setAnisotropicFiltering(bool enabled);

      /** Enables or disables wireframe rendering (polygons drawn as lines) */
      void setWireframe(bool enabled);

      /** Switches between flat shading (true) and Gouraud shading (false) */
      void setFlatShading(bool enabled);

      /** Enables or disables back-face culling */
      void setFaceCulling(bool enabled);

      /** Enables or disables the planar shadows cast by the meshes onto the shadow plane */
      void setShadows(bool enabled);

      /** Sets the height (y) of the horizontal plane that receives the shadows (default 0) */
      void setShadowPlaneHeight(float height);

      /** Returns the number of frames rendered during the last second */
      int getFps() const;

      /**
       * Writes a line of 2D text on top of the rendered scene.
       * Must be called after render() and before swapBuffers().
       * @param x horizontal position in pixels (from the left border)
       * @param y vertical position in pixels (from the bottom border)
       * @param text text to write
       * @param color text color
       */
      void renderText(float x, float y, const std::string &text, const glm::vec3 &color = glm::vec3(1.0f));

      bool render(camera &cam, list &lst);
      bool render(camera *cam, list *lst);

      /** Loads a whole scene from an OVO file */
      node *load(const std::string &filename);

   private:
      struct Reserved;
      std::unique_ptr<Reserved> reserved;

      Base();
   };

};
