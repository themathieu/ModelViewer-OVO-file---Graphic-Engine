#include "object.h"

unsigned int Eng::object::nextId = 1;            // definizione del membro statico (solo qui!)

unsigned int Eng::object::generateID() { return nextId++; }

Eng::object::object(const std::string& name) : id{ generateID() }, name{ name } {}
Eng::object::~object() {}

unsigned int Eng::object::getId() const { return id; }
std::string Eng::object::getName() const { return name; }
void Eng::object::setName(const std::string& name) { this->name = name; }