#include"shaderClass.h"
#include <cstring>

std::string get_file_contents(const char* filename){
    std::ifstream in(filename, std::ios::binary);
    if(in){
        std::string contents;
        in.seekg(0, std::ios::end);
        contents.resize(in.tellg());
        in.seekg(0,std::ios::beg);
        in.read(&contents[0],contents.size());
        in.close();
        return(contents);
    }
    throw(errno);
}

Shader::Shader(const char* vertexFile,const char* fragmentFile){
    std::string vertexCode=get_file_contents(vertexFile);
    std::string fragmentCode=get_file_contents(fragmentFile);
    compile(vertexCode.c_str(), fragmentCode.c_str());
}

Shader Shader::FromSource(const std::string& vertexCode, const std::string& fragmentCode){
    Shader shader;
    shader.compile(vertexCode.c_str(), fragmentCode.c_str());
    return shader;
}

void Shader::compile(const char* vertexSource, const char* fragmentSource){
    //storing vertex shader and fragment shader in a unsidgned int (positive int) and compile to machine code
    GLuint vertexShader=glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader,1,&vertexSource,NULL);
    glCompileShader(vertexShader);
    compileErrors(vertexShader, "VERTEX");
    
    GLuint fragmentShader=glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader,1,&fragmentSource,NULL);
    glCompileShader(fragmentShader);
    compileErrors(fragmentShader, "FRAGMENT");
    //now we wrap the shaders into a shader program. we get shader program object and get its refrence. 
    ID=glCreateProgram();
    glAttachShader(ID,vertexShader);
    glAttachShader(ID,fragmentShader);
    //wrap up shader program and delete shaders for clean up
    glLinkProgram(ID);
     compileErrors(ID, "PROGRAM");
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void Shader::Activate(){
    glUseProgram(ID);
}

void Shader::Delete(){
    glDeleteProgram(ID);
}

//for errors
void Shader::compileErrors(unsigned int shader, const char* type)
{
	// Stores status of compilation
	GLint hasCompiled;
	// Character array to store error message in
	char infoLog[1024];
	if (strcmp(type, "PROGRAM") != 0)
	{
		glGetShaderiv(shader, GL_COMPILE_STATUS, &hasCompiled);
		if (hasCompiled == GL_FALSE)
		{
			glGetShaderInfoLog(shader, 1024, NULL, infoLog);
			std::cout << "SHADER_COMPILATION_ERROR for:" << type << "\n" << infoLog << std::endl;
		}
	}
	else
	{
		glGetProgramiv(shader, GL_LINK_STATUS, &hasCompiled);
		if (hasCompiled == GL_FALSE)
		{
			glGetProgramInfoLog(shader, 1024, NULL, infoLog);
			std::cout << "SHADER_LINKING_ERROR for:" << type << "\n" << infoLog << std::endl;
		}
	}
}