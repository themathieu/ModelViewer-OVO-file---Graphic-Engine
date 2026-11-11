/**
 * @file		camera.h
 * @brief	Cameras (abstract base, orthographic, perspective)
 */
#pragma once

#include "node.h"

namespace Eng {

/**
 * @brief Abstract camera: a Node (its matrix = position/orientation in the world) plus a projection.
 */
class ENG_API Camera : public node
{
public:
   Camera(const std::string &name, float nearPlane, float farPlane);
   ~Camera() override;

   glm::mat4 getInverseMatrix() const;                  // view matrix = inverse of the camera's world matrix
   void render(const glm::mat4 &C, const glm::mat4 &M) override;
   virtual glm::mat4 getProjectionMatrix() const = 0;
   float getNearPlane() const;
   float getFarPlane() const;

protected:
   float nearPlane;
   float farPlane;
   glm::mat4 projectionMatrix;                          // computed by the derived classes
};


/**
 * @brief Orthographic camera (box-shaped view volume).
 */
class ENG_API OrthographicCamera : public Camera
{
public:
   OrthographicCamera(const std::string &name, float left, float right, float bottom, float top,
                      float nearPlane, float farPlane);

   glm::mat4 getProjectionMatrix() const override;
   float getLeft() const;
   float getRight() const;
   float getBottom() const;
   float getTop() const;

private:
   float left, right, bottom, top;
};


/**
 * @brief Perspective camera (frustum-shaped view volume).
 */
class ENG_API PerspectiveCamera : public Camera
{
public:
   /** @param fov vertical field of view in RADIANS */
   PerspectiveCamera(const std::string &name, float fov, float aspectRatio, float nearPlane, float farPlane);

   glm::mat4 getProjectionMatrix() const override;
   float getFov() const;
   float getAspectRatio() const;
   void setAspectRatio(float aspectRatio);              // not in the UML: needed when the window is resized

private:
   float fov;
   float aspectRatio;
};

} // end of namespace Eng::
