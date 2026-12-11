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
        SetDefaultTextures("textures/WhiteSquare.png", "textures/BaseNormal.png");
    }

    void Material::DeleteShaderProgram() {
        printf("Deleted program from %s\n", name.c_str());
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

    void Material::SetDefaultTextures(std::string diffuseTexturePath, std::string normalTexturePath) {
        const Texture defaultDiffuseTexture = Texture(diffuseTexturePath);
        const Texture defaultNormalTexture = Texture(normalTexturePath);
        diffuseTexture = defaultDiffuseTexture;
        normalTexture = defaultNormalTexture;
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

    void Material::SetLight(LightObj *light, int i) {
        float lightType = light->GetType();
        std::string lightUniformString = "lights[" + std::to_string(i) + "].";
        glUseProgram(materialShaderProgram);
        GLint lightColorUniform = glGetUniformLocation(materialShaderProgram, (lightUniformString + "color").c_str());
        GLint lightPositionUniform = glGetUniformLocation(materialShaderProgram, (lightUniformString + "position").c_str());
        GLint lightIntensityUniform = glGetUniformLocation(materialShaderProgram, (lightUniformString + "intensity").c_str());
        GLint lightSpecIntensityUniform = glGetUniformLocation(materialShaderProgram, (lightUniformString + "specularIntensity").c_str());
        GLint lightTypeUniform = glGetUniformLocation(materialShaderProgram, (lightUniformString + "type").c_str());
        glUniform1f(lightTypeUniform, lightType);
        glUniform4fv(lightColorUniform, 1, &light->GetColor()[0]);
        if (lightType == 0) {
            glUniform3fv(lightPositionUniform, 1, &light->transform.position[0]);
        }
        else if (lightType == 1) {
            glUniform3fv(lightPositionUniform, 1, &light->transform.GetFowDir()[0]);
        }
        glUniform1f(lightIntensityUniform, light->GetIntensity());
        glUniform1f(lightSpecIntensityUniform, light->GetSpecularIntensity());
        glBindVertexArray(0);
    }

    void Material::SetCamUniforms(Camera* camera) {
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

    Texture& Material::GetDiffuseTexture() { return diffuseTexture; }
    Texture& Material::GetNormalTexture() { return normalTexture; }
} // core