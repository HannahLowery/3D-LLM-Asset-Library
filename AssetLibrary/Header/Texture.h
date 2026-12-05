#ifndef TEXTURE_CLASS_H
#define TEXTURE_CLASS_H

#include<glad/glad.h>
#include<string>
#include<stb/stb_image.h>

#include"shaderClass.h"

class Texture
{
public:
	GLuint ID;
	// "diffuse" or "specular". A copy, not a pointer: the caller's string may be gone by the
	// time the mesh is drawn (that made textures set with Model::SetTexture never show).
	std::string type;
	GLuint unit;

	// Loads an image file (.png, .jpg, .tga, .bmp ...)
	Texture(const char* image, const char* texType, GLuint slot);
	// Loads an encoded image that is already in memory (textures embedded in .glb files)
	Texture(const unsigned char* encoded, int length, const char* texType, GLuint slot);
	// Uses raw RGBA8 pixels
	Texture(int width, int height, const unsigned char* rgba, const char* texType, GLuint slot);

	// Assigns a texture unit to a texture
	void texUnit(Shader& shader, const char* uniform, GLuint unit);
	// Binds a texture
	void Bind();
	// Unbinds a texture
	void Unbind();
	// Deletes a texture
	void Delete();

private:
	void upload(const unsigned char* bytes, int widthImg, int heightImg, int numColCh, GLuint slot);
};
#endif