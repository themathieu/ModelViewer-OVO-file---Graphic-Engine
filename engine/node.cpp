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

glm::mat4 ENG_API Eng::node::getFinalMatrix() const
{
   return getWorldMatrix();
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

unsigned int ENG_API Eng::node::getNumberOfChildren() const
{
   return static_cast<unsigned int>(children.size());
}

Eng::node ENG_API *Eng::node::getChild(unsigned int i) const
{
   return (i < children.size()) ? children[i] : nullptr;
}

const std::vector<Eng::node *> ENG_API &Eng::node::getChildren() const
{
   return children;
}

Eng::node ENG_API *Eng::node::find(const std::string &name)
{
   if (getName() == name)
      return this;

   for (auto *child : children)
   {
      if (child)
      {
         node *found = child->find(name);
         if (found)
            return found;
      }
   }
   return nullptr;
}

bool ENG_API Eng::node::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}
