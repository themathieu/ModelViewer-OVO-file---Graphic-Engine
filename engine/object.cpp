/**
 * @file		object.cpp
 * @brief	Base abstract class implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "object.h"
#include <iostream>
#include <source_location>

unsigned int Eng::object::globalId = 0;

/**
 * Creates an object and assigns it the next free unique ID.
 * @param name name of the object
 */
ENG_API Eng::object::object(const std::string &name)
   : id{ ++globalId }, name{ name }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (id: " << id << ", name: " << name << ") invoked" << std::endl;
#endif
}

/**
 * Move constructor: the ID is transferred and the source object is left with ID 0.
 * @param other object to move from
 */
ENG_API Eng::object::object(object &&other) noexcept
   : id{ other.id }, name{ std::move(other.name) }
{
   other.id = 0;
}

/**
 * Move assignment: the ID is transferred and the source object is left with ID 0.
 * @param other object to move from
 * @return reference to this object
 */
Eng::object ENG_API &Eng::object::operator=(object &&other) noexcept
{
   if (this != &other)
   {
      id = other.id;
      name = std::move(other.name);
      other.id = 0;
   }
   return *this;
}

/**
 * Gets the unique ID of the object.
 * @return unique ID (0 if the object has been moved)
 */
unsigned int ENG_API Eng::object::getId() const
{
   return id;
}

/**
 * Gets the name of the object.
 * @return name of the object
 */
const std::string ENG_API &Eng::object::getName() const
{
   return name;
}

/**
 * Sets the name of the object.
 * @param name new name
 */
void ENG_API Eng::object::setName(const std::string &name)
{
   this->name = name;
}
