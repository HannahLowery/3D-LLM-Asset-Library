#include"Model.h"

#include<assimp/Importer.hpp>
#include<assimp/scene.h>
#include<assimp/postprocess.h>

#include<algorithm>
#include<filesystem>
#include<limits>
#include<stdexcept>

namespace fs = std::filesystem;

namespace
{
	// Assimp matrices are row-major, glm matrices are column-major
	glm::mat4 toGlm(const aiMatrix4x4& m)
	{
		return glm::transpose(glm::make_mat4(&m.a1));
	}

	// FBX files say what their unit is: UnitScaleFactor = centimetres per unit. Blender writes
	// centimetres (factor 1) with a x100 object scale, which Assimp keeps, so without this an
	// FBX from Blender shows 100 times too big. Returns the scale that gives metres.
	// STL, PLY and 3MF are Z-up (Blender's default for them, and every 3D-printing tool), and
	// the files have no field that says so. This viewer, glTF and OBJ are Y-up, so these get
	// turned upright: file (x, y, z) -> (x, z, -y), the same mapping Blender uses for glTF.
	glm::mat4 zUpToYUp(const fs::path& file)
	{
		std::string ext = file.extension().string();
		std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
		if (ext != ".stl" && ext != ".ply" && ext != ".3mf")
			return glm::mat4(1.0f);
		return glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	}

	float fbxToMetres(const aiScene* scene, const fs::path& file)
	{
		std::string ext = file.extension().string();
		std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
		if (ext != ".fbx" || !scene->mMetaData)
			return 1.0f;
		double factor = 0.0;
		float factorF = 0.0f;
		if (scene->mMetaData->Get("UnitScaleFactor", factor) && factor > 0.0)
			return (float)(factor / 100.0);
		if (scene->mMetaData->Get("UnitScaleFactor", factorF) && factorF > 0.0f)
			return factorF / 100.0f;
		return 1.0f;
	}
}

Model::Model(const char* file)
{
	Assimp::Importer importer;
	// Drop points and lines: this viewer only draws triangles
	importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, aiPrimitiveType_POINT | aiPrimitiveType_LINE);

	const aiScene* scene = importer.ReadFile(file,
		aiProcess_Triangulate |
		aiProcess_GenSmoothNormals |
		aiProcess_JoinIdenticalVertices |
		aiProcess_SortByPType);

	if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
	{
		throw std::runtime_error(std::string("Could not load model: ") + importer.GetErrorString());
	}

	fs::path path(file);
	directory = path.parent_path().string();
	name = path.filename().string();

	processNode(scene->mRootNode, scene,
		zUpToYUp(path) * glm::scale(glm::mat4(1.0f), glm::vec3(fbxToMetres(scene, path))));

	if (meshes.empty())
	{
		throw std::runtime_error("The file has no triangle meshes to show.");
	}

	computeBounds();
	SetOffset(GridOffset());
}

Model Model::DefaultPyramid()
{
	Model model;
	model.name = "Default mesh";

	// A triangular pyramid standing on the grid, built in code (no files needed)
	const float r = 0.6f;
	const glm::vec3 apex(0.0f, 1.0f, 0.0f);
	const glm::vec3 b0(0.0f, 0.0f, r);
	const glm::vec3 b1(r * 0.866f, 0.0f, -r * 0.5f);
	const glm::vec3 b2(-r * 0.866f, 0.0f, -r * 0.5f);
	const glm::vec3 centroid = (apex + b0 + b1 + b2) * 0.25f;
	const glm::vec3 color(0.8f, 0.8f, 0.82f);

	const glm::vec3 faces[4][3] = {
		{ b0, b1, apex },
		{ b1, b2, apex },
		{ b2, b0, apex },
		{ b0, b2, b1 },
	};

	std::vector<Vertex> vertices;
	std::vector<GLuint> indices;
	for (const auto& face : faces)
	{
		// Flat shading: each face gets its own vertices with an outward normal
		glm::vec3 normal = glm::normalize(glm::cross(face[1] - face[0], face[2] - face[0]));
		glm::vec3 faceCenter = (face[0] + face[1] + face[2]) / 3.0f;
		if (glm::dot(normal, faceCenter - centroid) < 0.0f)
			normal = -normal;

		for (const auto& p : face)
		{
			indices.push_back((GLuint)vertices.size());
			vertices.push_back(Vertex{ p, normal, color, glm::vec2(0.0f) });
		}
	}

	std::vector<Texture> textures;
	model.meshes.push_back(Mesh(vertices, indices, textures));
	model.matricesMeshes.push_back(glm::mat4(1.0f));
	model.computeBounds();
	model.SetOffset(glm::vec3(0.0f));
	return model;
}

