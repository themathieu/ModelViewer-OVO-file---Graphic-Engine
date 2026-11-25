#pragma once

#include "engine.h"      // ENG_API, glm
#include <string>

namespace Eng {

   class ENG_API object
   {
   public:
      // Const/dest:
      object(const std::string& name);
      virtual ~object();                      

      object(const object&) = delete;
      object& operator=(const object&) = delete;

      // Getters/setters:
      unsigned int getId() const;
      std::string getName() const;
      void setName(const std::string& name);

      virtual void render(const glm::mat4& C, const glm::mat4& M) = 0;
   private:
      static unsigned int globalId;           
      unsigned int id;                         
      std::string name;
   };

} // end of namespace Eng::