/**
 * @file		main.cpp
 * @brief	Client application (that uses the graphics engine)
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "engine.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <string>
#include <vector>

namespace {
   /** Camera modes the user can cycle through */
   enum CameraMode : int
   {
      FREE = 0,    ///< free camera (WASD + mouse)
      ORBIT,       ///< camera orbiting around the origin
      TOP,         ///< fixed orthographic view from the top
      FRONT,       ///< fixed orthographic view from the front
      LEFT,        ///< fixed orthographic view from the left
      NR_OF_MODES, ///< number of camera modes
   };

   const char *modeNames[NR_OF_MODES] = { "free", "orbit", "top", "front", "left" }; ///< names shown in the GUI

   // Settings
   const float mouseSensitivity = 0.2f; ///< degrees per pixel of mouse motion

   // Scene size
   glm::vec3 sceneCenter = glm::vec3(0.0f);     ///< center of the bounding box of the scene
   float sceneBottom = 0.0f;                    ///< lowest point (y) of the scene
   float sceneRadius = 100.0f;                  ///< half of the bounding box diagonal
   float sceneLift = 0.0f;                      ///< extra height set with [u]/[j]
   glm::mat4 sceneCorrection = glm::mat4(1.0f); ///< moves the scene above the plane

   // Settings proportional to the scene size
   float moveSpeed;     ///< step of the free camera
   float zoomStep;      ///< step of the zoom
   float minZoom;       ///< minimum orbit distance / orthographic half size
   float liftStep;      ///< step of [u]/[j]
   float lightStep;     ///< step of the movable light
   float viewDistance;  ///< distance at which the whole scene is visible
   float nearPlane;     ///< near clipping plane of the cameras
   float farPlane;      ///< far clipping plane of the cameras
   float fixedDistance; ///< distance of the fixed cameras from the origin
   float planeSize;     ///< edge length of the ground plane
   float shadowOffset;  ///< height of the shadows above the plane

   // Cameras
   Eng::camera *cameras[NR_OF_MODES] = {};         ///< one camera for each mode
   Eng::orthographic_camera *fixedCameras[3] = {}; ///< top, front and left cameras
   int currentMode = FREE;                         ///< camera in use (see CameraMode)

   // Free camera
   glm::vec3 freePosition; ///< position of the free camera
   float freeYaw;          ///< rotation around Y of the free camera, in degrees
   float freePitch;        ///< rotation around X of the free camera, in degrees

   // Orbit camera
   float angleX;   ///< rotation around X of the orbit camera, in degrees
   float angleY;   ///< rotation around Y of the orbit camera, in degrees
   float distance; ///< distance of the orbit camera from the origin

   // Fixed cameras state
   float fixedHalfSize; ///< half size of the view volume of the fixed cameras (zoom)

   // Mouse dragging
   bool dragging = false; ///< true while the left button is pressed
   int lastMouseX = 0;    ///< last mouse x position in pixels
   int lastMouseY = 0;    ///< last mouse y position in pixels

   // Rendering options
   bool wireframe = false;                                      ///< wireframe on/off
   bool flatShading = false;                                    ///< flat (true) or Gouraud (false) shading
   bool culling = true;                                         ///< back-face culling on/off
   bool shadows = true;                                         ///< planar shadows on/off
   bool showHelp = true;                                        ///< key list shown in the GUI
   int filtering = (int)Eng::texture::Filter::TRILINEAR_MIPMAP; ///< current texture filter
   bool anisotropic = false;                                    ///< anisotropic filtering on/off

   const char *filterNames[] = { "nearest", "nearest + mipmap", "linear", "bilinear + mipmap", "trilinear + mipmap" }; ///< names shown in the GUI

   Eng::light *defaultLight = nullptr; ///< light attached to the current camera

   // Movable light
   Eng::light *movableLight = nullptr;       ///< light moved with the arrows and page up/down
   glm::vec3 lampPosition = glm::vec3(0.0f); ///< position of the movable light
   float lampIntensity = 0.5f;               ///< intensity of the movable light (set with F1-F10)

   /**
    * Places the movable light at its current position.
    */
   void updateMovableLight()
   {
      movableLight->setMatrix(glm::translate(glm::mat4(1.0f), lampPosition));
   }

   /**
    * Centers the scene on the origin and puts its lowest point just above the plane, plus the extra lift.
    */
   void updateSceneCorrection()
   {
      sceneCorrection = glm::translate(glm::mat4(1.0f), glm::vec3(-sceneCenter.x, -sceneBottom + 2.0f * shadowOffset + sceneLift, -sceneCenter.z));
   }

   /**
    * Derives distances, clipping planes and speeds from the bounding box of the scene.
    * @param root root node of the loaded scene
    */
   void fitToScene(Eng::node *root)
   {
      glm::vec3 bboxMin, bboxMax;

      if (Eng::Base::getInstance().getBoundingBox(root, bboxMin, bboxMax))
      {
         sceneCenter = (bboxMin + bboxMax) * 0.5f;
         sceneBottom = bboxMin.y;
         sceneRadius = glm::max(glm::length(bboxMax - bboxMin) * 0.5f, 0.001f);
      }

      // Distance at which the bounding sphere fills a 45 degrees field of view
      viewDistance = sceneRadius / glm::sin(glm::radians(45.0f / 2.0f));
      planeSize = sceneRadius * 4.0f;

      // Near as far as possible and far as close as possible
      nearPlane = sceneRadius * 0.01f;
      farPlane = (viewDistance + planeSize) * 2.0f;
      fixedDistance = sceneRadius * 4.0f;

      // Speeds and steps
      moveSpeed = sceneRadius * 0.02f;
      zoomStep = sceneRadius * 0.05f;
      minZoom = sceneRadius * 0.05f;
      liftStep = sceneRadius * 0.02f;
      lightStep = sceneRadius * 0.02f;
      shadowOffset = sceneRadius * 0.002f;

      lampPosition = glm::vec3(sceneRadius * 0.5f, sceneRadius * 1.5f, sceneRadius * 0.5f);

      updateSceneCorrection();
   }

   /**
    * Rebuilds the matrix of the free camera from its position and orientation.
    */
   void updateFreeCamera()
   {
      glm::mat4 translation = glm::translate(glm::mat4(1.0f), freePosition);
      glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(freeYaw), glm::vec3(0.0f, 1.0f, 0.0f));
      rotation = glm::rotate(rotation, glm::radians(freePitch), glm::vec3(1.0f, 0.0f, 0.0f));
      cameras[FREE]->setMatrix(translation * rotation);
   }

   /**
    * Rebuilds the matrix of the orbit camera from its angles and distance.
    */
   void updateOrbitCamera()
   {
      glm::mat4 translation = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -distance));
      glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(angleX), glm::vec3(1.0f, 0.0f, 0.0f));
      rotation = glm::rotate(rotation, glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
      cameras[ORBIT]->setMatrix(glm::inverse(translation * rotation));
   }

   /**
    * Places the top, front and left cameras and sets their view volume (zoom).
    */
   void updateFixedCameras()
   {
      const glm::vec3 origin(0.0f);

      cameras[TOP]->setMatrix(glm::inverse(glm::lookAt(glm::vec3(0.0f, fixedDistance, 0.0f), origin, glm::vec3(0.0f, 0.0f, -1.0f))));
      cameras[FRONT]->setMatrix(glm::inverse(glm::lookAt(glm::vec3(0.0f, 0.0f, fixedDistance), origin, glm::vec3(0.0f, 1.0f, 0.0f))));
      cameras[LEFT]->setMatrix(glm::inverse(glm::lookAt(glm::vec3(-fixedDistance, 0.0f, 0.0f), origin, glm::vec3(0.0f, 1.0f, 0.0f))));

      // adapted width for the window aspect ratio
      for (auto *cam : fixedCameras)
         cam->setOrtho(-fixedHalfSize, fixedHalfSize, -fixedHalfSize, fixedHalfSize, nearPlane, fixedDistance * 2.0f);
   }

   /**
    * Brings all the cameras back to their initial viewpoint.
    */
   void resetCameras()
   {
      freePosition = glm::vec3(0.0f, sceneRadius * 0.8f, viewDistance);
      freeYaw = 0.0f;
      freePitch = -20.0f;
      updateFreeCamera();

      angleX = 20.0f;
      angleY = 0.0f;
      distance = viewDistance;
      updateOrbitCamera();

      fixedHalfSize = sceneRadius * 1.2f;
      updateFixedCameras();
   }

   /**
    * Moves the free camera relative to its current orientation.
    * @param forward movement along the viewing direction
    * @param right movement to the right
    * @param up movement along the world Y axis
    */
   void moveFreeCamera(float forward, float right, float up)
   {
      const glm::mat4 &m = cameras[FREE]->getMatrix();
      glm::vec3 forwardAxis = glm::vec3(m * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
      glm::vec3 rightAxis = glm::vec3(m * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f));

      freePosition += forwardAxis * forward + rightAxis * right + glm::vec3(0.0f, up, 0.0f);
      updateFreeCamera();
   }

   /**
    * Rotates the current camera (free or orbit; the fixed cameras do not rotate).
    * @param yaw rotation around Y in degrees
    * @param pitch rotation around X in degrees
    */
   void rotateCamera(float yaw, float pitch)
   {
      if (currentMode == FREE)
      {
         freeYaw += yaw;
         freePitch = glm::clamp(freePitch + pitch, -89.0f, 89.0f);
         updateFreeCamera();
      }
      else if (currentMode == ORBIT)
      {
         angleY -= yaw;
         angleX = glm::clamp(angleX - pitch, -89.0f, 89.0f);
         updateOrbitCamera();
      }
   }

   /**
    * Zooms the current camera in or out.
    * @param amount zoom step (positive to zoom in)
    */
   void zoomCamera(float amount)
   {
      switch (currentMode)
      {
      case FREE:
         moveFreeCamera(amount, 0.0f, 0.0f);
         break;

      case ORBIT:
         distance = glm::clamp(distance - amount, minZoom, farPlane * 0.5f);
         updateOrbitCamera();
         break;

      default:
         fixedHalfSize = glm::max(fixedHalfSize - amount, minZoom);
         updateFixedCameras();
         break;
      }
   }

   /**
    * Writes the FPS, the active lights and the key bindings on top of the scene.
    * @param lst list rendered in the current frame
    */
   void renderGui(const Eng::list &lst)
   {
      Eng::Base &eng = Eng::Base::getInstance();
      std::vector<std::string> lines;

      lines.push_back("FPS: " + std::to_string(eng.getFps()));
      lines.push_back("Lights: " + std::to_string(lst.getNumActiveLights()) + "/" + std::to_string(Eng::light::MAX_LIGHTS));
      lines.push_back(std::string("[c] camera: ") + modeNames[currentMode]);

      if (showHelp)
      {
         lines.push_back("[r] reset viewpoint");
         lines.push_back("[u/j] move the scene up/down");
         lines.push_back("[w/a/s/d] move, [q/e] down/up (free camera)");
         lines.push_back("[mouse drag] rotate, [wheel/+/-] zoom");
         lines.push_back(std::string("[l] wireframe ") + (wireframe ? "on" : "off"));
         lines.push_back(std::string("[g] shading: ") + (flatShading ? "flat" : "Gouraud"));
         lines.push_back(std::string("[b] face culling ") + (culling ? "on" : "off"));
         lines.push_back(std::string("[o] shadows ") + (shadows ? "on" : "off"));
         lines.push_back(std::string("[k] default light ") + (defaultLight->isEnabled() ? "on" : "off"));
         lines.push_back(std::string("[m] movable light ") + (movableLight->isEnabled() ? "on" : "off"));
         lines.push_back("[arrows/pg up/pg down] move light, [F1-F10] light intensity");
         lines.push_back(std::string("[f] texture filtering: ") + filterNames[filtering]);
         lines.push_back(std::string("[i] anisotropic filtering ") + (anisotropic ? "on" : "off"));
      }

      lines.push_back(std::string("[h]") + (showHelp ? " hide" : " show") + " help");

      float y = 5.0f;

      for (auto it = lines.rbegin(); it != lines.rend(); ++it, y += 15.0f)
         eng.renderText(1.0f, y, *it);
   }
} // end of anonymous namespace

