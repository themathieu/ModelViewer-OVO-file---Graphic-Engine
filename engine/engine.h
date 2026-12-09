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

   /** Mouse buttons passed to the mouse callback (same values as FreeGLUT; the wheel is reported as buttons 3 and 4) */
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
    * Main class of the engine (singleton): creates the window and the OpenGL context, runs the
    * event loop, forwards the input to the client, loads OVO scenes and renders a list with a camera.
    * The client never calls OpenGL or FreeGLUT directly.
    */
   class ENG_API Base final
   {
   public:
      /** Keyboard callback: ASCII code of the key and mouse position in pixels */
      using KeyboardCallback = void (*)(unsigned char key, int mouseX, int mouseY);

      /** Special keys callback: code of the key (see Eng::Key) and mouse position in pixels */
      using SpecialCallback = void (*)(int key, int mouseX, int mouseY);

      /** Mouse buttons callback: button (see Eng::MouseButton), state (see Eng::MouseState) and mouse position */
      using MouseCallback = void (*)(int button, int state, int mouseX, int mouseY);

      /** Mouse motion callback (while a button is pressed): mouse position in pixels */
      using MotionCallback = void (*)(int mouseX, int mouseY);

      Base(Base const &) = delete;
      ~Base();

      void operator=(Base const &) = delete;

      /** Returns the only instance of the engine (to be taken by reference, never copied) */
      static Base &getInstance();

      /**
       * Creates the window and the OpenGL context, registers the callbacks and sets the default
       * OpenGL state (depth test, lighting, back-face culling); also initializes FreeImage.
       * @param title title of the window
       * @param width width of the window in pixels
       * @param height height of the window in pixels
       * @return true on success, false if already initialized or if the window cannot be created
       */
      bool init(const char *title, int width, int height);

      /**
       * Releases the loaded scene (nodes, materials, textures), destroys the window and deinitializes FreeImage.
       * @return true on success, false if the engine was not initialized
       */
      bool free();

      /** Returns false once the window has been closed */
      bool isRunning();

      /** Clears the color and depth buffers with the background color */
      void clearWindow();

      /** Shows the rendered frame and processes the pending window events */
      void swapBuffers();

      /** Sets the function called when a key is pressed */
      void setKeyboardCallback(KeyboardCallback callback);

      /** Sets the function called when a special key (arrows, function keys, ...) is pressed */
      void setSpecialCallback(SpecialCallback callback);

      /** Sets the function called when a mouse button is pressed or released, or the wheel is used */
      void setMouseCallback(MouseCallback callback);

      /** Sets the function called when the mouse moves with a button pressed */
      void setMotionCallback(MotionCallback callback);

      /** Sets the color used to clear the window (RGB) */
      void setBackgroundColor(const glm::vec3 &color);

      /** Applies a minification/magnification filter to all the loaded textures */
      void setTextureFiltering(texture::Filter filter);

      /** Enables or disables anisotropic filtering on all the loaded textures */
      void setAnisotropicFiltering(bool enabled);

      /** Enables or disables wireframe rendering (polygons drawn as lines) */
      void setWireframe(bool enabled);

      /** Switches between flat shading (true) and Gouraud shading (false) */
      void setFlatShading(bool enabled);

      /** Enables or disables back-face culling */
      void setFaceCulling(bool enabled);

      /** Enables or disables the planar shadows cast by the meshes onto the shadow plane */
      void setShadows(bool enabled);

      /**
       * Sets the horizontal plane that receives the shadows.
       * @param height height (y) of the plane
       * @param offset distance of the shadows above the plane, to avoid z-fighting
       */
      void setShadowPlane(float height, float offset);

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

      /**
       * Renders a list with a camera: adapts the projection to the window, renders the list with the
       * view matrix of the camera and, if enabled, draws the planar shadows.
       * @param cam camera to use
       * @param lst list filled for the current frame
       * @return true on success
       */
      bool render(camera &cam, list &lst);

      /**
       * Same as render(camera &, list &), with pointers.
       * @param cam camera to use
       * @param lst list filled for the current frame
       * @return false if one of the pointers is nullptr
       */
      bool render(camera *cam, list *lst);

      /**
       * Loads a whole scene from an OVO file. Textures are searched in the folder of the file.
       * The loaded objects belong to the engine and are released by free().
       * @param filename path of the OVO file
       * @return the root node of the scene graph, or nullptr on error
       */
      node *load(const std::string &filename);

      /**
       * Computes the axis-aligned bounding box of a scene graph in world coordinates,
       * from the bounding boxes of all its meshes.
       * @param root root node of the scene
       * @param bboxMin minimum corner (output)
       * @param bboxMax maximum corner (output)
       * @return false if the scene contains no mesh with vertices
       */
      bool getBoundingBox(node *root, glm::vec3 &bboxMin, glm::vec3 &bboxMax);

   private:
      struct Reserved;
      std::unique_ptr<Reserved> reserved; ///< hidden implementation (FreeGLUT/OpenGL state)

      Base();
   };

} // end of namespace Eng::
