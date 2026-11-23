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

ENG_API Eng::list::list(const std::string &name) 
   : object(name)
{
#ifdef _DEBUG   
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

void ENG_API Eng::list::pass(node *root, const glm::mat4 &M)
{
   if (!root)
      return;

   glm::mat4 currentWorldMatrix = M * root->getMatrix();

   instance inst;
   inst.nodePtr = root;
   inst.nodeWorldMatrix = currentWorldMatrix;
   instances.push_back(inst);

   for (auto *child : root->getChildren())
   {
      if (child)
         pass(child, currentWorldMatrix);
   }
}

void ENG_API Eng::list::clear()
{
   instances.clear();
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
   for (auto &inst : instances)
   {
      if (inst.nodePtr)
      {
         glm::mat4 modelview = C * inst.nodeWorldMatrix;
         inst.nodePtr->render(modelview);
      }
   }

   return true;
}
