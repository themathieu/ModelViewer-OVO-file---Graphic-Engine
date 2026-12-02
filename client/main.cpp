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
	static int filtering = (int)Eng::texture::Filter::TRILINEAR_MIPMAP;
	static bool anisotropic = false; 
	Eng::Base &eng = Eng::Base::getInstance();

	switch (key)
	{
	case 'f': 
		filtering = (filtering + 1) % 5; 
		eng.setTextureFiltering((Eng::texture::Filter)filtering);
		std::cout << "[filtering: " << filtering << "]" << std::endl;
		break;
	case 'a': 
		anisotropic = !anisotropic; 
		eng.setAnisotropicFiltering(anisotropic); 
		std::cout << "[anisotropic: " << (anisotropic ? "on" : "off") << "]" << std::endl;
		break;
	}
}

int main(int argc, char *argv[])
{
	if (argc < 2)
	{
		std::cout << "Usage: client <scene.ovo>" << std::endl;
		return 1;
	}

	Eng::Base &eng = Eng::Base::getInstance();
	eng.init("OpenGL Scenegraph Engine - Group 3", 800, 600); 
	eng.setKeyboardCallback(keyboardCallback);
	eng.setBackgroundColor(glm::vec3(0.1f, 0.1f, 0.15f));

	// Load the scene passed on the command line
	Eng::node *root = eng.load(argv[1]); 

	if (root == nullptr)
	{
		eng.free(); 
		return 1; 
	}

	// Camera placed above and in front of the scene
	Eng::perspective_camera cam(45.0f, 800.f / 600.f, 1.0f, 2000.0f, "MainCamera");
	glm::mat4 translation = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 150.0f, 400.0f));
	glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(-20.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	cam.setMatrix(translation * rotation);

	Eng::list renderList("FrameList"); 
	float rotationAngle = 0.0f;

	while (eng.isRunning())
	{
		eng.clearWindow();

		rotationAngle += 0.2f;
		root->setMatrix(glm::rotate(glm::mat4(1.0), glm::radians(rotationAngle), glm::vec3(0.0f, 1.0f, 0.0f))); 

		renderList.clear();
		renderList.pass(root);
		eng.render(cam, renderList); 

		eng.swapBuffers();
	}

	eng.free();
	return 0; 
}
