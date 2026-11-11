#include "object.h"

unsigned int Eng::object::globalId = 0;           // definizione del membro statico (solo qui!)

Eng::object::object(const std::string& name) : id{ ++globalId }, name{ name } {}
Eng::object::~object() {}

unsigned int Eng::object::getId() const { return id; }
std::string Eng::object::getName() const { return name; }
void Eng::object::setName(const std::string& name) { this->name = name; }