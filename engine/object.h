/**
 * @file		object.h
 * @brief	Base abstract class for all scene graph elements
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include <glm/glm.hpp>
#include <string>

namespace Eng {

/**
 * @brief Base abstract class of every element of the engine (nodes, materials, textures).
 * Each object receives a unique ID at creation time and can have a name.
 */
class ENG_API object
{
public:
   // Const/dest:
   object(const std::string &name = "");
   virtual ~object() = default;

   // Copy is not allowed, move is:
   object(const object &) = delete;
   object &operator=(const object &) = delete;
   object(object &&other) noexcept;
   object &operator=(object &&other) noexcept;

   // Get/set:
   unsigned int getId() const;
   const std::string &getName() const;
   void setName(const std::string &name);

   /**
    * Renders the object.
    * @param C inverse of the camera matrix (view matrix)
    * @param M world matrix of the object
    * @return true on success, false otherwise
    */
   virtual bool render(const glm::mat4 &C, const glm::mat4 &M) = 0;

private:
   static unsigned int globalId; ///< last ID assigned
   unsigned int id;              ///< unique ID of the object
   std::string name;             ///< name of the object
};

} // end of namespace Eng::
