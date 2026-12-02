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

   class camera;
   class list;

   class ENG_API Base final
   {
   public:
      using KeyboardCallback = void (*)(unsigned char key, int mouseX, int mouseY);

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
      void setBackgroundColor(const glm::vec3 &color);

      void setTextureFiltering(texture::Filter filter);
      void setAnisotropicFiltering(bool enabled);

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