
#pragma once
#include <cstddef>
#include <string>

#include "Json.hpp"

struct Ajustes {
    std::string trato = "señor";
    std::string ciudad;

    void cargar(const std::string& ruta);
    void guardar(const std::string& ruta) const;
    void actualizar(const Json& cambios);
};

std::string recortarUtf8(const std::string& s, size_t maxBytes);
