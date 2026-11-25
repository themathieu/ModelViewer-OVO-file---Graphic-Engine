/**
 * @file		camera.cpp
 * @brief	Cameras (abstract base, orthographic, perspective)
 */
#include "camera.h"
#include <glm/gtc/matrix_transform.hpp>

/////////////////////////////// Camera ///////////////////////////////

Eng::Camera::Camera(const std::string &name, float nearPlane, float farPlane)
   : node(name), nearPlane{ nearPlane }, farPlane{ farPlane }, projectionMatrix{ 1.0f }
{}

Eng::Camera::~Camera() {}

glm::mat4 Eng::Camera::getInverseMatrix() const
{
   return glm::inverse(getFinalMatrix());
}

void Eng::Camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   node::render(C, M);                                  // a camera draws nothing: it only passes the matrix on
}

float Eng::Camera::getNearPlane() const { return nearPlane; }
float Eng::Camera::getFarPlane() const { return farPlane; }

//////////////////////////// OrthographicCamera ////////////////////////////

Eng::OrthographicCamera::OrthographicCamera(const std::string &name, float left, float right, float bottom, float top,
                                            float nearPlane, float farPlane)
   : Camera(name, nearPlane, farPlane), left{ left }, right{ right }, bottom{ bottom }, top{ top }
{
   projectionMatrix = glm::ortho(left, right, bottom, top, nearPlane, farPlane);
}

glm::mat4 Eng::OrthographicCamera::getProjectionMatrix() const { return projectionMatrix; }
float Eng::OrthographicCamera::getLeft() const { return left; }
float Eng::OrthographicCamera::getRight() const { return right; }
float Eng::OrthographicCamera::getBottom() const { return bottom; }
float Eng::OrthographicCamera::getTop() const { return top; }

///////////////////////////// PerspectiveCamera /////////////////////////////

Eng::PerspectiveCamera::PerspectiveCamera(const std::string &name, float fov, float aspectRatio,
                                          float nearPlane, float farPlane)
   : Camera(name, nearPlane, farPlane), fov{ fov }, aspectRatio{ aspectRatio }
{
   projectionMatrix = glm::perspective(fov, aspectRatio, nearPlane, farPlane);
}

glm::mat4 Eng::PerspectiveCamera::getProjectionMatrix() const { return projectionMatrix; }
float Eng::PerspectiveCamera::getFov() const { return fov; }
float Eng::PerspectiveCamera::getAspectRatio() const { return aspectRatio; }

void Eng::PerspectiveCamera::setAspectRatio(float aspectRatio)
{
   this->aspectRatio = aspectRatio;
   projectionMatrix = glm::perspective(fov, aspectRatio, nearPlane, farPlane);
}
