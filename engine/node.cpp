/**
 * @file		node.cpp
 * @brief	Scene graph hierarchical node implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "node.h"
#include <iostream>
#include <algorithm>
#include <source_location>

/**
 * Creates a node with an identity matrix and no parent.
 * @param name name of the node
 */
ENG_API Eng::node::node(const std::string &name)
   : object(name), matrix{ glm::mat4(1.0f) }, parent{ nullptr }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

/**
 * Destructor: detaches the node from its parent and from its children (the children are not deleted).
 */
ENG_API Eng::node::~node()
{
#ifdef _DEBUG
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif

   // Detach from the parent, so it does not keep a dangling pointer
   if (parent)
      parent->removeChild(this);

   // Children are not deleted: they just become roots
   for (auto *child : children)
   {
      if (child)
         child->parent = nullptr;
   }
}

/**
 * Gets the local transformation matrix (relative to the parent).
 * @return local matrix
 */
const glm::mat4 ENG_API &Eng::node::getMatrix() const
{
   return matrix;
}

/**
 * Sets the local transformation matrix (relative to the parent).
 * @param matrix new local matrix
 */
void ENG_API Eng::node::setMatrix(const glm::mat4 &matrix)
{
   this->matrix = matrix;
}

/**
 * Computes the world matrix: parent world matrix multiplied by the local matrix.
 * @return world matrix of the node
 */
glm::mat4 ENG_API Eng::node::getWorldMatrix() const
{
   if (parent)
      return parent->getWorldMatrix() * matrix;
   return matrix;
}

/**
 * Gets the parent node.
 * @return parent node, or nullptr for a root node
 */
Eng::node ENG_API *Eng::node::getParent() const
{
   return parent;
}

/**
 * Adds a child to this node. If the child already has another parent, it is removed from it first.
 * @param child node to add (ignored if nullptr or this node itself)
 */
void ENG_API Eng::node::addChild(node *child)
{
   if (!child || child == this)
      return;

   if (child->parent && child->parent != this)
      child->parent->removeChild(child);

   child->parent = this;
   children.push_back(child);
}

/**
 * Removes a child from this node (the child is not deleted).
 * @param child node to remove
 * @return true if the node was a child of this node, false otherwise
 */
bool ENG_API Eng::node::removeChild(node *child)
{
   auto it = std::find(children.begin(), children.end(), child);
   if (it != children.end())
   {
      (*it)->parent = nullptr;
      children.erase(it);
      return true;
   }
   return false;
}

/**
 * Gets the number of children.
 * @return number of children
 */
unsigned int ENG_API Eng::node::getNumberOfChildren() const
{
   return static_cast<unsigned int>(children.size());
}

/**
 * Gets all the children of this node.
 * @return list of the children
 */
const std::vector<Eng::node *> ENG_API &Eng::node::getChildren() const
{
   return children;
}

/**
 * A plain node has nothing to draw: it only groups and transforms its children.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the node
 * @return always true
 */
bool ENG_API Eng::node::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}
