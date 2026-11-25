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

class ENG_API object
{
public:
   object(const std::string &name = "");
   virtual ~object() = default;

   object(const object &) = delete;
   object &operator=(const object &) = delete;

   object(object &&other) noexcept;
   object &operator=(object &&other) noexcept;

   unsigned int getId() const;
   const std::string &getName() const;
   void setName(const std::string &name);

   virtual bool render(const glm::mat4 &C, const glm::mat4 &M) = 0;
   virtual bool render(const glm::mat4 &parentMatrix) { return render(parentMatrix, glm::mat4(1.0f)); }

private:
   static unsigned int globalId;
   unsigned int id;
   std::string name;
};

using Object = object;

} // end of namespace Eng::
