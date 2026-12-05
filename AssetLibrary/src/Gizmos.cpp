#include"Gizmos.h"

#include<algorithm>
#include<cmath>

Gizmos::Gizmos()
{
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Gizmos::drawLines(Shader& lineShader, const glm::mat4& camMatrix, const std::vector<glm::vec3>& points, glm::vec4 color)
{
	if (points.empty())
		return;

	lineShader.Activate();
	glm::mat4 model(1.0f);
	glUniformMatrix4fv(glGetUniformLocation(lineShader.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
	glUniformMatrix4fv(glGetUniformLocation(lineShader.ID, "camMatrix"), 1, GL_FALSE, glm::value_ptr(camMatrix));
	glUniform4f(glGetUniformLocation(lineShader.ID, "lightColor"), color.r, color.g, color.b, color.a);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(glm::vec3), points.data(), GL_DYNAMIC_DRAW);
	glDrawArrays(GL_LINES, 0, (GLsizei)points.size());
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Gizmos::DrawGrid(Shader& lineShader, Camera& camera, float sceneScale)
{
	// Grid spacing: a "nice" power of ten close to the model size
	float step = std::pow(10.0f, std::floor(std::log10(std::max(sceneScale, 0.0001f))));
	if (sceneScale / step < 2.0f)
		step *= 0.5f;
	const int lines = 10;
	const float extent = step * lines;

	std::vector<glm::vec3> grid;
	for (int i = -lines; i <= lines; i++)
	{
		if (i == 0)
			continue;
		float p = i * step;
		grid.push_back({ p, 0.0f, -extent });
		grid.push_back({ p, 0.0f, extent });
		grid.push_back({ -extent, 0.0f, p });
		grid.push_back({ extent, 0.0f, p });
	}
	drawLines(lineShader, camera.cameraMatrix, grid, glm::vec4(0.36f, 0.39f, 0.45f, 1.0f));

	// X axis (red) and Z axis (blue) on the floor
	drawLines(lineShader, camera.cameraMatrix, { { -extent, 0.0f, 0.0f }, { extent, 0.0f, 0.0f } }, glm::vec4(0.90f, 0.33f, 0.29f, 1.0f));
	drawLines(lineShader, camera.cameraMatrix, { { 0.0f, 0.0f, -extent }, { 0.0f, 0.0f, extent } }, glm::vec4(0.30f, 0.55f, 1.0f, 1.0f));
}

void Gizmos::DrawLight(Shader& lineShader, Camera& camera, glm::vec3 position, glm::vec4 color, float sceneScale)
{
	float s = sceneScale * 0.08f;
	std::vector<glm::vec3> star = {
		position - glm::vec3(s, 0, 0), position + glm::vec3(s, 0, 0),
		position - glm::vec3(0, s, 0), position + glm::vec3(0, s, 0),
		position - glm::vec3(0, 0, s), position + glm::vec3(0, 0, s),
	};
	drawLines(lineShader, camera.cameraMatrix, star, glm::vec4(glm::vec3(color) * 0.5f + 0.5f, 1.0f));
}

void Gizmos::DrawViewAxes(Shader& lineShader, Camera& camera, int viewportWidth, int viewportHeight)
{
	const int size = std::min(110, std::min(viewportWidth, viewportHeight) / 4);
	const int margin = 12;

	// Draw into a small square in the top-right corner, on top of everything
	glViewport(viewportWidth - size - margin, viewportHeight - size - margin, size, size);
	glEnable(GL_SCISSOR_TEST);
	glScissor(viewportWidth - size - margin, viewportHeight - size - margin, size, size);
	glClear(GL_DEPTH_BUFFER_BIT);
	glDisable(GL_SCISSOR_TEST);

	// Only the camera's rotation matters here
	glm::mat4 view = glm::lookAt(-camera.Orientation * 3.0f, glm::vec3(0.0f), camera.Up);
	glm::mat4 projection = glm::ortho(-1.4f, 1.4f, -1.4f, 1.4f, 0.1f, 10.0f);
	glm::mat4 camMatrix = projection * view;

	drawLines(lineShader, camMatrix, { { 0, 0, 0 }, { 1, 0, 0 } }, glm::vec4(0.90f, 0.33f, 0.29f, 1.0f));
	drawLines(lineShader, camMatrix, { { 0, 0, 0 }, { 0, 1, 0 } }, glm::vec4(0.34f, 0.67f, 0.35f, 1.0f));
	drawLines(lineShader, camMatrix, { { 0, 0, 0 }, { 0, 0, 1 } }, glm::vec4(0.30f, 0.55f, 1.0f, 1.0f));

	glViewport(0, 0, viewportWidth, viewportHeight);
}

void Gizmos::Delete()
{
	glDeleteBuffers(1, &vbo);
	glDeleteVertexArrays(1, &vao);
}
