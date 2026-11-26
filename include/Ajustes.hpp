// Ajustes.hpp - Preferencias del usuario, guardadas en <datos>/ajustes.json.
#pragma once
#include <cstddef>
#include <string>

#include "Json.hpp"

struct Ajustes {
    std::string proveedor = "local";  // local (sin IA) | claude | gemini | ollama
    std::string nivel = "equilibrado";  // rapido | equilibrado | profundo (solo Claude)
    std::string modeloGemini = "gemini-3.7-flash";
    std::string modeloOllama = "llama3.2";
    std::string trato = "señor";
    std::string ciudad;

    void cargar(const std::string& ruta);
    void guardar(const std::string& ruta) const;
    void actualizar(const Json& cambios);  // valida cada campo; ignora lo que no sea válido
};

std::string recortarUtf8(const std::string& s, size_t maxBytes);  // sin partir un carácter a la mitad