/**
 * Keyboard callback: cameras, movement, zoom and rendering options.
 * @param key ASCII code of the key
 * @param mouseX mouse x position in pixels
 * @param mouseY mouse y position in pixels
 */
void keyboardCallback(unsigned char key, int mouseX, int mouseY)
{
   Eng::Base &eng = Eng::Base::getInstance();

   switch (key)
   {
   case 'c':
      currentMode = (currentMode + 1) % NR_OF_MODES;
      std::cout << "[camera: " << modeNames[currentMode] << "]" << std::endl;
      break;

   case 'r':
      resetCameras();
      break;

   case 'w': if (currentMode == FREE) moveFreeCamera(moveSpeed, 0.0f, 0.0f); break;
   case 's': if (currentMode == FREE) moveFreeCamera(-moveSpeed, 0.0f, 0.0f); break;
   case 'a': if (currentMode == FREE) moveFreeCamera(0.0f, -moveSpeed, 0.0f); break;
   case 'd': if (currentMode == FREE) moveFreeCamera(0.0f, moveSpeed, 0.0f); break;
   case 'q': if (currentMode == FREE) moveFreeCamera(0.0f, 0.0f, -moveSpeed); break;
   case 'e': if (currentMode == FREE) moveFreeCamera(0.0f, 0.0f, moveSpeed); break;

   case '+':
      zoomCamera(zoomStep);
      break;

   case '-':
      zoomCamera(-zoomStep);
      break;

   case 'f':
      filtering = (filtering + 1) % 5;
      eng.setTextureFiltering((Eng::texture::Filter)filtering);
      std::cout << "[filtering: " << filtering << "]" << std::endl;
      break;

   case 'i':
      anisotropic = !anisotropic;
      eng.setAnisotropicFiltering(anisotropic);
      std::cout << "[anisotropic: " << (anisotropic ? "on" : "off") << "]" << std::endl;
      break;

   case 'l':
      wireframe = !wireframe;
      eng.setWireframe(wireframe);
      break;

   case 'g':
      flatShading = !flatShading;
      eng.setFlatShading(flatShading);
      break;

   case 'b':
      culling = !culling;
      eng.setFaceCulling(culling);
      break;

   case 'k':
      defaultLight->setEnabled(!defaultLight->isEnabled());
      break;

   case 'h':
      showHelp = !showHelp;
      break;

   case 'o':
      shadows = !shadows;
      eng.setShadows(shadows);
      break;

   case 'u':
      sceneLift += liftStep;
      updateSceneCorrection();
      break;

   case 'j':
      sceneLift -= liftStep;
      updateSceneCorrection();
      break;

   case 'm':
      movableLight->setEnabled(!movableLight->isEnabled());
      break;
   }
}

