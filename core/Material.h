//
// Created by Gebruiker on 27-11-2026.
//

#ifndef RAWENGINE_MATERIAL_H
#define RAWENGINE_MATERIAL_H

#include "texture.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

namespace core {
    class Material {
    private:
        Texture diffuseTexture;
        Texture normalTexture;
        const unsigned int materialShaderProgram = glCreateProgram();
    public:
        Material() : diffuseTexture("textures/WhiteSquare.png"), normalTexture("textures/WhiteNormal.png") {
            CreateShaderProgram("shaders/modelVertex.vs", "shaders/fragment.fs");
        };

        Material(std::string vertexShaderPath, std::string fragmentShaderPath) : diffuseTexture("textures/WhiteSquare.png"), normalTexture("textures/WhiteSquare.png") {
            CreateShaderProgram(vertexShaderPath, fragmentShaderPath);
        }

        Texture LoadTexture(std::string texturePath);
        void CreateShaderProgram(std::string vertexShaderPath, std::string fragmentShaderPath);
        std::string ReadFileToString(const std::string &filePath);
        GLuint GenerateShader(const std::string &shaderPath, GLuint shaderType);
    };
} // core

#endif //RAWENGINE_MATERIAL_H
