/**
 * @file		list.h
 * @brief	Linear rendering list and instance definition
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include "object.h"
#include "node.h"
#include <glm/glm.hpp>
#include <vector>
#include <string>

namespace Eng {

/** Element of the render list: a node together with the world matrix computed for the current frame */
struct ENG_API instance
{
   node *nodePtr{ nullptr };           ///< node to render (not owned)
   glm::mat4 nodeWorldMatrix{ 1.0f };  ///< world matrix of the node
};

/**
 * Render list: a flat list of instances built each frame by visiting the scene graph,
 * then rendered in order with the camera view matrix. Lights are kept at the head of the list.
 */
class ENG_API list
{
public:
   /**
    * Creates an empty render list.
    * @param name name of the list (only used in debug messages)
    */
   list(const std::string &name = "Unnamed_List");
   virtual ~list() = default;

   /**
    * Recursively visits the scene graph and appends its nodes to the list.
    * Lights are inserted at the head of the list and every other node at the tail,
    * so that lights are always configured before the meshes are drawn (no sorting needed).
    * @param root current node
    * @param M world matrix of the parent node
    */
   void pass(node *root, const glm::mat4 &M = glm::mat4(1.0f));

   /** Removes all the instances (the list is rebuilt every frame) */
   void clear();

   /** Returns all the instances, lights first */
   const std::vector<instance> &getInstances() const;

   /** Returns the number of instances */
   size_t size() const;

   /**
    * Renders the list.
    * All the OpenGL lights are turned off first, then each enabled light gets the next free
    * slot (GL_LIGHT0..GL_LIGHT7) following the list order. Lights beyond the eighth are ignored
    * (limit of the fixed-function pipeline). Meshes are rendered after the lights.
    * @param C view matrix (inverse of the camera world matrix)
    * @return true on success
    */
   bool render(const glm::mat4 &C = glm::mat4(1.0f));

private:
   std::vector<instance> instances; ///< instances of the current frame, lights first
   size_t numLights{ 0 };           ///< number of lights at the head of the list
};

/** Alias with the class name used in the UML diagram */
using Instance = instance;
/** Alias with the class name used in the UML diagram */
using List = list;

} // end of namespace Eng::
