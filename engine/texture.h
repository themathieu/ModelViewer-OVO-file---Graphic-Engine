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

/**
 * @brief 2D texture loaded from an image file through FreeImage.
 */
class ENG_API texture : public object
{
public:
   /** Minification/magnification filters available for a texture */
   enum class Filter : int
   {
      NEAREST = 0,      ///< nearest texel, no mipmaps
      NEAREST_MIPMAP,   ///< nearest texel of the nearest mipmap level
      LINEAR,           ///< bilinear interpolation, no mipmaps
      BILINEAR_MIPMAP,  ///< bilinear interpolation in the nearest mipmap level
      TRILINEAR_MIPMAP, ///< bilinear interpolation in the two nearest mipmap levels, blended together
   };

   // Const/dest:
   texture(const std::string &name);
   virtual ~texture();

   // Copy is not allowed, move is:
   texture(const texture &) = delete;
   texture &operator=(const texture &) = delete;
   texture(texture &&other) noexcept;
   texture &operator=(texture &&other) noexcept;

   // Get:
   unsigned int getTextureId() const;
   const std::string &getFilename() const;

   // Loading:
   bool loadFromFile(const std::string &path);

   // Filtering:
   void setFiltering(Filter filter);
   Filter getFiltering() const;
   void setAnisotropic(bool enabled);
   bool isAnisotropic() const;
   static bool isAnisotropicSupported();

   // Rendering:
   bool render();
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;
   static void unbind();

private:
   unsigned int textureId; ///< OpenGL texture ID (0 if not loaded)
   std::string filename;   ///< path of the loaded image file
   Filter filter;          ///< current minification/magnification filter
   bool anisotropic;       ///< true if anisotropic filtering is enabled

   // Filtering:
   void applyFiltering();
};

} // end of namespace Eng::
