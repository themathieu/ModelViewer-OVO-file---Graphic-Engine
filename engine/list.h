#pragma once

#include "engine.h" 
#include <vector>

namespace Eng {

   class node;

   
   // Istanza di un nodo nella scena, cioè quel nodo con sua posizione finale
   struct Instance
   {
      node* nodePtr = nullptr;
      glm::mat4 nodeWorldMatrix = glm::mat4(1.0f);
   };

   // Render list -> la lista si ricostruisce a ogni frame
   class ENG_API List
   {
   public:
      List() = default;
      ~List() = default;

      // Visita il sottoalbero con radice in n, accumulando le matrici di mondo:
      void pass(node* n, const glm::mat4& M = glm::mat4(1.0f));

      // Svuota la lista (da chiamare all'inizio di ogni frame):
      void clear();

      
      void render(const glm::mat4& C); // C = camera (view) matrix:

      size_t size() const { return instances.size(); }

   private:
      std::vector<Instance> instances;
   };

} 
