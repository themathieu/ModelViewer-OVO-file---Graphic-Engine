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

ENG_API Eng::node::node(const std::string &name) 
   : object(name), matrix{ glm::mat4(1.0f) }, parent{ nullptr }
{
#ifdef _DEBUG   
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

ENG_API Eng::node::~node()
{
#ifdef _DEBUG   
   std::cout << "[-] " << std::source_location::current().function_name() << " (" << getName() << ") invoked" << std::endl;
#endif

   if (parent)
      parent->removeChild(this);
}

ENG_API Eng::node::node(node &&other) noexcept
   : object(std::move(other)), 
     matrix{ other.matrix }, 
     parent{ other.parent }, 
     children{ std::move(other.children) }
{
   other.matrix = glm::mat4(1.0f);
   other.parent = nullptr;

   for (auto *child : children)
   {
      if (child)
         child->parent = this;
   }
}

Eng::node ENG_API &Eng::node::operator=(node &&other) noexcept
{
   if (this != &other)
   {
      object::operator=(std::move(other));
      matrix = other.matrix;
      parent = other.parent;
      children = std::move(other.children);

      other.matrix = glm::mat4(1.0f);
      other.parent = nullptr;

      for (auto *child : children)
      {
         if (child)
            child->parent = this;
      }
   }
   return *this;
}

const glm::mat4 ENG_API &Eng::node::getMatrix() const
{
   return matrix;
}

void ENG_API Eng::node::setMatrix(const glm::mat4 &matrix)
{
   this->matrix = matrix;
}

glm::mat4 ENG_API Eng::node::getWorldMatrix() const
{
   if (parent)
      return parent->getWorldMatrix() * matrix;
   return matrix;
}

Eng::node ENG_API *Eng::node::getParent() const
{
   return parent;
}

void ENG_API Eng::node::setParent(node *parent)
{
   this->parent = parent;
}

void ENG_API Eng::node::addChild(node *child)
{
   if (!child || child == this)
      return;

   if (child->parent && child->parent != this)
      child->parent->removeChild(child);

   child->parent = this;
   children.push_back(child);
}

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

const std::vector<Eng::node *> ENG_API &Eng::node::getChildren() const
{
   return children;
}

bool ENG_API Eng::node::render(const glm::mat4 &parentMatrix)
{
   return true;
}
