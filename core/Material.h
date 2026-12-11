//
// Created by Gebruiker on 27-11-2026.
//

#ifndef RAWENGINE_MATERIAL_H
#define RAWENGINE_MATERIAL_H

#include "texture.h"
#include "Camera.h"
#include "LightObj.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

namespace core {
    class Material {
    private:
        Texture diffuseTexture = Texture();
        Texture normalTexture = Texture();

        unsigned int materialShaderProgram = 0;
        unsigned int materialId = 0;

        GLint difTextureUniform = 0;
        GLint normalTextureUniform = 0;

        std::string ReadFileToString(const std::string &filePath);
        GLuint GenerateShader(const std::string &shaderPath, GLuint shaderType);
        void SetDefaultTextures(std::string diffuseTexturePath, std::string normalTexturePath);
    public:
        std::string name = "";

        Material() = default;
        Material(std::string name) : name(name) {}
        ~Material() {
            DeleteShaderProgram();
        }

        void CreateShaderProgram(std::string vertexShaderPath, std::string fragmentShaderPath);
        void DeleteShaderProgram();

        void SetDiffuseTexture(std::string texturePath);
        void SetNormalTexture(std::string texturePath);
        void SetBothTextures(std::string texturePathDif, std::string texturePathNormal);
        void SetTextures();

        void SetLight(LightObj* light, int i);

        void SetCamUniforms(Camera* camera);

        unsigned int GetShaderProgram();

        Texture& GetDiffuseTexture();
        Texture& GetNormalTexture();
    };
} // core

#endif //RAWENGINE_MATERIAL_H
