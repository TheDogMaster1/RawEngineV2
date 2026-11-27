//
// Created by Gebruiker on 27-11-2026.
//

#ifndef RAWENGINE_MATERIAL_H
#define RAWENGINE_MATERIAL_H

#include "texture.h"
#include "Camera.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

namespace core {
    class Material {
    private:
        Texture diffuseTexture;
        Texture normalTexture;

        unsigned int materialShaderProgram = 0;

        GLint difTextureUniform = 0;
        GLint normalTextureUniform = 0;

    public:
        Material() : diffuseTexture("textures/WhiteSquare.png"), normalTexture("textures/WhiteNormal.png") {
            CreateShaderProgram("shaders/modelVertex.vs", "shaders/fragment.fs");
        };

        Material(std::string vertexShaderPath, std::string fragmentShaderPath) : diffuseTexture("textures/WhiteSquare.png"), normalTexture("textures/WhiteSquare.png") {
            CreateShaderProgram(vertexShaderPath, fragmentShaderPath);
        }

        void CreateShaderProgram(std::string vertexShaderPath, std::string fragmentShaderPath);
        std::string ReadFileToString(const std::string &filePath);
        GLuint GenerateShader(const std::string &shaderPath, GLuint shaderType);

        void SetDiffuseTexture(std::string texturePath);
        void SetNormalTexture(std::string texturePath);

        void SetTextures();

        unsigned int GetShaderProgram();
    };
} // core

#endif //RAWENGINE_MATERIAL_H
