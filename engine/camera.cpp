/**
 * @file		camera.cpp
 * @brief	Camera classes implementation
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <source_location>

/**
 * Creates a camera with an identity projection matrix.
 * @param name name of the camera
 */
ENG_API Eng::camera::camera(const std::string &name) : node(name), projection{ glm::mat4(1.0f) }
{
#ifdef _DEBUG
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

/**
 * Gets the projection matrix.
 * @return projection matrix
 */
const glm::mat4 ENG_API &Eng::camera::getProjection() const
{
   return projection;
}

/**
 * Gets the view matrix, i.e. the inverse of the world matrix of the camera.
 * @return view matrix
 */
glm::mat4 ENG_API Eng::camera::getViewMatrix() const
{
   return glm::inverse(getWorldMatrix());
}

/**
 * Adapts the projection to the aspect ratio of the viewport. The default implementation does nothing.
 * @param aspectRatio viewport width divided by viewport height
 */
void ENG_API Eng::camera::setViewportAspect(float aspectRatio)
{
}

/**
 * A camera draws nothing: it only provides the view and projection matrices.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the camera
 * @return always true
 */
bool ENG_API Eng::camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}

/**
 * Creates a perspective camera with the default parameters.
 * @param name name of the camera
 */
ENG_API Eng::perspective_camera::perspective_camera(const std::string &name)
   : camera(name), fov{ 45.0f }, aspect{ 1.0f }, nearPlane{ 0.1f }, farPlane{ 100.0f }
{
   setPerspective(fov, aspect, 0.1f, 100.0f);
}

/**
 * Creates a perspective camera.
 * @param fov vertical field of view in degrees
 * @param aspect aspect ratio (width / height)
 * @param nearVal distance of the near clipping plane (must be greater than 0)
 * @param farVal distance of the far clipping plane
 * @param name name of the camera
 */
ENG_API Eng::perspective_camera::perspective_camera(float fov, float aspect, float nearVal, float farVal, const std::string &name)
   : camera(name), fov{ fov }, aspect{ aspect }, nearPlane{ nearVal }, farPlane{ farVal }
{
   setPerspective(fov, aspect, nearVal, farVal);
}

/**
 * Stores the parameters and rebuilds the projection matrix.
 * @param fov vertical field of view in degrees
 * @param aspect aspect ratio (width / height)
 * @param nearVal distance of the near clipping plane (must be greater than 0)
 * @param farVal distance of the far clipping plane
 */
void ENG_API Eng::perspective_camera::setPerspective(float fov, float aspect, float nearVal, float farVal)
{
   this->fov = fov;
   this->aspect = aspect;
   this->nearPlane = nearVal;
   this->farPlane = farVal;
   this->projection = glm::perspective(glm::radians(fov), aspect, nearVal, farVal);
}

/**
 * Changes only the aspect ratio and rebuilds the projection matrix.
 * @param aspectRatio new aspect ratio (width / height)
 */
void ENG_API Eng::perspective_camera::setAspectRatio(float aspectRatio)
{
   setPerspective(fov, aspectRatio, nearPlane, farPlane);
}

/**
 * Uses the aspect ratio of the viewport, so the image is not stretched.
 * @param aspectRatio viewport width divided by viewport height
 */
void ENG_API Eng::perspective_camera::setViewportAspect(float aspectRatio)
{
   setAspectRatio(aspectRatio);
}

/**
 * Gets the vertical field of view.
 * @return field of view in degrees
 */
float ENG_API Eng::perspective_camera::getFov() const { return fov; }

/**
 * Gets the aspect ratio.
 * @return aspect ratio (width / height)
 */
float ENG_API Eng::perspective_camera::getAspect() const { return aspect; }

/**
 * Gets the distance of the near clipping plane.
 * @return near plane distance
 */
float ENG_API Eng::perspective_camera::getNear() const { return nearPlane; }

/**
 * Gets the distance of the far clipping plane.
 * @return far plane distance
 */
float ENG_API Eng::perspective_camera::getFar() const { return farPlane; }

/**
 * A camera draws nothing.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the camera
 * @return always true
 */
bool ENG_API Eng::perspective_camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}

/**
 * Creates an orthographic camera with the volume [-1, 1] on every axis.
 * @param name name of the camera
 */
ENG_API Eng::orthographic_camera::orthographic_camera(const std::string &name)
   : camera(name), left{ -1.0f }, right{ 1.0f }, bottom{ -1.0f }, top{ 1.0f }, nearPlane{ -1.0f }, farPlane{ 1.0f }
{
   setOrtho(left, right, bottom, top, -1.0f, 1.0f);
}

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
ENG_API Eng::orthographic_camera::orthographic_camera(float left, float right, float bottom, float top, float nearVal, float farVal, const std::string &name)
   : camera(name), left{ left }, right{ right }, bottom{ bottom }, top{ top }, nearPlane{ nearVal }, farPlane{ farVal }
{
   setOrtho(left, right, bottom, top, nearVal, farVal);
}

/**
 * Stores the borders of the view volume and rebuilds the projection matrix.
 * @param left left border
 * @param right right border
 * @param bottom bottom border
 * @param top top border
 * @param nearVal distance of the near clipping plane
 * @param farVal distance of the far clipping plane
 */
void ENG_API Eng::orthographic_camera::setOrtho(float left, float right, float bottom, float top, float nearVal, float farVal)
{
   this->left = left;
   this->right = right;
   this->bottom = bottom;
   this->top = top;
   this->nearPlane = nearVal;
   this->farPlane = farVal;
   this->projection = glm::ortho(left, right, bottom, top, nearVal, farVal);
}

/**
 * Keeps the vertical extent and the horizontal center, and adapts the width to the viewport.
 * @param aspectRatio viewport width divided by viewport height
 */
void ENG_API Eng::orthographic_camera::setViewportAspect(float aspectRatio)
{
   float centerX = (left + right) * 0.5f;
   float halfWidth = (top - bottom) * 0.5f * aspectRatio;
   setOrtho(centerX - halfWidth, centerX + halfWidth, bottom, top, nearPlane, farPlane);
}

/**
 * Gets the distance of the near clipping plane.
 * @return near plane distance
 */
float ENG_API Eng::orthographic_camera::getNear() const { return nearPlane; }

/**
 * Gets the distance of the far clipping plane.
 * @return far plane distance
 */
float ENG_API Eng::orthographic_camera::getFar() const { return farPlane; }

/**
 * Gets the left border of the view volume.
 * @return left border
 */
float ENG_API Eng::orthographic_camera::getLeft() const { return left; }

/**
 * Gets the right border of the view volume.
 * @return right border
 */
float ENG_API Eng::orthographic_camera::getRight() const { return right; }

/**
 * Gets the bottom border of the view volume.
 * @return bottom border
 */
float ENG_API Eng::orthographic_camera::getBottom() const { return bottom; }

/**
 * Gets the top border of the view volume.
 * @return top border
 */
float ENG_API Eng::orthographic_camera::getTop() const { return top; }

/**
 * A camera draws nothing.
 * @param C inverse of the camera matrix (view matrix)
 * @param M world matrix of the camera
 * @return always true
 */
bool ENG_API Eng::orthographic_camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}
