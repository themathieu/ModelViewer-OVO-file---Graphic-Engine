/**
 * @file		object.h
 * @brief	Base class of every engine entity (nodes, meshes, cameras...)
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "engine.h"      // ENG_API, glm
#include <string>

namespace Eng {

   /**
    * @brief Abstract base class: gives every engine object a unique id and a name.
    */
   class ENG_API object
   {
   public:
      // Const/dest:
      object(const std::string& name);
      virtual ~object();                       // virtual: si cancella tramite puntatore a Object

      // Un id deve essere unico: niente copie
      object(const object&) = delete;
      object& operator=(const object&) = delete;

      // Getters/setters:
      unsigned int getId() const;
      std::string getName() const;
      void setName(const std::string& name);

      // Rendering (pure virtual => classe astratta):
      virtual void render(const glm::mat4& C, const glm::mat4& M) = 0;

   private:
      static unsigned int generateID();        // incrementa e ritorna il contatore

      static unsigned int nextId;              // contatore globale statico (condiviso da tutti gli Object)
      unsigned int id;                         // id di QUESTO oggetto
      std::string name;
   };

} // end of namespace Eng::