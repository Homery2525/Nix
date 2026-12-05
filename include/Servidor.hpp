
#pragma once
#include <chrono>
#include <ctime>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "Ajustes.hpp"
#include "Asistente.hpp"
#include "Habilidades.hpp"
#include "Http.hpp"
#include "Json.hpp"

struct ConfigServidor {
    std::string web = "./web", datos = "./datos";
    std::string zonaInicial = "UTC", tratoInicial = "señor", ciudadInicial;
    std::string claveAutodestruccion;
    std::chrono::milliseconds demoraAutodestruccion{10000};
    std::vector<std::string> hostsPermitidos;
    std::function<std::time_t()> reloj;
};

class Servidor {
public:
    explicit Servidor(ConfigServidor cfg, FuncionHttp http = httpCurl);
    ~Servidor();

    RespuestaServidor manejar(const PeticionHttp& peticion);
    Json responder(const std::string& texto);

private:
    RespuestaServidor get(const PeticionHttp&);
    RespuestaServidor post(const PeticionHttp&);
    RespuestaServidor estatico(const std::string& ruta);
    bool hostPermitido(const PeticionHttp&) const;

    Json estadoAjustes() const;
    Json tareasJson() const;
    Json notasJson() const;
    Json climaJson();
    std::string procesarNucleo(const std::string& texto);
    std::string generarIcs() const;
    void ejecutarBorradoAutodestruccion();
    std::optional<std::string> recomendarLocal(const std::string& texto, const std::string& contextoPrevio = "");
    std::string contextoConversacionLocal() const;
    std::time_t ahora() const { return cfg_.reloj ? cfg_.reloj() : std::time(nullptr); }
    void guardarAjustes() const { ajustes_.guardar(cfg_.datos + "/ajustes.json"); }
    void cambiarTrato(const std::string& nuevo);
    habilidades::Contexto& contextoHabilidades();

    ConfigServidor cfg_;
    FuncionHttp http_;
    mutable std::mutex m_;
    Ajustes ajustes_;
    std::unique_ptr<Asistente> asistente_;
    std::string tz_ = "UTC";
    habilidades::Memoria memHab_;
    habilidades::Contexto ctxHab_;
    std::vector<std::pair<std::string, std::string>> memoriaLocal_;
    std::string recomendacionPendiente_;
    Json outfitJson_;
    Json climaCache_;
    std::time_t climaHora_ = 0;
    std::string climaCiudad_;
    std::vector<std::string> opcionesAnimo_;
    std::string actividadAnimoElegida_;
    bool esperandoEleccionAnimo_ = false;
    bool esperandoHoraAnimo_ = false;
    bool autodestruccionIniciada_ = false;
    bool autodestruccionCompletada_ = false;
    std::string errorAutodestruccion_;
    std::thread hiloAutodestruccion_;
    std::time_t inicio_;
};
