// Servidor.hpp - Lógica del servidor: enrutado de mensajes, API JSON, calendario .ics y archivos estáticos.
#pragma once
#include <ctime>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "Ajustes.hpp"
#include "Asistente.hpp"
#include "Cerebros.hpp"
#include "Habilidades.hpp"
#include "Http.hpp"
#include "Json.hpp"

struct ConfigServidor {
    std::string web = "./web", datos = "./datos";
    std::string claveClaude, claveGemini, ollamaUrl = "http://ollama:11434";
    std::string zonaInicial = "UTC", tratoInicial = "señor", ciudadInicial;
    std::vector<std::string> hostsPermitidos;  // además de localhost
    std::function<std::time_t()> reloj;        // solo para pruebas
};

class Servidor {
public:
    explicit Servidor(ConfigServidor cfg, FuncionHttp http = httpCurl);

    RespuestaServidor manejar(const PeticionHttp& peticion);  // punto de entrada del servidor HTTP
    Json responder(const std::string& texto);                 // un mensaje del usuario -> respuesta (público para pruebas)

private:
    RespuestaServidor get(const PeticionHttp&);
    RespuestaServidor post(const PeticionHttp&);
    RespuestaServidor estatico(const std::string& ruta);
    bool hostPermitido(const PeticionHttp&) const;

    Json estadoAjustes() const;
    Json tareasJson() const;
    Json notasJson() const;
    Json climaJson();
    std::string procesarNucleo(const std::string& texto);  // asistente + outfit para la tarjeta
    std::string generarIcs() const;
    std::string contextoTareas() const;
    std::string contextoPreferencias() const;
    std::optional<std::string> recomendarLocal(const std::string& texto, const std::string& contextoPrevio = "");
    std::string contextoConversacionLocal() const;
    std::time_t ahora() const { return cfg_.reloj ? cfg_.reloj() : std::time(nullptr); }
    void guardarAjustes() const { ajustes_.guardar(cfg_.datos + "/ajustes.json"); }
    void cambiarTrato(const std::string& nuevo);
    habilidades::Contexto& contextoHabilidades();

    ConfigServidor cfg_;
    FuncionHttp http_;
    mutable std::mutex m_;  // protege el núcleo, los ajustes y la memoria
    Ajustes ajustes_;
    std::unique_ptr<Asistente> asistente_;
    std::string tz_ = "UTC";
    habilidades::Memoria memHab_;
    habilidades::Contexto ctxHab_;
    cerebros::Historial memoria_;
    cerebros::Historial memoriaLocal_;
    std::string recomendacionPendiente_;
    Json outfitJson_;                // outfit de la respuesta en curso (la interfaz lo dibuja como tarjeta)
    Json climaCache_;                // el clima se consulta como mucho cada 10 minutos
    std::time_t climaHora_ = 0;
    std::string climaCiudad_;
    std::vector<std::string> opcionesAnimo_;
    std::string actividadAnimoElegida_;
    bool esperandoEleccionAnimo_ = false;
    bool esperandoHoraAnimo_ = false;
    bool geminiSinBusqueda_ = false;
    std::time_t inicio_;
};
