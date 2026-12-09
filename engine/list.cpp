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

ENG_API Eng::list::list(const std::string &name)
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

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

void ENG_API Eng::list::clear()
{
   instances.clear();
   numLights = 0;
}

const std::vector<Eng::instance> ENG_API &Eng::list::getInstances() const
{
   return instances;
}

size_t ENG_API Eng::list::size() const
{
   return instances.size();
}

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

   return true;
}
