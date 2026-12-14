/**
 * @file		list.cpp
 * @brief	Linear rendering list implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "list.h"
#include <iostream>
#include <source_location>
#include "light.h"

/**
 * Creates an empty render list.
 * @param name name of the list (only used in debug messages)
 */
ENG_API Eng::list::list(const std::string &name)
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

/**
 * Recursively visits the scene graph and appends its nodes to the list.
 * Lights are inserted at the head of the list and every other node at the tail,
 * so that lights are always configured before the meshes are drawn (no sorting needed).
 * @param root current node
 * @param M world matrix of the parent node
 */
void ENG_API Eng::list::pass(node *root, const glm::mat4 &M)
{
   if (!root)
      return;

   // M_world = M_parent * M_local
   glm::mat4 currentWorldMatrix = M * root->getMatrix();

   instance inst;
   inst.nodePtr = root;
   inst.nodeWorldMatrix = currentWorldMatrix;

   if (dynamic_cast<light *>(root))
   {
      instances.insert(instances.begin() + numLights, inst);   // lights go first
      numLights++;
   }
   else
      instances.push_back(inst);

   for (auto *child : root->getChildren())
      pass(child, currentWorldMatrix);
}

/**
 * Removes all the instances (the list is rebuilt every frame).
 */
void ENG_API Eng::list::clear()
{
   instances.clear();
   numLights = 0;
}

/**
 * Gets all the instances of the current frame.
 * @return instances, lights first
 */
const std::vector<Eng::instance> ENG_API &Eng::list::getInstances() const
{
   return instances;
}

/**
 * Gets the number of lights that got an OpenGL slot during the last render.
 * @return number of active lights (0 to light::MAX_LIGHTS)
 */
int ENG_API Eng::list::getNumActiveLights() const { return numActiveLights; }

/**
 * Renders the list.
 * All the OpenGL lights are turned off first, then each enabled light gets the next free
 * slot (GL_LIGHT0..GL_LIGHT7) following the list order. Lights beyond the eighth are ignored. 
 * Meshes are rendered after the lights.
 * @param C view matrix (inverse of the camera world matrix)
 * @return true on success
 */
bool ENG_API Eng::list::render(const glm::mat4 &C)
{
   light::disableAll();
   int nextSlot = 0;

   for (auto &inst : instances)
   {
      if (!inst.nodePtr)
         continue;

      if (auto *l = dynamic_cast<light *>(inst.nodePtr))
      {
         // Lights turned off, or beyond the available slots, get no slot: they are still rendered
         // (to draw their marker), but they do not set up any OpenGL light
         if (l->isEnabled() && nextSlot < light::MAX_LIGHTS)
            l->setLightNumber(nextSlot++);
         else
            l->setLightNumber(-1);
      }

      inst.nodePtr->render(C, inst.nodeWorldMatrix);
   }

   numActiveLights = nextSlot;

   return true;
}
