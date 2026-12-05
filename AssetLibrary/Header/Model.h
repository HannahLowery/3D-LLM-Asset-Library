#ifndef MODEL_CLASS_H
#define MODEL_CLASS_H

#include<string>
#include<vector>

#include"Mesh.h"

struct aiNode;
struct aiMesh;
struct aiMaterial;
struct aiScene;

// A model made of one or more meshes.
// Files are loaded with Assimp, so .obj, .stl, .glb and .gltf (and more) all work.
class Model
{
public:
	// Loads a model from a file. Throws std::runtime_error if the file can't be read.
	explicit Model(const char* file);

	// The built-in triangular pyramid shown when the app starts (like Blender's default cube)
	static Model DefaultPyramid();

	void Draw(Shader& shader, Camera& camera);

	// Replaces this model's textures of one type ("diffuse" or "specular") with an image file
	void SetTexture(const char* texType, const char* imagePath);

	// Frees all GPU memory used by the model. Call before dropping it.
	void Delete();

	// Bounding box of the whole model in the scene (includes the offset below)
	glm::vec3 boundsMin = glm::vec3(0.0f);
	glm::vec3 boundsMax = glm::vec3(0.0f);

	// Moves the whole model. New models start with GridOffset(), which centers them
	// standing on the grid. Clothing uses its character's offset so it lines up with her.
	void SetOffset(glm::vec3 offset);
	glm::vec3 Offset() const { return offset; }
	glm::vec3 GridOffset() const;

	// File name without folders, e.g. "girl.obj"
	std::string name;

private:
	Model() = default;

	std::string directory;

	// Bounds as stored in the file, before the offset
	glm::vec3 fileBoundsMin = glm::vec3(0.0f);
	glm::vec3 fileBoundsMax = glm::vec3(0.0f);
	glm::vec3 offset = glm::vec3(0.0f);

	// All the meshes and their transformations
	std::vector<Mesh> meshes;
	std::vector<glm::mat4> matricesMeshes;

	// Prevents textures from being loaded twice
	std::vector<std::string> loadedTexName;
	std::vector<Texture> loadedTex;

	void processNode(aiNode* node, const aiScene* scene, const glm::mat4& parentMatrix);
	void processMesh(aiMesh* mesh, const aiScene* scene, const glm::mat4& matrix);
	std::vector<Texture> loadMaterialTextures(aiMaterial* material, const aiScene* scene, int aiTexType, const char* texType, GLuint& slot);

	void computeBounds();
};
#endif