void Model::Draw(Shader& shader, Camera& camera)
{
	// Go over all meshes and draw each one
	for (unsigned int i = 0; i < meshes.size(); i++)
	{
		meshes[i].Draw(shader, camera, glm::translate(glm::mat4(1.0f), offset) * matricesMeshes[i]);
	}
}

void Model::SetTexture(const char* texType, const char* imagePath)
{
	// Use a texture unit after the ones the model already uses
	GLuint slot = (GLuint)loadedTex.size();
	Texture texture(imagePath, texType, slot);
	loadedTex.push_back(texture);
	loadedTexName.push_back(imagePath);

	std::string type = texType;
	for (Mesh& mesh : meshes)
	{
		mesh.textures.erase(
			std::remove_if(mesh.textures.begin(), mesh.textures.end(),
				[&](const Texture& t) { return type == t.type; }),
			mesh.textures.end());
		mesh.textures.push_back(texture);
	}
}

void Model::Delete()
{
	for (Mesh& mesh : meshes)
		mesh.Delete();
	for (Texture& texture : loadedTex)
		texture.Delete();
	meshes.clear();
	matricesMeshes.clear();
	loadedTex.clear();
	loadedTexName.clear();
}

void Model::processNode(aiNode* node, const aiScene* scene, const glm::mat4& parentMatrix)
{
	glm::mat4 matrix = parentMatrix * toGlm(node->mTransformation);

	for (unsigned int i = 0; i < node->mNumMeshes; i++)
	{
		processMesh(scene->mMeshes[node->mMeshes[i]], scene, matrix);
	}
	for (unsigned int i = 0; i < node->mNumChildren; i++)
	{
		processNode(node->mChildren[i], scene, matrix);
	}
}

void Model::processMesh(aiMesh* mesh, const aiScene* scene, const glm::mat4& matrix)
{
	if (!(mesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE))
		return;

	aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

	// Material color is used when the model has no texture
	aiColor4D diffuseColor(0.8f, 0.8f, 0.8f, 1.0f);
	material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuseColor);

	std::vector<Vertex> vertices;
	vertices.reserve(mesh->mNumVertices);
	for (unsigned int i = 0; i < mesh->mNumVertices; i++)
	{
		Vertex v;
		v.position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
		v.normal = mesh->HasNormals()
			? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z)
			: glm::vec3(0.0f, 1.0f, 0.0f);
		if (mesh->HasVertexColors(0))
			v.color = glm::vec3(mesh->mColors[0][i].r, mesh->mColors[0][i].g, mesh->mColors[0][i].b);
		else
			v.color = glm::vec3(diffuseColor.r, diffuseColor.g, diffuseColor.b);
		v.texUV = mesh->HasTextureCoords(0)
			? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y)
			: glm::vec2(0.0f);
		vertices.push_back(v);
	}

	std::vector<GLuint> indices;
	indices.reserve(mesh->mNumFaces * 3);
	for (unsigned int i = 0; i < mesh->mNumFaces; i++)
	{
		const aiFace& face = mesh->mFaces[i];
		if (face.mNumIndices != 3)
			continue;
		indices.push_back(face.mIndices[0]);
		indices.push_back(face.mIndices[1]);
		indices.push_back(face.mIndices[2]);
	}
	if (indices.empty())
		return;

	GLuint slot = 0;
	std::vector<Texture> textures = loadMaterialTextures(material, scene, aiTextureType_DIFFUSE, "diffuse", slot);
	if (textures.empty())
		textures = loadMaterialTextures(material, scene, aiTextureType_BASE_COLOR, "diffuse", slot);
	std::vector<Texture> specular = loadMaterialTextures(material, scene, aiTextureType_SPECULAR, "specular", slot);
	textures.insert(textures.end(), specular.begin(), specular.end());

	meshes.push_back(Mesh(vertices, indices, textures));
	matricesMeshes.push_back(matrix);
}

