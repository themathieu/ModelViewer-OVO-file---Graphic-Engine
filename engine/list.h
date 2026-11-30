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

struct ENG_API instance
{
   node *nodePtr{ nullptr };
   glm::mat4 nodeWorldMatrix{ 1.0f };
};

class ENG_API list
{
public:
   list(const std::string &name = "Unnamed_List");
   virtual ~list() = default;

   void pass(node *root, const glm::mat4 &M = glm::mat4(1.0f));
   void clear();

   const std::vector<instance> &getInstances() const;
   size_t size() const;

   bool render(const glm::mat4 &C = glm::mat4(1.0f));

private:
   std::vector<instance> instances;
   size_t numLights{ 0 }; // how many lights are in the list
};

using Instance = instance;
using List = list;

} // end of namespace Eng::
