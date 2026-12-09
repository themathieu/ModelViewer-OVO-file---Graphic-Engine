/**
 * @file		ovo.h
 * @brief	OVO file format definitions (chunk ids, subtypes, physics data), used only inside the engine
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include <glm/glm.hpp>

/** Chunk ids of the OVO file format */
class OvObject
{
public:
   enum class Type : int
   {
      // Foundation types:
      OBJECT = 0,
      NODE,
      OBJECT2D,
      OBJECT3D,
      LIST,

      // Derived classes:
      BUFFER,
      SHADER,
      TEXTURE,
      FILTER,
      MATERIAL,
      FBO,
      QUAD,
      BOX,
      SKYBOX,
      FONT,
      CAMERA,
      LIGHT,
      BONE,
      MESH,
      SKINNED,
      INSTANCED,
      PIPELINE,
      EMITTER,

      // Animation type:
      ANIM,

      // Physics related:
      PHYSICS,

      // Terminator:
      LAST,
   };
};

/** Mesh subtypes and physics data of the OVO file format */
class OvMesh
{
public:
   enum class Subtype : int
   {
      // Foundation types:
      DEFAULT = 0,
      NORMALMAPPED,
      TESSELLATED,

      // Terminator:
      LAST,
   };

   /** Mesh physics properties, as stored in the file */
   struct PhysProps
   {
      unsigned char type;
      unsigned char contCollisionDetection;
      unsigned char collideWithRBodies;
      unsigned char hullType;

      // Vector data
      glm::vec3 massCenter;

      // Mesh properties
      float mass;
      float staticFriction;
      float dynamicFriction;
      float bounciness;
      float linearDamping;
      float angularDamping;
      unsigned int nrOfHulls;
      unsigned int _pad;

      void *physObj;
      void *hull;
   };
};

/** Light subtypes of the OVO file format */
class OvLight
{
public:
   enum class Subtype : int
   {
      // Foundation types:
      OMNI = 0,
      DIRECTIONAL,
      SPOT,

      // Terminator:
      LAST,
   };
};
