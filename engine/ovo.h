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

/**
 * @brief Chunk ids of the OVO file format.
 */
class OvObject
{
public:
   /** Type of a chunk: the first 4 bytes of every chunk */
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

/**
 * @brief Mesh subtypes and physics data of the OVO file format.
 */
class OvMesh
{
public:
   /** Kind of mesh stored in a MESH chunk */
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
      unsigned char type;                   ///< kind of physical object (static, dynamic, ...)
      unsigned char contCollisionDetection; ///< continuous collision detection flag
      unsigned char collideWithRBodies;     ///< collision with rigid bodies flag
      unsigned char hullType;               ///< kind of collision hull

      // Vector data
      glm::vec3 massCenter;                 ///< center of mass

      // Mesh properties
      float mass;                           ///< mass
      float staticFriction;                 ///< static friction coefficient
      float dynamicFriction;                ///< dynamic friction coefficient
      float bounciness;                     ///< restitution coefficient
      float linearDamping;                  ///< linear damping
      float angularDamping;                 ///< angular damping
      unsigned int nrOfHulls;               ///< number of collision hulls that follow
      unsigned int _pad;                    ///< padding

      void *physObj;                        ///< runtime pointer, unused in the file
      void *hull;                           ///< runtime pointer, unused in the file
   };
};

/**
 * @brief Light subtypes of the OVO file format.
 */
class OvLight
{
public:
   /** Kind of light stored in a LIGHT chunk */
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
