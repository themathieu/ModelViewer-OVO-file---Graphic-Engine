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
   /** Camera modes the user can cycle trough */
   enum CameraMode : int
   {
      FREE = 0,
      ORBIT,
      TOP,
      FRONT,
      LEFT,
      NR_OF_MODES,
   };

   const char *modeNames[NR_OF_MODES] = { "free", "orbit", "top", "front", "left" };

   // Settings
   const float moveSpeed = 5.0f; // step for free camera
   const float rotationSpeed = 1.0f; // for arrow press
   const float mouseSensitivity = 0.2f; // degrees per pixel mouse
   const float zoomStep = 10.0f; // zoom step key press
   const float fixedDistance = 1000.0f; // distance cameras from the origin

   // Cameras
   Eng::camera *cameras[NR_OF_MODES] = {};
   Eng::orthographic_camera *fixedCameras[3] = {};
   int currentMode = FREE;

   // Free camera
   glm::vec3 freePosition;
   float freeYaw, freePitch;

   // Orbit camera
   float angleX, angleY, distance;

   // Fixed cameras state
   float fixedHalfSize;

   // Mouse dragging
   bool dragging = false;
   int lastMouseX = 0, lastMouseY = 0;

   // Rendering options
   bool wireframe = false;
   bool flatShading = false;
   bool culling = true;
   bool shadows = true;
   bool showHelp = true;
   int filtering = (int)Eng::texture::Filter::TRILINEAR_MIPMAP;
   bool anisotropic = false;

   const char *filterNames[] = { "nearest", "nearest + mipmap", "linear", "bilinear + mipmap", "trilinear + mipmap" };

   Eng::light *defaultLight = nullptr;

   /** Rebuilds cameras from position and orientation */
   void updateFreeCamera()
   {
      glm::mat4 translation = glm::translate(glm::mat4(1.0f), freePosition);
      glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(freeYaw), glm::vec3(0.0f, 1.0f, 0.0f));
      rotation = glm::rotate(rotation, glm::radians(freePitch), glm::vec3(1.0f, 0.0f, 0.0f));
      cameras[FREE]->setMatrix(translation * rotation);
   }

   void updateOrbitCamera()
   {
      glm::mat4 translation = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -distance));
      glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(angleX), glm::vec3(1.0f, 0.0f, 0.0f));
      rotation = glm::rotate(rotation, glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
      cameras[ORBIT]->setMatrix(glm::inverse(translation * rotation));
   }

   void updateFixedCameras()
   {
      const glm::vec3 origin(0.0f);

      cameras[TOP]->setMatrix(glm::inverse(glm::lookAt(glm::vec3(0.0f, fixedDistance, 0.0f), origin, glm::vec3(0.0f, 0.0f, -1.0f))));
      cameras[FRONT]->setMatrix(glm::inverse(glm::lookAt(glm::vec3(0.0f, 0.0f, fixedDistance), origin, glm::vec3(0.0f, 1.0f, 0.0f))));
      cameras[LEFT]->setMatrix(glm::inverse(glm::lookAt(glm::vec3(-fixedDistance, 0.0f, 0.0f), origin, glm::vec3(0.0f, 1.0f, 0.0f))));

      // adapted width for the window aspect ratio
      for (auto *cam : fixedCameras)
         cam->setOrtho(-fixedHalfSize, fixedHalfSize, -fixedHalfSize, fixedHalfSize, 1.0f, fixedDistance * 2.0f);
   }

   /** Bring all cameras to their initial viewport */
   void resetCameras()
   {
      freePosition = glm::vec3(0.0f, 150.0f, 400.0f);
      freeYaw = 0.0f;
      freePitch = -20.0f;
      updateFreeCamera();

      angleX = 20.0f;
      angleY = 0.0f;
      distance = 450.0f;
      updateOrbitCamera();

      fixedHalfSize = 250.0f;
      updateFixedCameras();
   }

   /** Moves the free camera to the current orientatin */
   void moveFreeCamera(float forward, float right, float up)
   {
      const glm::mat4 &m = cameras[FREE]->getMatrix();
      glm::vec3 forwardAxis = glm::vec3(m * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
      glm::vec3 rightAxis = glm::vec3(m * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f));

      freePosition += forwardAxis * forward + rightAxis * right + glm::vec3(0.0f, up, 0.0f);
      updateFreeCamera();
   }

   /** Rotate the current camera */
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
         angleX -= yaw;
         angleX = glm::clamp(angleX - pitch, -89.0f, 89.0f);
         updateOrbitCamera();
      }
   }

   /** Zooms the current camera in or out */
   void zoomCamera(float amount)
   {
      switch (currentMode)
      {
      case FREE:
         moveFreeCamera(amount, 0.0f, 0.0f);
         break;

      case ORBIT:
         distance = glm::max(distance - amount, 10.0f);
         updateOrbitCamera();
         break;

      default:
         fixedHalfSize = glm::max(fixedHalfSize - amount, 10.0f);
         updateFixedCameras();
         break;
      }
   }

   /** Writes FPS and key bindings */
   void renderGui()
   {
      Eng::Base &eng = Eng::Base::getInstance();
      std::vector<std::string> lines;

      lines.push_back("FPS: " + std::to_string(eng.getFps()));
      lines.push_back(std::string("[c] camera: ") + modeNames[currentMode]);

      if (showHelp)
      {
         lines.push_back("[r] reset viewpoint");
         lines.push_back("[w/a/s/d] move, [q/e] down/up (free camera)");
         lines.push_back("[mouse drag/arrows] rotate, [wheel/+/-/pg up/pg down] zoom");
         lines.push_back(std::string("[l] wireframe ") + (wireframe ? "on" : "off"));
         lines.push_back(std::string("[g] shading: ") + (flatShading ? "flat" : "Gouraud"));
         lines.push_back(std::string("[b] face culling ") + (culling ? "on" : "off"));
         lines.push_back(std::string("[o] shadows ") + (shadows ? "on" : "off"));
         lines.push_back(std::string("[k] default light ") + (defaultLight->isEnabled() ? "on" : "off"));
         lines.push_back(std::string("[f] texture filtering: ") + filterNames[filtering]);
         lines.push_back(std::string("[i] anisotropic filtering ") + (anisotropic ? "on" : "off"));
      }

      lines.push_back(std::string("[h]") + (showHelp ? "hide" : "show") + "help");

      float y = 5.0f;

      for (auto it = lines.rbegin(); it != lines.rend(); ++it, y += 15.0f)
         eng.renderText(1.0f, y, *it);

   }
} // end of anonymous namespace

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
   }
}

