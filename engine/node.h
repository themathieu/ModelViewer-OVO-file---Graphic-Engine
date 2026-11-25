/**
 * @file		node.h
 * @brief	Scene graph hierarchical node class
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include "object.h"
#include <glm/glm.hpp>
#include <vector>
#include <string>

namespace Eng {

class ENG_API node : public object
{
public:
   node(const std::string &name = "Unnamed_Node");
   virtual ~node();

   node(const node &) = delete;
   node &operator=(const node &) = delete;

   node(node &&other) noexcept;
   node &operator=(node &&other) noexcept;

   const glm::mat4 &getMatrix() const;
   void setMatrix(const glm::mat4 &matrix);
   glm::mat4 getWorldMatrix() const;
   glm::mat4 getFinalMatrix() const;

   node *getParent() const;
   void setParent(node *parent);
   void addChild(node *child);
   bool removeChild(node *child);
   unsigned int getNumberOfChildren() const;
   node *getChild(unsigned int i) const;
   const std::vector<node *> &getChildren() const;

   node *find(const std::string &name);

   using object::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

protected:
   glm::mat4 matrix;
   node *parent;
   std::vector<node *> children;
};

using Node = node;

} // end of namespace Eng::
