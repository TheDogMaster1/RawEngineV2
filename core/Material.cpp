//
// Created by Gebruiker on 27-11-2026.
//

#include "Material.h"

namespace core {


    core::Te

    void Material::CreateShaderProgram(std::string vertexShaderPath, std::string fragmentShaderPath) {

        const GLuint vertexShader = GenerateShader(vertexShaderPath, GL_VERTEX_SHADER);
        const GLuint fragmentShader = GenerateShader(fragmentShaderPath, GL_FRAGMENT_SHADER);

        int success;
        char infoLog[512];
        glAttachShader(materialShaderProgram, vertexShader);
        glAttachShader(materialShaderProgram, fragmentShader);
        glLinkProgram(materialShaderProgram);
        glGetProgramiv(materialShaderProgram, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(materialShaderProgram, 512, NULL, infoLog);
            printf("Error! Making Shader Program: %s\n", infoLog);
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
    }

    std::string Material::ReadFileToString(const std::string &filePath) {
        std::ifstream fileStream(filePath, std::ios::in);
        if (!fileStream.is_open()) {
            printf("Could not open file: %s\n", filePath.c_str());
            return "";
        }
        std::stringstream buffer;
        buffer << fileStream.rdbuf();
        return buffer.str();
    }

    GLuint Material::GenerateShader(const std::string &shaderPath, GLuint shaderType) {
        printf("Loading shader: %s\n", shaderPath.c_str());
        const std::string shaderText = ReadFileToString(shaderPath);
        const GLuint shader = glCreateShader(shaderType);
        const char *s_str = shaderText.c_str();
        glShaderSource(shader, 1, &s_str, nullptr);
        glCompileShader(shader);
        GLint success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char infoLog[512];
            glGetShaderInfoLog(shader, 512, NULL, infoLog);
            printf("Error! Shader issue [%s]: %s\n", shaderPath.c_str(), infoLog);
        }
        return shader;
    }
} // core