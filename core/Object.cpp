//
// Created by Gebruiker on 20-11-2026.
//

#include "Object.h"

namespace core {
    void Object::SetName(std::string name) {
        this->name = name;
    }

    const std::string Object::GetName() {
        return name;
    }
} // core