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

class ENG_API camera : public node
{
public:
   camera(const std::string &name = "Unnamed_Camera");
   virtual ~camera() = default;

   const glm::mat4 &getProjection() const;
   glm::mat4 getProjectionMatrix() const { return getProjection(); }
   void setProjection(const glm::mat4 &projection);
   virtual glm::mat4 getViewMatrix() const;
   glm::mat4 getInverseMatrix() const { return getViewMatrix(); }

   /**
    * Adapts the projection to the aspect ratio (width / height) of the viewport.
    * The default implementation does nothing.
    * @param aspectRatio viewport width divided by viewport height
    */
   virtual void setViewportAspect(float aspectRatio);

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

protected:
   glm::mat4 projection;
};

class ENG_API perspective_camera : public camera
{
public:
   perspective_camera(const std::string &name = "Unnamed_PerspectiveCamera");
   perspective_camera(float fov, float aspect, float nearVal, float farVal, const std::string &name = "Unnamed_PerspectiveCamera");
   perspective_camera(const std::string &name, float fov, float aspect, float nearVal, float farVal);
   virtual ~perspective_camera() = default;

   void setPerspective(float fov, float aspect, float nearVal, float farVal);

   float getFov() const;
   float getAspect() const;
   float getAspectRatio() const { return getAspect(); }
   float getNear() const;
   float getFar() const;
   void setAspectRatio(float aspectRatio);
   void setViewportAspect(float aspectRatio) override;

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   float fov;
   float aspect;
   float nearPlane;
   float farPlane;
};

class ENG_API orthographic_camera : public camera
{
public:
   orthographic_camera(const std::string &name = "Unnamed_OrthographicCamera");
   orthographic_camera(float left, float right, float bottom, float top, float nearVal, float farVal, const std::string &name = "Unnamed_OrthographicCamera");
   orthographic_camera(const std::string &name, float left, float right, float bottom, float top, float nearVal, float farVal);
   virtual ~orthographic_camera() = default;

   void setOrtho(float left, float right, float bottom, float top, float nearVal, float farVal);

   float getLeft() const;
   float getRight() const;
   float getBottom() const;
   float getTop() const;
   float getNear() const;
   float getFar() const;
   void setViewportAspect(float aspectRatio) override;

   using node::render;
   bool render(const glm::mat4 &C, const glm::mat4 &M) override;

private:
   float left;
   float right;
   float bottom;
   float top;
   float nearPlane;
   float farPlane;
};

using Camera = camera;
using PerspectiveCamera = perspective_camera;
using OrthographicCamera = orthographic_camera;

} // end of namespace Eng::
