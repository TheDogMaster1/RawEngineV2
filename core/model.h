#pragma once

#include <vector>
#include <glm/ext/matrix_float4x4.hpp>
#include "mesh.h"
#include "Object.h"


namespace core {
    class Model : public Object {
    private:
        std::vector<core::Mesh> meshes;
        Material* material = nullptr;
    public:

        Model(std::vector<core::Mesh> meshes) : meshes(meshes) {}
        Model(std::vector<core::Mesh> meshes, core::Material material) : meshes(meshes), material(&material) {}
        ~Model() {
            material = nullptr;
        }
        void SetMaterial(Material &material);
        void SetMaterialMatrixUniform();
        void SetMaterialTextures();
        void render(GLenum drawMode);

        Material* GetCurrentMaterial();
    };
}
