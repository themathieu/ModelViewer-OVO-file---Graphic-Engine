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

ENG_API Eng::camera::camera(const std::string &name)
   : node(name), projection{ glm::mat4(1.0f) }
{
#ifdef _DEBUG   
   std::cout << "[+] " << std::source_location::current().function_name() << " (" << name << ") invoked" << std::endl;
#endif
}

const glm::mat4 ENG_API &Eng::camera::getProjection() const
{
   return projection;
}

void ENG_API Eng::camera::setProjection(const glm::mat4 &projection)
{
   this->projection = projection;
}

glm::mat4 ENG_API Eng::camera::getViewMatrix() const
{
   return glm::inverse(getWorldMatrix());
}

void ENG_API Eng::camera::setViewportAspect(float aspectRatio)
{
}

bool ENG_API Eng::camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}

ENG_API Eng::perspective_camera::perspective_camera(const std::string &name)
   : camera(name), fov{ 45.0f }, aspect{ 1.0f }, nearPlane{ 0.1f }, farPlane{ 100.0f }
{
   setPerspective(fov, aspect, 0.1f, 100.0f);
}

ENG_API Eng::perspective_camera::perspective_camera(float fov, float aspect, float nearVal, float farVal, const std::string &name)
   : camera(name), fov{ fov }, aspect{ aspect }, nearPlane{ nearVal }, farPlane{ farVal }
{
   setPerspective(fov, aspect, nearVal, farVal);
}

ENG_API Eng::perspective_camera::perspective_camera(const std::string &name, float fov, float aspect, float nearVal, float farVal)
   : camera(name), fov{ fov }, aspect{ aspect }, nearPlane{ nearVal }, farPlane{ farVal }
{
   setPerspective(fov, aspect, nearVal, farVal);
}

void ENG_API Eng::perspective_camera::setPerspective(float fov, float aspect, float nearVal, float farVal)
{
   this->fov = fov;
   this->aspect = aspect;
   this->nearPlane = nearVal;
   this->farPlane = farVal;
   this->projection = glm::perspective(glm::radians(fov), aspect, nearVal, farVal);
}

void ENG_API Eng::perspective_camera::setAspectRatio(float aspectRatio)
{
   setPerspective(fov, aspectRatio, nearPlane, farPlane);
}

void ENG_API Eng::perspective_camera::setViewportAspect(float aspectRatio)
{
   setAspectRatio(aspectRatio);
}

float ENG_API Eng::perspective_camera::getFov() const { return fov; }
float ENG_API Eng::perspective_camera::getAspect() const { return aspect; }
float ENG_API Eng::perspective_camera::getNear() const { return nearPlane; }
float ENG_API Eng::perspective_camera::getFar() const { return farPlane; }

bool ENG_API Eng::perspective_camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}

ENG_API Eng::orthographic_camera::orthographic_camera(const std::string &name)
   : camera(name), left{ -1.0f }, right{ 1.0f }, bottom{ -1.0f }, top{ 1.0f }, nearPlane{ -1.0f }, farPlane{ 1.0f }
{
   setOrtho(left, right, bottom, top, -1.0f, 1.0f);
}

ENG_API Eng::orthographic_camera::orthographic_camera(float left, float right, float bottom, float top, float nearVal, float farVal, const std::string &name)
   : camera(name), left{ left }, right{ right }, bottom{ bottom }, top{ top }, nearPlane{ nearVal }, farPlane{ farVal }
{
   setOrtho(left, right, bottom, top, nearVal, farVal);
}

ENG_API Eng::orthographic_camera::orthographic_camera(const std::string &name, float left, float right, float bottom, float top, float nearVal, float farVal)
   : camera(name), left{ left }, right{ right }, bottom{ bottom }, top{ top }, nearPlane{ nearVal }, farPlane{ farVal }
{
   setOrtho(left, right, bottom, top, nearVal, farVal);
}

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

void ENG_API Eng::orthographic_camera::setViewportAspect(float aspectRatio)
{
   // Keep the vertical extent and the horizontal center, adapt the width
   float centerX = (left + right) * 0.5f;
   float halfWidth = (top - bottom) * 0.5f * aspectRatio;
   setOrtho(centerX - halfWidth, centerX + halfWidth, bottom, top, nearPlane, farPlane);
}

float ENG_API Eng::orthographic_camera::getNear() const { return nearPlane; }
float ENG_API Eng::orthographic_camera::getFar() const { return farPlane; }

float ENG_API Eng::orthographic_camera::getLeft() const { return left; }
float ENG_API Eng::orthographic_camera::getRight() const { return right; }
float ENG_API Eng::orthographic_camera::getBottom() const { return bottom; }
float ENG_API Eng::orthographic_camera::getTop() const { return top; }

bool ENG_API Eng::orthographic_camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}
