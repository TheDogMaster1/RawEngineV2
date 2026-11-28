#include "model.h"
#include "Transform.h"
#include <glm/gtc/matrix_transform.hpp>

namespace core {
    void Model::render(GLenum drawMode) {
        for (int i = 0; i < meshes.size(); ++i) {
            meshes[i].render(drawMode);
        }
    }

    void Model::SetMaterial(Material material) {
        this->material = material;
    }

    void Model::SetMaterialTextures() {
        material.SetTextures();
    }

    void Model::SetMaterialMatrixUniform() {
        const unsigned int shaderProgram = material.GetShaderProgram();
        GLint mMatrixUniform = glGetUniformLocation(shaderProgram, "mMatrix");
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(mMatrixUniform, 1, GL_FALSE, glm::value_ptr(transform.getModelMatrix()));
        glBindVertexArray(0);
    }
}
