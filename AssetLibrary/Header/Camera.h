#ifndef CAMERA_CLASS_H
#define CAMERA_CLASS_H

#include<glad/glad.h>
#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif
#include<glm/glm.hpp>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>
#include<glm/gtx/rotate_vector.hpp>
#include<glm/gtx/vector_angle.hpp>

#include"shaderClass.h"

// Window-system independent camera. The Qt viewport turns mouse/keyboard
// events into calls to Orbit / Pan / Zoom / Look / Move (this replaces the
// old GLFW-based Inputs(GLFWwindow*) function).
class Camera
{
public:
	// Stores the main vectors of the camera
	glm::vec3 Position;
	glm::vec3 Orientation = glm::vec3(0.0f, 0.0f, -1.0f);
	glm::vec3 Up = glm::vec3(0.0f, 1.0f, 0.0f);
	// Point the camera orbits around (center of the loaded model)
	glm::vec3 Target = glm::vec3(0.0f, 0.0f, 0.0f);
	glm::mat4 cameraMatrix = glm::mat4(1.0f);

	// Stores the width and height of the viewport in pixels
	int width;
	int height;

	// Projection settings
	float FOVdeg = 45.0f;
	float nearPlane = 0.1f;
	float farPlane = 100.0f;

	// Adjust the speed of the camera and it's sensitivity when looking around
	float speed = 0.1f;
	float sensitivity = 100.0f;
	// Size of the scene (model radius); keeps panning / flying speed sensible for any model size
	float sceneScale = 1.0f;

	// Camera constructor to set up initial values
	Camera(int width, int height, glm::vec3 position);

	// Called when the viewport is resized
	void SetViewportSize(int width, int height);

	// Updates the camera matrix to the Vertex Shader
	void updateMatrix(float FOVdeg, float nearPlane, float farPlane);
	// Same as above, using the FOVdeg / nearPlane / farPlane members
	void updateMatrix();
	// Exports the camera matrix to a shader
	void Matrix(Shader& shader, const char* uniform);

	// Rotate tool: orbits around Target (pixels dragged)
	void Orbit(float dxPixels, float dyPixels);
	// Move tool: slides the camera and Target sideways / up / down (pixels dragged)
	void Pan(float dxPixels, float dyPixels);
	// Mouse wheel: moves toward / away from Target (wheel steps, positive = closer)
	void Zoom(float steps);
	// Camera (fly) tool: looks around from the current position (pixels dragged)
	void Look(float dxPixels, float dyPixels);
	// Camera (fly) tool: x = right, y = up, z = forward, in "key presses"
	void Move(glm::vec3 direction, bool fast);
	// Sets the camera position and keeps looking at Target
	void SetPosition(glm::vec3 position);
	// Places the camera so the box [boundsMin, boundsMax] fills the view
	void Frame(glm::vec3 boundsMin, glm::vec3 boundsMax);

private:
	glm::vec3 Right() const;
};
#endif
