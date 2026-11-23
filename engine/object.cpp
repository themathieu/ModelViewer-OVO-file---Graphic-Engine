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

ENG_API Eng::object::object(const std::string &name) 
   : id{ ++globalId }, name{ name }
{
#ifdef _DEBUG   
   std::cout << "[+] " << std::source_location::current().function_name() << " (id: " << id << ", name: " << name << ") invoked" << std::endl;
#endif
}

ENG_API Eng::object::object(object &&other) noexcept
   : id{ other.id }, name{ std::move(other.name) }
{
   other.id = 0;
}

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

unsigned int ENG_API Eng::object::getId() const
{
   return id;
}

const std::string ENG_API &Eng::object::getName() const
{
   return name;
}

void ENG_API Eng::object::setName(const std::string &name)
{
   this->name = name;
}
