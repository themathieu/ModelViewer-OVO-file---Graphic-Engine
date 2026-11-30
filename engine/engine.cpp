/**
 * @file		engine.cpp
 * @brief	Graphics engine main file
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "engine.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#ifndef FREEGLUT_STATIC
   #define FREEGLUT_STATIC
#endif 
#include <GL/freeglut.h>
#include <iostream>   
#include <source_location>

struct Eng::Base::Reserved
{
   bool initFlag;
   bool running;
   int windowId;
   int width;
   int height;
   glm::vec3 backgroundColor;
   Eng::Base::KeyboardCallback keyboardFunc;

   Reserved()
      : initFlag{ false }, running{ false }, windowId{ 0 }, width{ 1 }, height{ 1 },
        backgroundColor{ 0.0f, 0.0f, 0.0f }, keyboardFunc{ nullptr }
   {}

   static void displayCallback() {}

   static void reshapeCallback(int width, int height) 
   {
      if (height == 0)
         height = 1;

      // Remember the window size: the camera projection is adapted to it at render time
      Eng::Base &eng = Eng::Base::getInstance();
      eng.reserved->width = width;
      eng.reserved->height = height;

      glViewport(0, 0, width, height);
   }

   static void keyboardCallback(unsigned char key, int mouseX, int mouseY) 
   {
      Eng::Base &eng = Eng::Base::getInstance();
      if (eng.reserved->keyboardFunc)
         eng.reserved->keyboardFunc(key, mouseX, mouseY);
   }

   static void closeCallback() 
   {
      Eng::Base &eng = Eng::Base::getInstance();
      eng.reserved->running = false;
      eng.reserved->windowId = 0;
   }
};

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
   glutCloseFunc(Reserved::closeCallback);

   glEnable(GL_DEPTH_TEST);
   glEnable(GL_LIGHTING);
   glEnable(GL_NORMALIZE);
   glLightModelf(GL_LIGHT_MODEL_LOCAL_VIEWER, 1.0f);
   glShadeModel(GL_SMOOTH);

   // Face culling always on
   glFrontFace(GL_CCW);
   glCullFace(GL_BACK);
   glEnable(GL_CULL_FACE);

   Reserved::reshapeCallback(width, height);

   std::cout << "OpenGL context" << std::endl;
   std::cout << "   version  . . : " << glGetString(GL_VERSION) << std::endl;
   std::cout << "   vendor . . . : " << glGetString(GL_VENDOR) << std::endl;
   std::cout << "   renderer . . : " << glGetString(GL_RENDERER) << std::endl;
   std::cout << "[>] " << LIB_NAME << " initialized" << std::endl;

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

   if (reserved->windowId != 0)
      glutDestroyWindow(reserved->windowId);
   reserved->windowId = 0;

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
   glutSwapBuffers();
   glutMainLoopEvent();
}

void ENG_API Eng::Base::setKeyboardCallback(KeyboardCallback callback)
{
   reserved->keyboardFunc = callback;
}

void ENG_API Eng::Base::setBackgroundColor(const glm::vec3 &color)
{
   reserved->backgroundColor = color;
}

bool ENG_API Eng::Base::render(camera &cam, list &lst)
{
   // Keep the projection aspect ratio in sync with the window size
   cam.setViewportAspect((float)reserved->width / (float)reserved->height);

   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(cam.getProjection()));

   glMatrixMode(GL_MODELVIEW);
   return lst.render(cam.getViewMatrix());
}

bool ENG_API Eng::Base::render(camera *cam, list *lst)
{
   if (!cam || !lst)
      return false;
   return render(*cam, *lst);
}
