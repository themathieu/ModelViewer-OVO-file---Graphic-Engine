/**
 * @file		engine.h
 * @brief	Graphics engine main include file
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once


 
//////////////
// #INCLUDE //
//////////////

   // C/C++:         
   #include <memory> 

   // GLM:
   #include <glm/glm.hpp>



/////////////
// VERSION //
/////////////

   // Generic info:
#ifdef _DEBUG
   #define LIB_NAME      "My Graphics Engine v0.1a (debug)"   ///< Library credits
#else
   #define LIB_NAME      "My Graphics Engine v0.1a"   ///< Library credits
#endif
   #define LIB_VERSION   10                           ///< Library version (divide by 10)

   // Export API:
#ifdef _WINDOWS
   // Specifies i/o linkage (VC++ spec):
   #ifdef GRAPHICS_ENGINE_EXPORTS
      #define ENG_API __declspec(dllexport)
   #else
      #define ENG_API __declspec(dllimport)
   #endif      

   // Get rid of annoying warnings:
   #pragma warning(disable : 4251) 
#else // Under linux
   #define ENG_API
#endif



///////////////
// NAMESPACE //
///////////////

namespace Eng {



//////////////
// #INCLUDE //
//////////////   

   // You can subinclude here other headers of your engine...



///////////////////////
// MAIN ENGINE CLASS //
///////////////////////

/**
 * @brief Base engine main class. This class is a singleton.
 */
class ENG_API Base final
{
//////////
public: //
//////////	
   
   // Callback types:
   using KeyboardCallback = void (*)(unsigned char key, int mouseX, int mouseY);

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

   // Settings:
   void setKeyboardCallback(KeyboardCallback callback);
   void setBackgroundColor(const glm::vec3& color);


///////////
private: //
///////////	

   // Reserved:
   struct Reserved;
   std::unique_ptr<Reserved> reserved;

   // Const/dest:
   Base();
};

}; // end of namespace Eng::

