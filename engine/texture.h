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

/** 2D texture loaded from an image file through FreeImage */
class ENG_API texture : public object
{
public:
   /** Minification/magnification filters available for a texture */
   enum class Filter : int
   {
      NEAREST = 0,
      NEAREST_MIPMAP,
      LINEAR,
      BILINEAR_MIPMAP,
      TRILINEAR_MIPMAP,
   };

   texture();
   texture(const std::string &name);
   virtual ~texture();

   texture(const texture &) = delete;
   texture &operator=(const texture &) = delete;

   texture(texture &&other) noexcept;
   texture &operator=(texture &&other) noexcept;

   unsigned int getTextureId() const;
   const std::string &getFilename() const;

   bool loadFromFile(const std::string &path);

   void setFiltering(Filter filter);
   Filter getFiltering() const;
   void setAnisotropic(bool enabled);
   bool isAnisotropic() const;

   static bool isAnisotropicSupported();

   using object::render;
   bool render();
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

   static void unbind();

private:
   unsigned int textureId;
   std::string filename;
   Filter filter;
   bool anisotropic;

   void applyFiltering();
};

using Texture = texture;

} // end of namespace Eng::
