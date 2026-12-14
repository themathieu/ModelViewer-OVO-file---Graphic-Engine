/**
 * @file		engine.cpp
 * @brief	Graphics engine main file
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */

#include "reserved.h"
#include <glm/gtc/type_ptr.hpp>
#include <FreeImage.h>
#include <iostream>
#include <source_location>

// key and mouse codes control
static_assert(Eng::KEY_F1 == GLUT_KEY_F1 && Eng::KEY_F12 == GLUT_KEY_F12, "function key codes differ from FreeGLUT");
static_assert(Eng::KEY_LEFT == GLUT_KEY_LEFT && Eng::KEY_INSERT == GLUT_KEY_INSERT, "special key codes differ from FreeGLUT");
static_assert(Eng::MOUSE_LEFT_BUTTON == GLUT_LEFT_BUTTON && Eng::MOUSE_RIGHT_BUTTON == GLUT_RIGHT_BUTTON, "mouse button codes differ from FreeGLUT");
static_assert(Eng::MOUSE_DOWN == GLUT_DOWN && Eng::MOUSE_UP == GLUT_UP, "mouse state codes differ from FreeGLUT");

// BASE

/**
 * Constructor (private -> the engine is a singleton).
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
 * Computes the axis-aligned bounding box of a scene graph in world coordinates, from the bounding boxes of all its meshes.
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