/** Special keys callback: arrows rotate camera, up/down zoom */
void specialCallback(int key, int mouseX, int mouseY)
{
   switch (key)
   {
   case Eng::KEY_UP:        rotateCamera(0.0f, rotationSpeed); break;
   case Eng::KEY_DOWN:      rotateCamera(0.0f, -rotationSpeed); break;
   case Eng::KEY_LEFT:      rotateCamera(rotationSpeed, 0.0f); break;
   case Eng::KEY_RIGHT:     rotateCamera(-rotationSpeed, 0.0f); break;
   case Eng::KEY_PAGE_UP:   zoomCamera(zoomStep); break;
   case Eng::KEY_PAGE_DOWN: zoomCamera(-zoomStep); break;
   }
}

/** Mouse callback: left botton on/off dragging, wheel zooms */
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

/** Motion callback -> while dragging mouse rotates the camera */
void motionCallback(int mouseX, int mouseY)
{
   if (!dragging)
      return;

   rotateCamera(-(mouseX - lastMouseX) * mouseSensitivity, -(mouseY - lastMouseY) * mouseSensitivity);
   lastMouseX = mouseX;
   lastMouseY = mouseY;
}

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

   // Cameras
   Eng::perspective_camera freeCamera(45.0f, 800.0f / 600.0f, 1.0f, 3000.0f, "FreeCamera");
   Eng::perspective_camera orbitCamera(45.0f, 800.0f / 600.0f, 1.0f, 3000.0f, "OrbitCamera");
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

   Eng::list renderList("FrameList");


   while (eng.isRunning())
   {
      eng.clearWindow();

      renderList.clear();
      renderList.pass(defaultLight, cameras[currentMode]->getMatrix());
      renderList.pass(root);
      eng.render(*cameras[currentMode], renderList);

      renderGui();
      eng.swapBuffers();
   }

   eng.free();
   return 0;
}
