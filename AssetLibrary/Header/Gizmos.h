#ifndef GIZMOS_CLASS_H
#define GIZMOS_CLASS_H

#include<vector>

#include"Camera.h"

// Draws the viewport helpers with the simple color shader (light.vert / light.frag):
// floor grid, world axes, a marker at the light position and the small axis indicator in the corner.
class Gizmos
{
public:
	Gizmos();

	// Floor grid on y = 0, sized to the scene
	void DrawGrid(Shader& lineShader, Camera& camera, float sceneScale);
	// Marker at the light position
	void DrawLight(Shader& lineShader, Camera& camera, glm::vec3 position, glm::vec4 color, float sceneScale);
	// Small X/Y/Z indicator in the top-right corner of the view
	void DrawViewAxes(Shader& lineShader, Camera& camera, int viewportWidth, int viewportHeight);

	void Delete();

private:
	GLuint vao = 0;
	GLuint vbo = 0;

	void drawLines(Shader& lineShader, const glm::mat4& camMatrix, const std::vector<glm::vec3>& points, glm::vec4 color);
};
#endif