/**
 * Special keys callback: F1-F10 set the intensity of the movable light, arrows and page up/down move it.
 * @param key code of the key (see Eng::Key)
 * @param mouseX mouse x position in pixels
 * @param mouseY mouse y position in pixels
 */
void specialCallback(int key, int mouseX, int mouseY)
{
   // F1..F10 -> intensity of the movable light
   if (key >= Eng::KEY_F1 && key <= Eng::KEY_F10)
   {
      lampIntensity = (float)(key - Eng::KEY_F1) / 10.0f;
      glm::vec4 color(lampIntensity, lampIntensity, lampIntensity, 1.0f);
      movableLight->setDiffuse(color);
      movableLight->setSpecular(color);
      return;
   }

   switch (key)
   {
   case Eng::KEY_UP:        lampPosition.z -= lightStep; break;
   case Eng::KEY_DOWN:      lampPosition.z += lightStep; break;
   case Eng::KEY_LEFT:      lampPosition.x -= lightStep; break;
   case Eng::KEY_RIGHT:     lampPosition.x += lightStep; break;
   case Eng::KEY_PAGE_UP:   lampPosition.y += lightStep; break;
   case Eng::KEY_PAGE_DOWN: lampPosition.y -= lightStep; break;
   default: return;
   }

   updateMovableLight();
}