std::vector<Texture> Model::loadMaterialTextures(aiMaterial* material, const aiScene* scene, int aiTexType, const char* texType, GLuint& slot)
{
	std::vector<Texture> textures;
	aiTextureType kind = (aiTextureType)aiTexType;

	for (unsigned int i = 0; i < material->GetTextureCount(kind); i++)
	{
		aiString aiPath;
		material->GetTexture(kind, i, &aiPath);
		std::string texPath = aiPath.C_Str();

		// Reuse textures that were already loaded
		auto found = std::find(loadedTexName.begin(), loadedTexName.end(), texPath);
		if (found != loadedTexName.end())
		{
			textures.push_back(loadedTex[found - loadedTexName.begin()]);
			continue;
		}

		try
		{
			if (const aiTexture* embedded = scene->GetEmbeddedTexture(aiPath.C_Str()))
			{
				// .glb files keep their images inside the file
				if (embedded->mHeight == 0)
				{
					Texture texture(reinterpret_cast<const unsigned char*>(embedded->pcData), (int)embedded->mWidth, texType, slot);
					textures.push_back(texture);
				}
				else
				{
					std::vector<unsigned char> rgba;
					rgba.reserve(embedded->mWidth * embedded->mHeight * 4);
					for (unsigned int p = 0; p < embedded->mWidth * embedded->mHeight; p++)
					{
						const aiTexel& t = embedded->pcData[p];
						rgba.insert(rgba.end(), { t.r, t.g, t.b, t.a });
					}
					Texture texture((int)embedded->mWidth, (int)embedded->mHeight, rgba.data(), texType, slot);
					textures.push_back(texture);
				}
			}
			else
			{
				// Texture file next to the model file. If the stored path doesn't work (an
				// absolute path from another computer, as FBX files often have), try just the
				// file name in the model's folder, where the app keeps its textures.
				std::string normalized = texPath;
				std::replace(normalized.begin(), normalized.end(), '\\', '/');
				std::string full = (fs::path(directory) / fs::path(normalized)).string();
				if (!fs::is_regular_file(full))
				{
					const fs::path besideModel = fs::path(directory) / fs::path(normalized).filename();
					if (fs::is_regular_file(besideModel))
						full = besideModel.string();
				}
				Texture texture(full.c_str(), texType, slot);
				textures.push_back(texture);
			}
		}
		catch (const std::exception&)
		{
			// A missing texture should not stop the model from showing
			continue;
		}

		loadedTex.push_back(textures.back());
		loadedTexName.push_back(texPath);
		slot++;
	}
	return textures;
}

void Model::computeBounds()
{
	const float inf = std::numeric_limits<float>::max();
	fileBoundsMin = glm::vec3(inf);
	fileBoundsMax = glm::vec3(-inf);

	for (size_t m = 0; m < meshes.size(); m++)
	{
		for (const Vertex& v : meshes[m].vertices)
		{
			glm::vec3 p = glm::vec3(matricesMeshes[m] * glm::vec4(v.position, 1.0f));
			fileBoundsMin = glm::min(fileBoundsMin, p);
			fileBoundsMax = glm::max(fileBoundsMax, p);
		}
	}
	if (fileBoundsMin.x > fileBoundsMax.x)
	{
		fileBoundsMin = glm::vec3(0.0f);
		fileBoundsMax = glm::vec3(0.0f);
	}
}

glm::vec3 Model::GridOffset() const
{
	glm::vec3 center = (fileBoundsMin + fileBoundsMax) * 0.5f;
	return glm::vec3(-center.x, -fileBoundsMin.y, -center.z);
}

void Model::SetOffset(glm::vec3 newOffset)
{
	offset = newOffset;
	boundsMin = fileBoundsMin + offset;
	boundsMax = fileBoundsMax + offset;
}
