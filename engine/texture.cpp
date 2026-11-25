#include "texture.h"

#ifndef FREEGLUT_STATIC
#define FREEGLUT_STATIC
#endif
#include <GL/freeglut.h>

#include <iostream>
#include <fstream>
#include <vector>
#include <source_location>



ENG_API Eng::texture::texture()
   : object("Unnamed_Texture"), textureId{ 0 }, filename{ "" }
{
#ifdef _DEBUG   
   std::cout << "[+] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}


ENG_API Eng::texture::texture(const std::string& name)
   : object(name), textureId{ 0 }, filename{ "" }
{
#ifdef _DEBUG   
   std::cout << "[+] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif
}


ENG_API Eng::texture::~texture()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " invoked" << std::endl;
#endif

   if (textureId != 0)
   {
      glDeleteTextures(1, &textureId);
      textureId = 0;
   }
}


ENG_API Eng::texture::texture(texture&& other) noexcept
    : object(other.getName()), textureId{ other.textureId }, filename{ std::move(other.filename) } {
   other.textureId = 0;
}

Eng::texture ENG_API& Eng::texture::operator=(texture&& other) noexcept
{
   if (this != &other)
   {  
      if (textureId != 0)
         glDeleteTextures(1, &textureId);

      textureId = other.textureId;
      filename = std::move(other.filename);

      other.textureId = 0;
   }
   return *this;
}


unsigned int ENG_API Eng::texture::getTextureId() const
{
   return textureId;
}

const std::string ENG_API& Eng::texture::getFilename() const
{
   return filename;
}


bool ENG_API Eng::texture::loadFromFile(const std::string& path)
{
   // Open file in binary mode:
   std::ifstream file(path, std::ios::binary);
   if (!file.is_open())
   {
      std::cout << "ERROR: [texture::loadFromFile] Unable to open file: " << path << std::endl;
      return false;
   }

   // Read BMP Header (14 bytes):
   unsigned char fileHeader[14];
   file.read(reinterpret_cast<char*>(fileHeader), 14);
   if (!file || fileHeader[0] != 'B' || fileHeader[1] != 'M')
   {
      std::cout << "ERROR: [texture::loadFromFile] Invalid BMP format or non-BMP file: " << path << std::endl;
      return false;
   }

   // Offset to pixel data:
   unsigned int dataOffset = *reinterpret_cast<unsigned int*>(&fileHeader[10]);

   // Read DIB / Info Header (at least 40 bytes):
   unsigned char infoHeader[40];
   file.read(reinterpret_cast<char*>(infoHeader), 40);
   if (!file)
   {
      std::cout << "ERROR: [texture::loadFromFile] Corrupt BMP header: " << path << std::endl;
      return false;
   }

   int width = *reinterpret_cast<int*>(&infoHeader[4]);
   int height = *reinterpret_cast<int*>(&infoHeader[8]);
   unsigned short bpp = *reinterpret_cast<unsigned short*>(&infoHeader[14]);
   unsigned int compression = *reinterpret_cast<unsigned int*>(&infoHeader[16]);

   if (compression != 0 || (bpp != 24 && bpp != 32))
   {
      std::cout << "ERROR: [texture::loadFromFile] Only uncompressed 24-bit or 32-bit BMP files supported" << std::endl;
      return false;
   }

   // Check if height is negative (top-down bitmap):
   bool flipY = false;
   if (height < 0)
   {
      height = -height;
      flipY = true;
   }

   // Bytes per pixel and row stride (rows are padded to 4-byte boundaries in BMP):
   int bytesPerPixel = bpp / 8;
   int rowStride = ((width * bytesPerPixel + 3) / 4) * 4;

   // Seek to pixel data:
   file.seekg(dataOffset, std::ios::beg);

   std::vector<unsigned char> rawData(rowStride * height);
   file.read(reinterpret_cast<char*>(rawData.data()), rawData.size());
   if (!file)
   {
      std::cout << "ERROR: [texture::loadFromFile] Failed to read pixel data from: " << path << std::endl;
      return false;
   }

   // Convert BGR(A) to RGB(A) format for OpenGL:
   std::vector<unsigned char> glPixels(width * height * bytesPerPixel);

   for (int y = 0; y < height; ++y)
   {
      int srcY = flipY ? (height - 1 - y) : y; // OpenGL expects bottom-to-top by default
      const unsigned char* srcRow = &rawData[srcY * rowStride];
      unsigned char* dstRow = &glPixels[y * width * bytesPerPixel];

      for (int x = 0; x < width; ++x)
      {
         // Swap Blue and Red (BMP stores BGR):
         dstRow[x * bytesPerPixel + 0] = srcRow[x * bytesPerPixel + 2]; // R
         dstRow[x * bytesPerPixel + 1] = srcRow[x * bytesPerPixel + 1]; // G
         dstRow[x * bytesPerPixel + 2] = srcRow[x * bytesPerPixel + 0]; // B
         if (bytesPerPixel == 4)
            dstRow[x * bytesPerPixel + 3] = srcRow[x * bytesPerPixel + 3]; // A
      }
   }

   // Delete previously bound texture if already allocated:
   if (textureId != 0)
   {
      glDeleteTextures(1, &textureId);
      textureId = 0;
   }

   // Generate OpenGL texture:
   glGenTextures(1, &textureId);
   glBindTexture(GL_TEXTURE_2D, textureId);

   // Configure default texture filtering and wrapping:
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

   // Upload texture to GPU memory:
   GLenum format = (bytesPerPixel == 4) ? GL_RGBA : GL_RGB;
   glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, glPixels.data());

   // Unbind for safety:
   glBindTexture(GL_TEXTURE_2D, 0);

   filename = path;
   std::cout << "[>] texture loaded: " << path << " (" << width << "x" << height << ", " << bpp << " bpp)" << std::endl;
   return true;
}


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


void ENG_API Eng::texture::render(const glm::mat4& C, const glm::mat4& M)
{
    render();
}


void ENG_API Eng::texture::unbind()
{
   glBindTexture(GL_TEXTURE_2D, 0);
   glDisable(GL_TEXTURE_2D);
}