// Cerebros.hpp - Cerebros opcionales para temas abiertos: Claude (búsqueda web), Gemini y Ollama (local).
#pragma once
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Http.hpp"

namespace cerebros {

struct ErrorNube : std::runtime_error {  // mensaje ya redactado para el usuario
    int codigo;
    std::string detalle;
    ErrorNube(const std::string& mensaje, int cod = 0, std::string det = "") : std::runtime_error(mensaje), codigo(cod), detalle(std::move(det)) {}
};

using Historial = std::vector<std::pair<std::string, std::string>>;  // (pregunta, respuesta)

struct Peticion {
    std::string pregunta, trato, tareas, preferencias, ahora;
    Historial historial;
};

struct Claves {
    std::string claude, gemini, ollamaUrl;
};

std::string instrucciones(const std::string& trato, const std::string& tareas, const std::string& preferencias,
                          const std::string& ahora, bool conWeb, bool corta = false);

std::string consultarClaude(const Peticion&, const std::string& nivel, const Claves&, const FuncionHttp&);
// sinBusqueda: se activa si la cuenta gratuita rechaza la búsqueda de Google; se recuerda entre llamadas.
std::string consultarGemini(const Peticion&, const std::string& modelo, const Claves&, const FuncionHttp&, bool& sinBusqueda);
std::string consultarOllama(const Peticion&, const std::string& modelo, const Claves&, const FuncionHttp&);

}  // namespace cerebros
