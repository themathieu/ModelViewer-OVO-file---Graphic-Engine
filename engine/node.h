#pragma once

#include "object.h"
#include <vector>

namespace Eng {

   class ENG_API node : public object
   {
   public:
      node(const std::string& name);
      ~node() override;

      void setMatrix(const glm::mat4& m);
      glm::mat4 getMatrix() const;
      glm::mat4 getFinalMatrix() const;             // matrice nel mondo (catena dei genitori)

      bool addChild(node* n);
      bool removeChild(node* n);
      node* getParent() const;
      unsigned int getNumberOfChildren() const;
      node* getChild(unsigned int i) const;

      node* find(const std::string& name);

      void render(const glm::mat4& C, const glm::mat4& M) override;

   private:
      glm::mat4 matrix;
      node* parent;
      std::vector<node*> children;
   };

}