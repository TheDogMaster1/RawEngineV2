//
// Created by Gebruiker on 20-11-2026.
//

#ifndef RAWENGINE_OBJECT_H
#define RAWENGINE_OBJECT_H
#include <string>
#include "Transform.h"
#include "Material.h"

namespace core {
    class Object {
    protected:
        std::string name = "obj";
    public:
        bool enabled = true;
        Transform transform;
        void SetName(std::string name);
        const std::string GetName();
    };
} // core

#endif //RAWENGINE_OBJECT_H
