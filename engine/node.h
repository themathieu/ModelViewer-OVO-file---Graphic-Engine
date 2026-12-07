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
 * Node of the scene graph: has a local transformation matrix, a parent and a list of children.
 * The world matrix of a node is the world matrix of its parent multiplied by its local matrix.
 */
class ENG_API node : public object
{
public:
   /**
    * Creates a node with an identity matrix and no parent.
    * @param name name of the node
    */
   node(const std::string &name = "Unnamed_Node");

   /** Detaches the node from its parent and from its children (the children are not deleted) */
   virtual ~node();

   node(const node &) = delete;
   node &operator=(const node &) = delete;

   node(node&&) = delete;
   node& operator=(node&&) = delete;

   /** Returns the local transformation matrix (relative to the parent) */
   const glm::mat4 &getMatrix() const;

   /** Sets the local transformation matrix (relative to the parent) */
   void setMatrix(const glm::mat4 &matrix);

   /** Returns the world matrix: parent world matrix multiplied by the local matrix */
   glm::mat4 getWorldMatrix() const;

   /** Returns the final matrix of the node (same as getWorldMatrix()) */
   glm::mat4 getFinalMatrix() const;

   /** Returns the parent node, or nullptr for a root node */
   node *getParent() const;

   /**
    * Adds a child to this node. If the child already has another parent, it is removed from it first.
    * @param child node to add (ignored if nullptr or this node itself)
    */
   void addChild(node *child);

   /**
    * Removes a child from this node (the child is not deleted).
    * @param child node to remove
    * @return true if the node was a child of this node, false otherwise
    */
   bool removeChild(node *child);

   /** Returns the number of children */
   unsigned int getNumberOfChildren() const;

   /**
    * Returns the i-th child.
    * @param i index of the child
    * @return the child, or nullptr if the index is out of range
    */
   node *getChild(unsigned int i) const;

   /** Returns all the children of this node */
   const std::vector<node *> &getChildren() const;

   /**
    * Searches this node and its subtree (depth-first) for a node with the given name.
    * @param name name to look for
    * @return the first node found, or nullptr if there is none
    */
   node *find(const std::string &name);

   using object::render;

   /** A plain node has nothing to draw: it only groups and transforms its children */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

protected:
   glm::mat4 matrix;              ///< local transformation matrix
   node *parent;                  ///< parent node (nullptr for the root)
   std::vector<node *> children;  ///< child nodes (not owned)
};

/** Alias with the class name used in the UML diagram */
using Node = node;

} // end of namespace Eng::
