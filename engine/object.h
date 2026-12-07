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
 * Base abstract class of every element of the engine (nodes, materials, textures).
 * Each object receives a unique ID at creation time and can have a name.
 */
class ENG_API object
{
public:
   /**
    * Creates an object and assigns it the next free unique ID.
    * @param name name of the object
    */
   object(const std::string &name = "");
   virtual ~object() = default;

   object(const object &) = delete;
   object &operator=(const object &) = delete;

   /** Move constructor: the ID is transferred and the source object is left with ID 0 */
   object(object &&other) noexcept;

   /** Move assignment: the ID is transferred and the source object is left with ID 0 */
   object &operator=(object &&other) noexcept;

   /** Returns the unique ID of the object */
   unsigned int getId() const;

   /** Returns the name of the object */
   const std::string &getName() const;

   /** Sets the name of the object */
   void setName(const std::string &name);

   /**
    * Renders the object.
    * @param C inverse of the camera matrix (view matrix)
    * @param M world matrix of the object
    * @return true on success, false otherwise
    */
   virtual bool render(const glm::mat4 &C, const glm::mat4 &M) = 0;

   /**
    * Renders the object with an identity world matrix.
    * @param parentMatrix inverse of the camera matrix (view matrix)
    * @return true on success, false otherwise
    */
   virtual bool render(const glm::mat4 &parentMatrix) { return render(parentMatrix, glm::mat4(1.0f)); }

private:
   static unsigned int globalId; ///< last ID assigned
   unsigned int id;              ///< unique ID of the object
   std::string name;             ///< name of the object
};

/** Alias with the class name used in the UML diagram */
using Object = object;

} // end of namespace Eng::
