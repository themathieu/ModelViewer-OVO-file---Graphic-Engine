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

bool ENG_API Eng::camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}

ENG_API Eng::perspective_camera::perspective_camera(const std::string &name)
   : camera(name), fov{ 45.0f }, aspect{ 1.0f }
{
   setPerspective(fov, aspect, 0.1f, 100.0f);
}

ENG_API Eng::perspective_camera::perspective_camera(float fov, float aspect, float nearVal, float farVal, const std::string &name)
   : camera(name), fov{ fov }, aspect{ aspect }
{
   setPerspective(fov, aspect, nearVal, farVal);
}

ENG_API Eng::perspective_camera::perspective_camera(const std::string &name, float fov, float aspect, float nearVal, float farVal)
   : camera(name), fov{ fov }, aspect{ aspect }
{
   setPerspective(fov, aspect, nearVal, farVal);
}

void ENG_API Eng::perspective_camera::setPerspective(float fov, float aspect, float nearVal, float farVal)
{
   this->fov = fov;
   this->aspect = aspect;
   this->projection = glm::perspective(glm::radians(fov), aspect, nearVal, farVal);
}

void ENG_API Eng::perspective_camera::setAspectRatio(float aspectRatio)
{
   this->aspect = aspectRatio;
   this->projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
}

float ENG_API Eng::perspective_camera::getFov() const { return fov; }
float ENG_API Eng::perspective_camera::getAspect() const { return aspect; }

bool ENG_API Eng::perspective_camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}

ENG_API Eng::orthographic_camera::orthographic_camera(const std::string &name)
   : camera(name), left{ -1.0f }, right{ 1.0f }, bottom{ -1.0f }, top{ 1.0f }
{
   setOrtho(left, right, bottom, top, -1.0f, 1.0f);
}

ENG_API Eng::orthographic_camera::orthographic_camera(float left, float right, float bottom, float top, float nearVal, float farVal, const std::string &name)
   : camera(name), left{ left }, right{ right }, bottom{ bottom }, top{ top }
{
   setOrtho(left, right, bottom, top, nearVal, farVal);
}

ENG_API Eng::orthographic_camera::orthographic_camera(const std::string &name, float left, float right, float bottom, float top, float nearVal, float farVal)
   : camera(name), left{ left }, right{ right }, bottom{ bottom }, top{ top }
{
   setOrtho(left, right, bottom, top, nearVal, farVal);
}

void ENG_API Eng::orthographic_camera::setOrtho(float left, float right, float bottom, float top, float nearVal, float farVal)
{
   this->left = left;
   this->right = right;
   this->bottom = bottom;
   this->top = top;
   this->projection = glm::ortho(left, right, bottom, top, nearVal, farVal);
}

float ENG_API Eng::orthographic_camera::getLeft() const { return left; }
float ENG_API Eng::orthographic_camera::getRight() const { return right; }
float ENG_API Eng::orthographic_camera::getBottom() const { return bottom; }
float ENG_API Eng::orthographic_camera::getTop() const { return top; }

bool ENG_API Eng::orthographic_camera::render(const glm::mat4 &C, const glm::mat4 &M)
{
   return true;
}
