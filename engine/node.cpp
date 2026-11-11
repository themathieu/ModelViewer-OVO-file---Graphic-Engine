#include "node.h"
#include <algorithm>

Eng::node::node(const std::string& name) : object(name), matrix{ 1.0f }, parent{ nullptr } {}

Eng::node::~node()
{
   for (node* c : children)
      c->parent = nullptr;                       // i figli non puntano a un genitore morto
}

void Eng::node::setMatrix(const glm::mat4& m) { matrix = m; }
glm::mat4 Eng::node::getMatrix() const { return matrix; }

glm::mat4 Eng::node::getFinalMatrix() const
{
   if (parent == nullptr)
      return matrix;
   return parent->getFinalMatrix() * matrix;
}

bool Eng::node::addChild(node* n)
{
   if (n == nullptr || n->parent != nullptr)
      return false;
   for (const node* a = this; a != nullptr; a = a->parent)
      if (a == n)                                // eviterebbe un ciclo
         return false;
   children.push_back(n);
   n->parent = this;
   return true;
}

bool Eng::node::removeChild(node* n)
{
   auto it = std::find(children.begin(), children.end(), n);
   if (it == children.end())
      return false;
   (*it)->parent = nullptr;
   children.erase(it);
   return true;
}

Eng::node* Eng::node::getParent() const { return parent; }
unsigned int Eng::node::getNumberOfChildren() const { return (unsigned int)children.size(); }

Eng::node* Eng::node::getChild(unsigned int i) const
{
   return i < children.size() ? children[i] : nullptr;
}

Eng::node* Eng::node::find(const std::string& name)
{
   if (getName() == name)
      return this;
   for (node* c : children)
      if (node* found = c->find(name))
         return found;
   return nullptr;
}

void Eng::node::render(const glm::mat4& C, const glm::mat4& M)
{
   glm::mat4 world = M * matrix;                 // M = matrice del genitore
   for (node* c : children)
      c->render(C, world);
}