/**
 * Mouse callback: the left button starts and stops dragging, the wheel zooms.
 * @param button mouse button (see Eng::MouseButton)
 * @param state button state (see Eng::MouseState)
 * @param mouseX mouse x position in pixels
 * @param mouseY mouse y position in pixels
 */
void mouseCallback(int button, int state, int mouseX, int mouseY)
{
   switch (button)
   {
   case Eng::MOUSE_LEFT_BUTTON:
      dragging = (state == Eng::MOUSE_DOWN);
      lastMouseX = mouseX;
      lastMouseY = mouseY;
      break;

   case Eng::MOUSE_WHEEL_UP:
      if (state == Eng::MOUSE_DOWN)
         zoomCamera(zoomStep);
      break;

   case Eng::MOUSE_WHEEL_DOWN:
      if (state == Eng::MOUSE_DOWN)
         zoomCamera(-zoomStep);
      break;
   }
}

/**
 * Motion callback: while dragging, the mouse rotates the camera.
 * @param mouseX mouse x position in pixels
 * @param mouseY mouse y position in pixels
 */
void motionCallback(int mouseX, int mouseY)
{
   if (!dragging)
      return;

   rotateCamera(-(mouseX - lastMouseX) * mouseSensitivity, -(mouseY - lastMouseY) * mouseSensitivity);
   lastMouseX = mouseX;
   lastMouseY = mouseY;
}

