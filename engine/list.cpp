#include "list.h"
#include "node.h"

#include <algorithm>


// parte ricorsiva
void ENG_API Eng::List::pass(node* n, const glm::mat4& M)
{
   if (n == nullptr)
      return;

   // World matrix = parent world matrix * local matrix:
   const glm::mat4 world = M * n->getMatrix();

   Instance inst;
   inst.nodePtr = n;
   inst.nodeWorldMatrix = world;
   
   instances.push_back(inst);

   // Ricorsione dei figli
   for (unsigned int i = 0; i < n->getNumberOfChildren(); i++)
      pass(n->getChild(i), world);
}

void ENG_API Eng::List::clear()
{
   instances.clear();
}

void ENG_API Eng::List::render(const glm::mat4& C)
{
   for (const Instance& inst : instances)
      inst.nodePtr->render(C, inst.nodeWorldMatrix);
}