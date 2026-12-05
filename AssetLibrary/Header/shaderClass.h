#ifndef SHADER_CLASS_H
#define SHADER_CLASS_H

#include<glad/glad.h>
#include<string>
#include<fstream>
#include<sstream>
#include<iostream>
#include<cerrno>

//outputs the contents of the text file as a string
std::string get_file_contents(const char* filename);

class Shader{
    public:
        GLuint ID;
        Shader(const char* vertexFile, const char* fragmentFile);//takes in shader file paths
        // Builds the shader from source code already in memory (e.g. shaders embedded in the Qt app)
        static Shader FromSource(const std::string& vertexCode, const std::string& fragmentCode);
        void Activate();
        void Delete();
    private:
       Shader() = default;
       void compile(const char* vertexSource, const char* fragmentSource);
       void compileErrors(unsigned int shader, const char* type);
};

#endif
