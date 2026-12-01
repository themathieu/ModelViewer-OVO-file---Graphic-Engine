/**
 * @file		main.cpp
 * @brief	Client application (that uses the graphics engine)
 *
 * @author	Dennis Brancaleoni (C) SUPSI [dennis.brancaleoni@supsi.ch]
 * @author	Fabiana Gaglioti (C) SUPSI [fabiana.gaglioti@supsi.ch]
 * @author	Matteo Dossi (C) SUPSI [matteo.dossi@supsi.ch]
 */
#include "engine.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

void keyboardCallback(unsigned char key, int mouseX, int mouseY)
{
   std::cout << "[key: " << key << "]" << std::endl;
}

int main(int argc, char *argv[])
{
   Eng::Base &eng = Eng::Base::getInstance();
   eng.init("OpenGL Scenegraph Engine - Group 3", 800, 600);
   eng.setKeyboardCallback(keyboardCallback);
   eng.setBackgroundColor(glm::vec3(0.1f, 0.1f, 0.15f));

   Eng::perspective_camera cam(45.0f, 800.0f / 600.0f, 0.1f, 100.0f, "MainCamera");
   cam.setMatrix(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 2.0f, 10.0f)));

   Eng::node root("Root");

   Eng::omni_light light("PointLight", 0);
   light.setMatrix(glm::translate(glm::mat4(1.0f), glm::vec3(3.0f, 4.0f, 2.0f)));
   light.setDiffuse(glm::vec4(1.0f, 0.9f, 0.8f, 1.0f));
   light.setSpecular(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
   root.addChild(&light);

   Eng::material redMat("RedMaterial");
   redMat.setAmbient(glm::vec4(0.2f, 0.05f, 0.05f, 1.0f));
   redMat.setDiffuse(glm::vec4(0.8f, 0.1f, 0.1f, 1.0f));
   redMat.setSpecular(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
   redMat.setShininess(32.0f);

   Eng::mesh cube("TestCube");
   cube.makeCube(2.0f);
   cube.setMaterial(&redMat);
   root.addChild(&cube);

   Eng::list renderList("FrameList");
   float rotationAngle = 0.0f;

   while (eng.isRunning())
   {
      eng.clearWindow();

      rotationAngle += 0.5f;
      cube.setMatrix(glm::rotate(glm::mat4(1.0f), glm::radians(rotationAngle), glm::vec3(0.0f, 1.0f, 0.5f)));

      renderList.clear();
      renderList.pass(&root);
      eng.render(cam, renderList);

      eng.swapBuffers();
   }

   eng.free();
   return 0;
}
