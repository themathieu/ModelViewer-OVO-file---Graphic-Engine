/**
 * @file		texture.cpp
 * @brief	Texture management class implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "texture.h"
#ifndef FREEGLUT_STATIC
   #define FREEGLUT_STATIC
#endif
#include <GL/freeglut.h>
#include <FreeImage.h>
#include <cstring>
#include <iostream>
#include <source_location>

// Anisotropic filtering extension constants:
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT        0x84FE ///< texture parameter: anisotropy level
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT    0x84FF ///< query: maximum anisotropy level
#endif

// BGR(A) pixel formats (FreeImage stores pixels in BGR order):
#ifndef GL_BGR_EXT
#define GL_BGR_EXT                           0x80E0 ///< pixel format: blue, green, red
#endif
#ifndef GL_BGRA_EXT
#define GL_BGRA_EXT                          0x80E1 ///< pixel format: blue, green, red, alpha
#endif

namespace {

   /** Maximum anisotropy level supported by the GPU (0 when unsupported) */
   int maxAnisotropy = 0;
   /** True once the anisotropic filtering support has been queried */
   bool anisotropyChecked = false;

   /**
    * Queries (only once) whether the GPU supports anisotropic filtering and its maximum level.
    */
   void checkAnisotropy()
   {
      if (anisotropyChecked)
         return;
      anisotropyChecked = true;

      const char *extensions = (const char *)glGetString(GL_EXTENSIONS);
      if (extensions && strstr(extensions, "GL_EXT_texture_filter_anisotropic"))
         glGetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
   }
} // end of anonymous namespace

/**
 * Creates an empty texture (trilinear filtering, anisotropic filtering off).
 * @param name name of the texture
 */
ENG_API Eng::texture::texture(const std::string &name)
   : object(name), textureId{ 0 }, filename{ "" }, filter{ Filter::TRILINEAR_MIPMAP }, anisotropic{ false }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

/**
 * Destructor: releases the OpenGL texture (must be called while the OpenGL context is still alive).
 */
ENG_API Eng::texture::~texture()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif
   if (textureId != 0)
   {
      glDeleteTextures(1, &textureId);
      textureId = 0;
   }
}

/**
 * Move constructor: the OpenGL texture is transferred to the new object.
 * @param other texture to move from
 */
ENG_API Eng::texture::texture(texture &&other) noexcept
   : object(std::move(other)), textureId{ other.textureId }, filename{ std::move(other.filename) },
   filter{ other.filter }, anisotropic{ other.anisotropic }
{
   other.textureId = 0;
}

/**
 * Move assignment: the current OpenGL texture is released and the other one is transferred.
 * @param other texture to move from
 * @return reference to this texture
 */
Eng::texture ENG_API &Eng::texture::operator=(texture &&other) noexcept
{
   if (this != &other)
   {
      object::operator=(std::move(other));

      if (textureId != 0)
         glDeleteTextures(1, &textureId);

      textureId = other.textureId;
      filename = std::move(other.filename);
      filter = other.filter;
      anisotropic = other.anisotropic;

      other.textureId = 0;
   }
   return *this;
}

/**
 * Gets the OpenGL texture ID.
 * @return texture ID (0 if no image has been loaded)
 */
unsigned int ENG_API Eng::texture::getTextureId() const
{
   return textureId;
}

/**
 * Gets the path of the loaded image file.
 * @return path of the image (empty if no image has been loaded)
 */
const std::string ENG_API &Eng::texture::getFilename() const
{
   return filename;
}

/**
 * Loads a 2D image from file and uploads it, with all its mipmap levels, as an OpenGL texture.
 * 24 and 32 bit images are used as they are (RGB and RGBA), other formats are converted to 32 bit;
 * DDS images are flipped vertically because they are stored upside down.
 * @param path path of the image file
 * @return true on success, false if the image cannot be read or uploaded
 */
