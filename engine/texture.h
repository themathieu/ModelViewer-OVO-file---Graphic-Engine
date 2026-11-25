#pragma once

#include "engine.h"

#include "object.h"

#include <string>

namespace Eng {

   class ENG_API texture : public object
   {
   public:

      texture();
      texture(const std::string& name);
      virtual ~texture();

      // Copy semantics
      texture(const texture&) = delete;
      texture& operator=(const texture&) = delete;

      // Move semantics
      texture(texture&& other) noexcept;
      texture& operator=(texture&& other) noexcept;

      unsigned int getTextureId() const;
      const std::string& getFilename() const;
      
      bool loadFromFile(const std::string& path);

      bool render();
      void render(const glm::mat4& C, const glm::mat4& M) override;
      static void unbind();


   private:

      unsigned int textureId;
      std::string filename;
   };

}