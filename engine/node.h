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

/**
 * @brief Node of the scene graph: has a local transformation matrix, a parent and a list of children.
 * The world matrix of a node is the world matrix of its parent multiplied by its local matrix.
 */
class ENG_API node : public object
{
public:
   // Const/dest:
   node(const std::string &name = "Unnamed_Node");
   virtual ~node();

   // Copy and move are not allowed:
   node(const node &) = delete;
   node &operator=(const node &) = delete;
   node(node&&) = delete;
   node& operator=(node&&) = delete;

   // Matrices:
   const glm::mat4 &getMatrix() const;
   void setMatrix(const glm::mat4 &matrix);
   glm::mat4 getWorldMatrix() const;

   // Hierarchy:
   node *getParent() const;
   void addChild(node *child);
   bool removeChild(node *child);
   unsigned int getNumberOfChildren() const;
   const std::vector<node *> &getChildren() const;

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

protected:
   glm::mat4 matrix;              ///< local transformation matrix
   node *parent;                  ///< parent node (nullptr for the root)
   std::vector<node *> children;  ///< child nodes 
};

} // end of namespace Eng::