bool ENG_API Eng::texture::loadFromFile(const std::string &path)
{
   FREE_IMAGE_FORMAT format = FreeImage_GetFileType(path.c_str(), 0);

   if (format == FIF_UNKNOWN)
      format = FreeImage_GetFIFFromFilename(path.c_str());
   if (format == FIF_UNKNOWN || !FreeImage_FIFSupportsReading(format))
   {
      std::cout << "ERROR: unsupported image format '" << path << "'" << std::endl;
      return false;
   }

   FIBITMAP *bitmap = FreeImage_Load(format, path.c_str());
   if (bitmap == nullptr)
   {
      std::cout << "ERROR: unable to load image '" << path << "'" << std::endl;
      return false;
   }

   unsigned int bpp = FreeImage_GetBPP(bitmap);
   if (bpp != 24 && bpp != 32)
   {
      FIBITMAP *converted = FreeImage_ConvertTo32Bits(bitmap);
      FreeImage_Unload(bitmap);
      if (converted == nullptr)
      {
         std::cout << "ERROR: unable to convert image '" << path << "'" << std::endl;
         return false;
      }
      bitmap = converted;
      bpp = 32;
   }

   // DDS images are stored upside down
   if (format == FIF_DDS)
      FreeImage_FlipVertical(bitmap);

   checkAnisotropy();

   if (textureId != 0)
      glDeleteTextures(1, &textureId);
   glGenTextures(1, &textureId);
   glBindTexture(GL_TEXTURE_2D, textureId);

   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
   applyFiltering();

   // mipmap build
   unsigned int width = FreeImage_GetWidth(bitmap);
   unsigned int height = FreeImage_GetHeight(bitmap);
   int error = gluBuild2DMipmaps(GL_TEXTURE_2D, bpp == 32 ? GL_RGBA : GL_RGB, width, height,
      bpp == 32 ? GL_BGRA_EXT : GL_BGR_EXT, GL_UNSIGNED_BYTE, (void *)FreeImage_GetBits(bitmap));

   glBindTexture(GL_TEXTURE_2D, 0);
   FreeImage_Unload(bitmap);

   if (error != 0)
   {
      std::cout << "ERROR: unable to build mipmaps for '" << path << "': " << gluErrorString(error) << std::endl;
      glDeleteTextures(1, &textureId);
      textureId = 0;
      return false;
   }

   std::cout << "[>] texture loaded: " << path << " (" << width << "x" << height << ", " << bpp << " bpp)" << std::endl;
   filename = path;
   return true;
}

/**
 * Sets the minification/magnification filter (applied immediately if the texture is loaded).
 * @param filter filter to use
 */
void ENG_API Eng::texture::setFiltering(Filter filter)
{
   this->filter = filter;
   if (textureId == 0)
      return;

   glBindTexture(GL_TEXTURE_2D, textureId);
   applyFiltering();
   glBindTexture(GL_TEXTURE_2D, 0);
}

/**
 * Gets the current minification/magnification filter.
 * @return current filter
 */
Eng::texture::Filter ENG_API Eng::texture::getFiltering() const
{
   return filter;
}

/**
 * Enables or disables anisotropic filtering, at the maximum level supported by the GPU.
 * @param enabled true to enable anisotropic filtering
 */
void ENG_API Eng::texture::setAnisotropic(bool enabled)
{
   anisotropic = enabled;
   if (textureId == 0)
      return;

   glBindTexture(GL_TEXTURE_2D, textureId);
   applyFiltering();
   glBindTexture(GL_TEXTURE_2D, 0);
}

/**
 * Tells whether anisotropic filtering is enabled.
 * @return true if anisotropic filtering is enabled
 */
bool ENG_API Eng::texture::isAnisotropic() const
{
   return anisotropic;
}

/**
 * Tells whether the GPU supports anisotropic filtering.
 * @return true if anisotropic filtering is supported
 */
bool ENG_API Eng::texture::isAnisotropicSupported()
{
   checkAnisotropy();
   return maxAnisotropy > 0;
}

/**
 * Applies the current filter settings to the texture bound to GL_TEXTURE_2D.
 */
void Eng::texture::applyFiltering()
{
   switch (filter)
   {
   case Filter::NEAREST:
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      break;

   case Filter::NEAREST_MIPMAP:
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
      break;

   case Filter::LINEAR:
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      break;

   case Filter::BILINEAR_MIPMAP:
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
      break;

   case Filter::TRILINEAR_MIPMAP:
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
      break;
   }

   if (maxAnisotropy > 0)
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, anisotropic ? maxAnisotropy : 1);
}

/**
 * Enables texturing and binds this texture for the following triangles.
 * @return true on success, false if no image has been loaded (texturing is then disabled)
 */
bool ENG_API Eng::texture::render()
{
   if (textureId == 0)
   {
      glDisable(GL_TEXTURE_2D);
      return false;
   }

   glEnable(GL_TEXTURE_2D);
   glBindTexture(GL_TEXTURE_2D, textureId);
   return true;
}

/**
 * Same as render(): the matrices are not used by a texture.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix
 * @return true on success, false if no image has been loaded
 */
bool ENG_API Eng::texture::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return render();
}

/**
 * Unbinds any texture and disables texturing.
 */
void ENG_API Eng::texture::unbind()
{
   glBindTexture(GL_TEXTURE_2D, 0);
   glDisable(GL_TEXTURE_2D);
}