/**
 * Application entry point: loads the scene passed on the command line and runs the main loop.
 * @param argc number of command-line arguments
 * @param argv command-line arguments (argv[1] is the OVO file to load)
 * @return 0 on success, 1 on error
 */
int main(int argc, char *argv[])
{
   if (argc < 2)
   {
      std::cout << "Usage: client <scene.ovo>" << std::endl;
      return 1;
   }

   Eng::Base &eng = Eng::Base::getInstance();
   eng.init("OpenGL Scenegraph Engine - Group 3", 800, 600);
   eng.setKeyboardCallback(keyboardCallback);
   eng.setSpecialCallback(specialCallback);
   eng.setMouseCallback(mouseCallback);
   eng.setMotionCallback(motionCallback);
   eng.setBackgroundColor(glm::vec3(0.1f, 0.1f, 0.15f));
   eng.setShadows(shadows);

   // Load the scene passed on the command line
   Eng::node *root = eng.load(argv[1]);

   if (root == nullptr)
   {
      eng.free();
      return 1;
   }

   // Adapt cameras, speeds and shadows to the size of the scene
   fitToScene(root);
   eng.setShadowPlane(0.0f, shadowOffset);

   // Cameras
   Eng::perspective_camera freeCamera(45.0f, 800.0f / 600.0f, nearPlane, farPlane, "FreeCamera");
   Eng::perspective_camera orbitCamera(45.0f, 800.0f / 600.0f, nearPlane, farPlane, "OrbitCamera");
   Eng::orthographic_camera topCamera("TopCamera");
   Eng::orthographic_camera frontCamera("FrontCamera");
   Eng::orthographic_camera leftCamera("LeftCamera");

   cameras[FREE] = &freeCamera;
   cameras[ORBIT] = &orbitCamera;
   cameras[TOP] = &topCamera;
   cameras[FRONT] = &frontCamera;
   cameras[LEFT] = &leftCamera;
   fixedCameras[0] = &topCamera;
   fixedCameras[1] = &frontCamera;
   fixedCameras[2] = &leftCamera;
   resetCameras();

   // Default light
   Eng::omni_light headLight("DefaultLight");
   headLight.setAmbient(glm::vec4(0.2f, 0.2f, 0.2f, 1.0f));
   headLight.setDiffuse(glm::vec4(0.8f, 0.8f, 0.8f, 1.0f));
   headLight.setSpecular(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
   defaultLight = &headLight;

   // Ground plane under the scene
   Eng::material groundMaterial("GroundMaterial");
   groundMaterial.setAmbient(glm::vec4(0.2f, 0.2f, 0.2f, 1.0f));
   groundMaterial.setDiffuse(glm::vec4(0.6f, 0.6f, 0.6f, 1.0f));
   groundMaterial.setSpecular(glm::vec4(0.3f, 0.3f, 0.3f, 1.0f));
   groundMaterial.setShininess(64.0f);

   Eng::mesh ground("Ground");
   ground.makeGrid(planeSize, 64);
   ground.setMaterial(&groundMaterial);

   // Movable light, with a small emissive sphere showing its position
   Eng::omni_light lamp("MovableLight");
   lamp.setAmbient(glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
   lamp.setDiffuse(glm::vec4(lampIntensity, lampIntensity, lampIntensity, 1.0f));
   lamp.setSpecular(glm::vec4(lampIntensity, lampIntensity, lampIntensity, 1.0f));
   lamp.setMarkerRadius(sceneRadius * 0.015f);

   movableLight = &lamp;
   updateMovableLight();

   Eng::list renderList("FrameList");

   while (eng.isRunning())
   {
      eng.clearWindow();

      renderList.clear();
      renderList.pass(defaultLight, cameras[currentMode]->getMatrix()); // GL_LIGHT0, on the camera
      renderList.pass(movableLight); // GL_LIGHT1, moved with the keys
      renderList.pass(&ground);
      renderList.pass(root, sceneCorrection);
      eng.render(*cameras[currentMode], renderList);

      renderGui(renderList);
      eng.swapBuffers();
   }

   eng.free();
   return 0;
}
