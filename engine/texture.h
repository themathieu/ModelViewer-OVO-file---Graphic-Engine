/**
 * @file		texture.h
 * @brief	Texture management class
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include "object.h"
#include <string>

namespace Eng {

class ENG_API texture : public object
{
public:
   texture(const std::string &name = "Unnamed_Texture");
   virtual ~texture();

   texture(const texture &) = delete;
   texture &operator=(const texture &) = delete;

   texture(texture &&other) noexcept;
   texture &operator=(texture &&other) noexcept;

   unsigned int getTextureId() const;
   const std::string &getFilename() const;

   bool loadFromFile(const std::string &path);

   bool render();
   bool render(const glm::mat4 &parentMatrix) override;

   static void unbind();

private:
   unsigned int textureId;
   std::string filename;
};

} // end of namespace Eng::
