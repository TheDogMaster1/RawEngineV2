#include "model.h"
#include "Transform.h"
#include <glm/gtc/matrix_transform.hpp>

namespace core {
    void Model::render(GLenum drawMode) {
        if (!enabled) return;
        for (int i = 0; i < meshes.size(); ++i) {
            meshes[i].render(drawMode);
        }
    }

    void Model::SetMaterial(Material &material) {
        this->material = &material;
    }

    void Model::SetMaterialTextures() {
        if (material->GetShaderProgram() == 0) {
            printf("No material found in %s.\n", name.c_str());
            return;
        }
        material->SetTextures();
    }

    void Model::SetMaterialMatrixUniform() {
        const unsigned int shaderProgram = material->GetShaderProgram();
        if (shaderProgram == 0) {
            printf("No material found in %s.\n", name.c_str());
            return;
        }
        GLint mMatrixUniform = glGetUniformLocation(shaderProgram, "mMatrix");
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(mMatrixUniform, 1, GL_FALSE, glm::value_ptr(transform.getModelMatrix()));
        glBindVertexArray(0);
    }

    Material Model::GetCurrentMaterial() {
        return *material;
    }
}
