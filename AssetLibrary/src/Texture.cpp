#include"Texture.h"

#include<stdexcept>
#include<string>

Texture::Texture(const char* image, const char* texType, GLuint slot)
{
	// Assigns the type of the texture ot the texture object
	type = texType;

	// Stores the width, height, and the number of color channels of the image
	int widthImg, heightImg, numColCh;
	// Flips the image so it appears right side up
	stbi_set_flip_vertically_on_load(true);
	// Reads the image from a file and stores it in bytes
	unsigned char* bytes = stbi_load(image, &widthImg, &heightImg, &numColCh, 0);
	if (!bytes)
		throw std::runtime_error(std::string("Could not load texture '") + image + "': " + stbi_failure_reason());

	upload(bytes, widthImg, heightImg, numColCh, slot);

	// Deletes the image data as it is already in the OpenGL Texture object
	stbi_image_free(bytes);
}

Texture::Texture(const unsigned char* encoded, int length, const char* texType, GLuint slot)
{
	type = texType;
	int widthImg, heightImg, numColCh;
	stbi_set_flip_vertically_on_load(true);
	unsigned char* bytes = stbi_load_from_memory(encoded, length, &widthImg, &heightImg, &numColCh, 0);
	if (!bytes)
		throw std::runtime_error(std::string("Could not decode embedded texture: ") + stbi_failure_reason());

	upload(bytes, widthImg, heightImg, numColCh, slot);
	stbi_image_free(bytes);
}

Texture::Texture(int width, int height, const unsigned char* rgba, const char* texType, GLuint slot)
{
	type = texType;
	upload(rgba, width, height, 4, slot);
}

void Texture::upload(const unsigned char* bytes, int widthImg, int heightImg, int numColCh, GLuint slot)
{
	// Generates an OpenGL texture object
	glGenTextures(1, &ID);
	// Assigns the texture to a Texture Unit
	glActiveTexture(GL_TEXTURE0 + slot);
	unit = slot;
	glBindTexture(GL_TEXTURE_2D, ID);

	// Configures the type of algorithm that is used to make the image smaller or bigger
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// Configures the way the texture repeats (if it does at all)
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	// Rows of 3-channel images are not always 4-byte aligned
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	// Check what type of color channels the texture has and load it accordingly
	GLenum format;
	if (numColCh == 4)
		format = GL_RGBA;
	else if (numColCh == 3)
		format = GL_RGB;
	else if (numColCh == 2)
		format = GL_RG;
	else if (numColCh == 1)
		format = GL_RED;
	else
		throw std::invalid_argument("Automatic Texture type recognition failed");

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, widthImg, heightImg, 0, format, GL_UNSIGNED_BYTE, bytes);

	// Generates MipMaps
	glGenerateMipmap(GL_TEXTURE_2D);

	// Unbinds the OpenGL Texture object so that it can't accidentally be modified
	glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::texUnit(Shader& shader, const char* uniform, GLuint unit)
{
	// Gets the location of the uniform
	GLuint texUni = glGetUniformLocation(shader.ID, uniform);
	// Shader needs to be activated before changing the value of a uniform
	shader.Activate();
	// Sets the value of the uniform
	glUniform1i(texUni, unit);
}

void Texture::Bind()
{
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(GL_TEXTURE_2D, ID);
}

void Texture::Unbind()
{
	glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::Delete()
{
	glDeleteTextures(1, &ID);
}