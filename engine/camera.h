/**
 * @file		camera.h
 * @brief	Camera classes (abstract camera, perspective camera, orthographic camera)
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#pragma once

#include "api.h"
#include "node.h"
#include <glm/glm.hpp>
#include <string>

namespace Eng {

/**
 * Abstract camera: a node whose world matrix places the viewer in the scene.
 * Stores the projection matrix and provides the view matrix (inverse of the world matrix).
 */
class ENG_API camera : public node
{
public:
   /**
    * Creates a camera with an identity projection matrix.
    * @param name name of the camera
    */
   camera(const std::string &name = "Unnamed_Camera");
   virtual ~camera() = default;

   /** Returns the projection matrix */
   const glm::mat4 &getProjection() const;

   /** Returns the projection matrix (same as getProjection()) */
   glm::mat4 getProjectionMatrix() const { return getProjection(); }

   /** Sets the projection matrix directly */
   void setProjection(const glm::mat4 &projection);

   /** Returns the view matrix, i.e. the inverse of the world matrix of the camera */
   virtual glm::mat4 getViewMatrix() const;

   /** Returns the inverse of the camera matrix (same as getViewMatrix()) */
   glm::mat4 getInverseMatrix() const { return getViewMatrix(); }

   /**
    * Adapts the projection to the aspect ratio (width / height) of the viewport.
    * The default implementation does nothing.
    * @param aspectRatio viewport width divided by viewport height
    */
   virtual void setViewportAspect(float aspectRatio);

   using node::render;

   /** A camera draws nothing: it only provides the view and projection matrices */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

protected:
   glm::mat4 projection; ///< projection matrix
};

/** Camera with a perspective projection (default: 45 degrees fov, aspect 1, near 0.1, far 100) */
class ENG_API perspective_camera : public camera
{
public:
   /**
    * Creates a perspective camera with the default parameters.
    * @param name name of the camera
    */
   perspective_camera(const std::string &name = "Unnamed_PerspectiveCamera");

   /**
    * Creates a perspective camera.
    * @param fov vertical field of view in degrees
    * @param aspect aspect ratio (width / height)
    * @param nearVal distance of the near clipping plane (must be greater than 0)
    * @param farVal distance of the far clipping plane
    * @param name name of the camera
    */
   perspective_camera(float fov, float aspect, float nearVal, float farVal, const std::string &name = "Unnamed_PerspectiveCamera");

   /**
    * Creates a perspective camera (same as the previous constructor, with the name first).
    * @param name name of the camera
    * @param fov vertical field of view in degrees
    * @param aspect aspect ratio (width / height)
    * @param nearVal distance of the near clipping plane (must be greater than 0)
    * @param farVal distance of the far clipping plane
    */
   perspective_camera(const std::string &name, float fov, float aspect, float nearVal, float farVal);
   virtual ~perspective_camera() = default;

   /**
    * Stores the parameters and rebuilds the projection matrix.
    * @param fov vertical field of view in degrees
    * @param aspect aspect ratio (width / height)
    * @param nearVal distance of the near clipping plane (must be greater than 0)
    * @param farVal distance of the far clipping plane
    */
   void setPerspective(float fov, float aspect, float nearVal, float farVal);

   /** Returns the vertical field of view in degrees */
   float getFov() const;

   /** Returns the aspect ratio (width / height) */
   float getAspect() const;

   /** Returns the aspect ratio (same as getAspect()) */
   float getAspectRatio() const { return getAspect(); }

   /** Returns the distance of the near clipping plane */
   float getNear() const;

   /** Returns the distance of the far clipping plane */
   float getFar() const;

   /** Changes only the aspect ratio and rebuilds the projection matrix */
   void setAspectRatio(float aspectRatio);

   /** Uses the aspect ratio of the viewport, so the image is not stretched */
   void setViewportAspect(float aspectRatio) override;

   using node::render;

   /** A camera draws nothing */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   float fov;       ///< vertical field of view in degrees
   float aspect;    ///< aspect ratio (width / height)
   float nearPlane; ///< distance of the near clipping plane
   float farPlane;  ///< distance of the far clipping plane
};

/** Camera with an orthographic (parallel) projection, used for the top/front/left views */
class ENG_API orthographic_camera : public camera
{
public:
   /**
    * Creates an orthographic camera with the volume [-1, 1] on every axis.
    * @param name name of the camera
    */
   orthographic_camera(const std::string &name = "Unnamed_OrthographicCamera");

   /**
    * Creates an orthographic camera.
    * @param left left border of the view volume
    * @param right right border of the view volume
    * @param bottom bottom border of the view volume
    * @param top top border of the view volume
    * @param nearVal distance of the near clipping plane
    * @param farVal distance of the far clipping plane
    * @param name name of the camera
    */
   orthographic_camera(float left, float right, float bottom, float top, float nearVal, float farVal, const std::string &name = "Unnamed_OrthographicCamera");

   /**
    * Creates an orthographic camera (same as the previous constructor, with the name first).
    * @param name name of the camera
    * @param left left border of the view volume
    * @param right right border of the view volume
    * @param bottom bottom border of the view volume
    * @param top top border of the view volume
    * @param nearVal distance of the near clipping plane
    * @param farVal distance of the far clipping plane
    */
   orthographic_camera(const std::string &name, float left, float right, float bottom, float top, float nearVal, float farVal);
   virtual ~orthographic_camera() = default;

   /**
    * Stores the borders of the view volume and rebuilds the projection matrix.
    * @param left left border
    * @param right right border
    * @param bottom bottom border
    * @param top top border
    * @param nearVal distance of the near clipping plane
    * @param farVal distance of the far clipping plane
    */
   void setOrtho(float left, float right, float bottom, float top, float nearVal, float farVal);

   /** Returns the left border of the view volume */
   float getLeft() const;

   /** Returns the right border of the view volume */
   float getRight() const;

   /** Returns the bottom border of the view volume */
   float getBottom() const;

   /** Returns the top border of the view volume */
   float getTop() const;

   /** Returns the distance of the near clipping plane */
   float getNear() const;

   /** Returns the distance of the far clipping plane */
   float getFar() const;

   /** Keeps the vertical extent and the horizontal center, and adapts the width to the viewport */
   void setViewportAspect(float aspectRatio) override;

   using node::render;

   /** A camera draws nothing */
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   float left;      ///< left border of the view volume
   float right;     ///< right border of the view volume
   float bottom;    ///< bottom border of the view volume
   float top;       ///< top border of the view volume
   float nearPlane; ///< distance of the near clipping plane
   float farPlane;  ///< distance of the far clipping plane
};

/** Alias with the class name used in the UML diagram */
using Camera = camera;
/** Alias with the class name used in the UML diagram */
using PerspectiveCamera = perspective_camera;
/** Alias with the class name used in the UML diagram */
using OrthographicCamera = orthographic_camera;

} // end of namespace Eng::
