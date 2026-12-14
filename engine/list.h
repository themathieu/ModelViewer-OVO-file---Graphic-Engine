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

/**
 * @brief Element of the render list: a node together with the world matrix computed for the current frame.
 */
struct ENG_API instance
{
   node *nodePtr{ nullptr };           ///< node to render (not owned)
   glm::mat4 nodeWorldMatrix{ 1.0f };  ///< world matrix of the node
};

/**
 * @brief Render list: a flat list of instances, rebuilt every frame by a recursive visit of the scene graph,
 * then rendered in order with the camera view matrix. Lights are kept at the head of the list.
 */
class ENG_API list
{
public:
   // Const/dest:
   list(const std::string &name = "Unnamed_List");
   virtual ~list() = default;

   // Building:
   void pass(node *root, const glm::mat4 &M = glm::mat4(1.0f));
   void clear();

   // Get:
   const std::vector<instance> &getInstances() const;
   int getNumActiveLights() const; 

   // Rendering:
   bool render(const glm::mat4 &C = glm::mat4(1.0f));

private:
   std::vector<instance> instances; ///< instances of the current frame, lights first
   size_t numLights{ 0 };           ///< number of lights at the head of the list
   int numActiveLights{ 0 };        ///< lights that got an OpenGL slot in the last render
};

} // end of namespace Eng::
