#include"Camera.h"

#include<algorithm>
#include<cmath>

Camera::Camera(int width, int height, glm::vec3 position)
{
	Camera::width = width;
	Camera::height = height;
	Position = position;
	Orientation = glm::normalize(Target - Position);
}

void Camera::SetViewportSize(int width, int height)
{
	Camera::width = std::max(width, 1);
	Camera::height = std::max(height, 1);
}

void Camera::updateMatrix(float FOVdeg, float nearPlane, float farPlane)
{
	// Initializes matrices since otherwise they will be the null matrix
	glm::mat4 view = glm::mat4(1.0f);
	glm::mat4 projection = glm::mat4(1.0f);

	// Makes camera look in the right direction from the right position
	view = glm::lookAt(Position, Position + Orientation, Up);
	// Adds perspective to the scene
	projection = glm::perspective(glm::radians(FOVdeg), (float)width / height, nearPlane, farPlane);

	// Sets new camera matrix
	cameraMatrix = projection * view;
}

void Camera::updateMatrix()
{
	updateMatrix(FOVdeg, nearPlane, farPlane);
}

void Camera::Matrix(Shader& shader, const char* uniform)
{
	// Exports camera matrix
	glUniformMatrix4fv(glGetUniformLocation(shader.ID, uniform), 1, GL_FALSE, glm::value_ptr(cameraMatrix));
}

glm::vec3 Camera::Right() const
{
	return glm::normalize(glm::cross(Orientation, Up));
}

void Camera::Orbit(float dxPixels, float dyPixels)
{
	glm::vec3 offset = Position - Target;

	// Same sensitivity idea as the old mouse look: a drag across the whole view = 'sensitivity' degrees
	float yaw = -sensitivity * dxPixels / width;
	float pitch = -sensitivity * dyPixels / height;

	// Left / right around the up axis
	offset = glm::rotate(offset, glm::radians(yaw), Up);

	// Up / down around the camera's right axis, stopping before the camera flips over the top
	glm::vec3 right = glm::normalize(glm::cross(-offset, Up));
	glm::vec3 pitched = glm::rotate(offset, glm::radians(pitch), right);
	if (std::abs(glm::angle(glm::normalize(pitched), Up) - glm::radians(90.0f)) <= glm::radians(85.0f))
	{
		offset = pitched;
	}

	Position = Target + offset;
	Orientation = glm::normalize(-offset);
}

void Camera::Pan(float dxPixels, float dyPixels)
{
	float distance = glm::length(Target - Position);
	// World units covered by one pixel at the Target's distance
	float unitsPerPixel = 2.0f * distance * std::tan(glm::radians(FOVdeg) * 0.5f) / height;

	glm::vec3 right = Right();
	glm::vec3 camUp = glm::normalize(glm::cross(right, Orientation));
	glm::vec3 shift = (-right * dxPixels + camUp * dyPixels) * unitsPerPixel;

	Position += shift;
	Target += shift;
}

void Camera::Zoom(float steps)
{
	float distance = glm::length(Target - Position);
	distance *= std::pow(0.85f, steps);
	distance = std::max(distance, sceneScale * 0.02f);
	Position = Target - Orientation * distance;
}

void Camera::Look(float dxPixels, float dyPixels)
{
	float distance = glm::length(Target - Position);

	// Same math as the original GLFW mouse look
	float rotX = sensitivity * dyPixels / height;
	float rotY = sensitivity * dxPixels / width;

	glm::vec3 newOrientation = glm::rotate(Orientation, glm::radians(-rotX), Right());
	if (std::abs(glm::angle(newOrientation, Up) - glm::radians(90.0f)) <= glm::radians(85.0f))
	{
		Orientation = newOrientation;
	}
	Orientation = glm::normalize(glm::rotate(Orientation, glm::radians(-rotY), Up));

	// Keep the orbit point in front of the camera so Rotate still feels right afterwards
	Target = Position + Orientation * distance;
}

void Camera::Move(glm::vec3 direction, bool fast)
{
	// Original controls: speed 0.1, Shift = 0.4. Scaled by the model size.
	float step = (fast ? speed * 4.0f : speed) * sceneScale;
	glm::vec3 shift = Right() * direction.x + Up * direction.y + Orientation * direction.z;
	Position += shift * step;
	Target += shift * step;
}

void Camera::SetPosition(glm::vec3 position)
{
	Position = position;
	if (glm::length(Target - Position) > 1e-5f)
	{
		Orientation = glm::normalize(Target - Position);
	}
}

void Camera::Frame(glm::vec3 boundsMin, glm::vec3 boundsMax)
{
	glm::vec3 center = (boundsMin + boundsMax) * 0.5f;
	float radius = std::max(glm::length(boundsMax - boundsMin) * 0.5f, 0.001f);
	float distance = radius / std::sin(glm::radians(FOVdeg) * 0.5f) * 1.1f;

	sceneScale = radius;
	Target = center;
	// Slightly above and in front of the model
	Position = center + glm::normalize(glm::vec3(0.0f, 0.25f, 1.0f)) * distance;
	Orientation = glm::normalize(Target - Position);
	nearPlane = distance * 0.01f;
	farPlane = distance * 100.0f;
}
