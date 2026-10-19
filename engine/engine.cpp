/**
 * @file		engine.cpp
 * @brief	Graphics engine main file
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */



//////////////
// #INCLUDE //
//////////////

   // Main include:
   #include "engine.h"

   // GLM:
   #include <glm/gtc/matrix_transform.hpp>
   #include <glm/gtc/type_ptr.hpp>
   
   // FreeGLUT
   #ifndef FREEGLUT_STATIC
      #define FREEGLUT_STATIC
   #endif 

   #include <GL/freeglut.h>


   // C/C++:
   #include <iostream>   
   #include <source_location>



/////////////////////////
// RESERVED STRUCTURES //
/////////////////////////

/**
 * @brief Base class reserved structure (using PIMPL/Bridge design pattern https://en.wikipedia.org/wiki/Opaque_pointer).
 */
struct Eng::Base::Reserved
{
   // Flags:
   bool initFlag;
   bool running; // false once the windows has been closed

   // Window:
   int windowId;

   // Settings:
   glm::vec3 backgroundColor;
   Eng::Base::KeyboardCallback keyboardFunc; 
   

   /**
    * Constructor.
    */
   Reserved() : initFlag{ false }, running{ false }, windowId{ 0 }, backgroundColor{ 0.0f, 0.0f, 0.0f }, keyboardFunc{ nullptr }
   {}

   ////////////////////////
// FreeGLUT callbacks //
////////////////////////


/*
* Display callback: empty, rendering is by the client's loop
* FreeGLUT just requires a display callback to be registered
*/
   static void displayCallback() {}

   // Reshape callback: updates viewport and projection matrix
   static void reshapeCallback(int width, int height) {
      if (height == 0)
         height = 1;

      glViewport(0, 0, width, height);
      glMatrixMode(GL_PROJECTION);
      glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 1.0f, 100.0f);
      glLoadMatrixf(glm::value_ptr(projection));
      glMatrixMode(GL_MODELVIEW);
   }


   // Keyboard callback: forwards the key to the client's callback
   static void keyboardCallback(unsigned char key, int mouseX, int mouseY) {
      Eng::Base& eng = Eng::Base::getInstance();
      if (eng.reserved->keyboardFunc)
         eng.reserved->keyboardFunc(key, mouseX, mouseY);
   }

   // Close callback: the window is being closed
   static void closeCallback() {
      Eng::Base& eng = Eng::Base::getInstance();
      eng.reserved->running = false;
      eng.reserved->windowId = 0;
   }
};






////////////////////////
// BODY OF CLASS Base //
////////////////////////

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Constructor.
 */
ENG_API Eng::Base::Base() : reserved(std::make_unique<Eng::Base::Reserved>())
{  
#ifdef _DEBUG   
   std::cout << "[+] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Destructor.
 */
ENG_API Eng::Base::~Base()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Gets a reference to the (unique) singleton instance.
 * @return reference to singleton instance
 */
Eng::Base ENG_API &Eng::Base::getInstance()
{
   static Base instance;
   return instance;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Init internal components. 
 * @return TF
 */
bool ENG_API Eng::Base::init(const char *title, int width, int height)
{
   // Already initialized?
   if (reserved->initFlag)
   {
      std::cout << "ERROR: engine already initialized" << std::endl;
      return false;
   }

   // FreeGLUT wants argc/argv: there is no command line here, so we provide a fake one:
   int argc = 1;
   char programName[] = "engine";
   char* argv[] = { programName, nullptr };

   // Init context:
   glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
   glutInitWindowPosition(100, 100);
   glutInitWindowSize(width, height);
   glutInit(&argc, argv);

   // When the window is closed, do not terminate the process: the client's loop ends gracefully:
   glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);

   // Create the window (and the OpenGL context):
   reserved->windowId = glutCreateWindow(title);
   if (reserved->windowId <= 0)
   {
      std::cout << "ERROR: unable to create the window" << std::endl;
      return false;
   }

   // The OpenGL context is now initialized...

   // Set callback functions:
   glutDisplayFunc(Reserved::displayCallback);
   glutReshapeFunc(Reserved::reshapeCallback);
   glutKeyboardFunc(Reserved::keyboardCallback);
   glutCloseFunc(Reserved::closeCallback);

   // Default settings:
   glEnable(GL_DEPTH_TEST);
   Reserved::reshapeCallback(width, height);   // initial viewport and projection

   // Context info:
   std::cout << "OpenGL context" << std::endl;
   std::cout << "   version  . . : " << glGetString(GL_VERSION) << std::endl;
   std::cout << "   vendor . . . : " << glGetString(GL_VENDOR) << std::endl;
   std::cout << "   renderer . . : " << glGetString(GL_RENDERER) << std::endl;

   // Done:
   std::cout << "[>] " << LIB_NAME << " initialized" << std::endl;
   reserved->initFlag = true;
   reserved->running = true;
   return true;
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Free internal components.
 * @return TF
 */
bool ENG_API Eng::Base::free()
{
   // Not initialized?
   if (!reserved->initFlag)
   {
      std::cout << "ERROR: engine not initialized" << std::endl;
      return false;
   }

   // Release the window and the OpenGL context (if not already closed by the user):
   if (reserved->windowId != 0)
      glutDestroyWindow(reserved->windowId);
   reserved->windowId = 0;

   // Done:
   std::cout << "[<] " << LIB_NAME << " deinitialized" << std::endl;
   reserved->initFlag = false;
   reserved->running = false;
   return true;
}


/**
 * Tells whether the application is still running (false after the window has been closed).
 * @return TF
 */
bool ENG_API Eng::Base::isRunning()
{
   return reserved->running;
}


/**
 * Clears the color and depth buffers using the background color.
 */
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


/**
 * Sets the client's keyboard callback.
 * @param callback function invoked each time a standard key is pressed (nullptr to disable)
 */
void ENG_API Eng::Base::setKeyboardCallback(KeyboardCallback callback)
{
   reserved->keyboardFunc = callback;
}



/**
 * Sets the color used by clearWindow().
 * @param color RGB color, each component in [0, 1]
 */
void ENG_API Eng::Base::setBackgroundColor(const glm::vec3& color)
{
   reserved->backgroundColor = color;
}
