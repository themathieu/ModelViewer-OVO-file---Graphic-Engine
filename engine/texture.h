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
      NEAREST = 0,      ///< nearest texel, no mipmaps
      NEAREST_MIPMAP,   ///< nearest texel of the nearest mipmap level
      LINEAR,           ///< bilinear interpolation, no mipmaps
      BILINEAR_MIPMAP,  ///< bilinear interpolation in the nearest mipmap level
      TRILINEAR_MIPMAP, ///< bilinear interpolation in the two nearest mipmap levels, blended together
   };

   /** Creates an empty texture named "Unnamed_Texture" */
   texture();

   /**
    * Creates an empty texture (trilinear filtering, anisotropic filtering off).
    * @param name name of the texture
    */
   texture(const std::string &name);

   /** Releases the OpenGL texture (must be called while the OpenGL context is still alive) */
   virtual ~texture();

   texture(const texture &) = delete;
   texture &operator=(const texture &) = delete;

   /** Move constructor: the OpenGL texture is transferred to the new object */
   texture(texture &&other) noexcept;

   /** Move assignment: the current OpenGL texture is released and the other one is transferred */
   texture &operator=(texture &&other) noexcept;

   /** Returns the OpenGL texture ID (0 if no image has been loaded) */
   unsigned int getTextureId() const;

   /** Returns the path of the loaded image file (empty if no image has been loaded) */
   const std::string &getFilename() const;

   /**
    * Loads a 2D image from file and uploads it, with all its mipmap levels, as an OpenGL texture.
    * 24 and 32 bit images are used as they are (RGB and RGBA), other formats are converted to 32 bit;
    * DDS images are flipped vertically because they are stored upside down.
    * @param path path of the image file
    * @return true on success, false if the image cannot be read or uploaded
    */
   bool loadFromFile(const std::string &path);

   /** Sets the minification/magnification filter (applied immediately if the texture is loaded) */
   void setFiltering(Filter filter);

   /** Returns the current minification/magnification filter */
   Filter getFiltering() const;

   /** Enables or disables anisotropic filtering, at the maximum level supported by the GPU */
   void setAnisotropic(bool enabled);

   /** Returns true if anisotropic filtering is enabled */
   bool isAnisotropic() const;

   /** Tells whether the GPU supports anisotropic filtering */
   static bool isAnisotropicSupported();

   using object::render;

   /**
    * Enables texturing and binds this texture for the following triangles.
    * @return true on success, false if no image has been loaded (texturing is then disabled)
    */
   bool render();

   /** Same as render(): the matrices are not used by a texture */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

   /** Unbinds any texture and disables texturing */
   static void unbind();

private:
   unsigned int textureId; ///< OpenGL texture ID (0 if not loaded)
   std::string filename;   ///< path of the loaded image file
   Filter filter;          ///< current minification/magnification filter
   bool anisotropic;       ///< true if anisotropic filtering is enabled

   /** Applies the current filter settings to the texture bound to GL_TEXTURE_2D */
   void applyFiltering();
};

/** Alias with the class name used in the UML diagram */
using Texture = texture;

} // end of namespace Eng::
