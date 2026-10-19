/**
 * @file		main.cpp
 * @brief	Client application (that uses the graphics engine)
 *
 * @author	Achille Peternier (C) SUPSI [achille.peternier@supsi.ch] << change this to your group members
 */



//////////////
// #INCLUDE //
//////////////

   // Library header:
   #include "engine.h"

   // C/C++:
   #include <iostream>



///////////////
// CALLBACKS //
///////////////

void keyboardCallback(unsigned char key, int mouseX, int mouseY) {
   std::cout << "[key pressed: " << key << "]" << std::endl;
}

//////////
// MAIN //
//////////

/**
 * Application entry point.
 * @param argc number of command-line arguments passed
 * @param argv array containing up to argc passed arguments
 * @return error code (0 on success, error code otherwise)
 */
int main(int argc, char *argv[])
{
   // Credits:
   std::cout << "Client application project" << std::endl;
   std::cout << std::endl;

   // Init engine:
   Eng::Base &eng = Eng::Base::getInstance();
   eng.init("OpenGL window", 640, 480);
   eng.setKeyboardCallback(keyboardCallback);
   eng.setBackgroundColor(glm::vec3(0.2f, 0.2f, 0.7f));

   // Main loop:
   while (eng.isRunning()) {
      eng.clearWindow();
      // Render stuff..
      eng.swapBuffers();
   }

   // Release engine:
   eng.free();

   // Done:
   std::cout << "\n[application terminated]" << std::endl;
   return 0;
}
