//
// Created by Gebruiker on 27-11-2026.
//

#include "Material.h"


namespace core {
    void Material::CreateShaderProgram(std::string vertexShaderPath, std::string fragmentShaderPath) {

        const GLuint vertexShader = GenerateShader(vertexShaderPath, GL_VERTEX_SHADER);
        const GLuint fragmentShader = GenerateShader(fragmentShaderPath, GL_FRAGMENT_SHADER);

        int success;
        char infoLog[512];
        materialShaderProgram = glCreateProgram();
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



        // SetTextures();
        SetDefaultTextures("textures/WhiteSquare.png");
    }

    void Material::DeleteShaderProgram() {
        glDeleteProgram(materialShaderProgram);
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

    void Material::SetDiffuseTexture(std::string texturePath) {
        diffuseTexture = Texture(texturePath);
        SetTextures();
    }

    void Material::SetNormalTexture(std::string texturePath) {
        normalTexture = Texture(texturePath);
        SetTextures();
    }

    void Material::SetBothTextures(std::string texturePathDif, std::string texturePathNormal) {
        diffuseTexture = Texture(texturePathDif);
        normalTexture = Texture(texturePathNormal);
        SetTextures();
    }

    void Material::SetDefaultTextures(std::string texturePath) {
        const Texture defaultTexture = Texture(texturePath);
        diffuseTexture = defaultTexture;
        normalTexture = defaultTexture;
        SetTextures();
    }

    void Material::SetTextures() {
        difTextureUniform = glGetUniformLocation(materialShaderProgram, "difTex");
        normalTextureUniform = glGetUniformLocation(materialShaderProgram, "normalTex");
        glUseProgram(materialShaderProgram);
        glActiveTexture(GL_TEXTURE0);
        glUniform1i(difTextureUniform, 0);
        glBindTexture(GL_TEXTURE_2D, diffuseTexture.getId());
        glActiveTexture(GL_TEXTURE1);
        glUniform1i(normalTextureUniform, 1);
        glBindTexture(GL_TEXTURE_2D, normalTexture.getId());
        glBindVertexArray(0);
        // printf("diffuse texture id: %d\nnormal texture id: %d\n", diffuseTexture.getId(), normalTexture.getId());
    }

    void Material::SetCamUniforms(Core::Camera* camera) {
        GLint vpMatrixUniform = glGetUniformLocation(materialShaderProgram, "vpMatrix");
        GLint camPosUniform = glGetUniformLocation(materialShaderProgram, "camPos");

        glUseProgram(materialShaderProgram);
        glUniformMatrix4fv(vpMatrixUniform, 1, GL_FALSE, glm::value_ptr(camera->GetViewProjection()));
        glUniform3fv(camPosUniform, 1, &camera->GetCameraPos()[0]);
        glBindVertexArray(0);
    }

    unsigned int Material::GetShaderProgram() {
        // SetTextures();
        return materialShaderProgram;
    }
} // core