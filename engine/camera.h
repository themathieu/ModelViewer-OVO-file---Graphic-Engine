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
 * @brief Abstract camera: a node whose world matrix places the viewer in the scene.
 * Stores the projection matrix and provides the view matrix (inverse of the world matrix).
 */
class ENG_API camera : public node
{
public:
   // Const/dest:
   camera(const std::string &name = "Unnamed_Camera");
   virtual ~camera() = default;

   // Projection:
   const glm::mat4 &getProjection() const;
   virtual void setViewportAspect(float aspectRatio);

   // View:
   virtual glm::mat4 getViewMatrix() const;

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

protected:
   glm::mat4 projection; ///< projection matrix
};

/**
 * @brief Camera with a perspective projection.
 */
class ENG_API perspective_camera : public camera
{
public:
   // Const/dest:
   perspective_camera(const std::string &name = "Unnamed_PerspectiveCamera");
   perspective_camera(float fov, float aspect, float nearVal, float farVal, const std::string &name = "Unnamed_PerspectiveCamera");
   virtual ~perspective_camera() = default;

   // Projection parameters:
   void setPerspective(float fov, float aspect, float nearVal, float farVal);
   float getFov() const;
   float getAspect() const;
   float getNear() const;
   float getFar() const;
   void setAspectRatio(float aspectRatio);
   void setViewportAspect(float aspectRatio) override;

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   float fov;       ///< vertical field of view in degrees
   float aspect;    ///< aspect ratio (width / height)
   float nearPlane; ///< distance of the near clipping plane
   float farPlane;  ///< distance of the far clipping plane
};

/**
 * @brief Camera with an orthographic (parallel) projection, used for the top/front/left views.
 */
class ENG_API orthographic_camera : public camera
{
public:
   // Const/dest:
   orthographic_camera(const std::string &name = "Unnamed_OrthographicCamera");
   orthographic_camera(float left, float right, float bottom, float top, float nearVal, float farVal, const std::string &name = "Unnamed_OrthographicCamera");
   virtual ~orthographic_camera() = default;

   // Projection parameters:
   void setOrtho(float left, float right, float bottom, float top, float nearVal, float farVal);
   float getLeft() const;
   float getRight() const;
   float getBottom() const;
   float getTop() const;
   float getNear() const;
   float getFar() const;
   void setViewportAspect(float aspectRatio) override;

   // Rendering:
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   float left;      ///< left border of the view volume
   float right;     ///< right border of the view volume
   float bottom;    ///< bottom border of the view volume
   float top;       ///< top border of the view volume
   float nearPlane; ///< distance of the near clipping plane
   float farPlane;  ///< distance of the far clipping plane
};

} // end of namespace Eng::
