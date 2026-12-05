#include "Repositorio.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <functional>
#include <ostream>
#include <set>
#include <utility>

#include "Texto.hpp"

namespace {



bool escribirAtomico(const std::string& ruta, const std::function<void(std::ostream&)>& escribir) {
    const std::string temporal = ruta + ".tmp";
    {
        std::ofstream f(temporal, std::ios::trunc);
        if (!f) return false;
        escribir(f);
        f.flush();
        if (!f) return false;
    }
    std::error_code ec;
    std::filesystem::rename(temporal, ruta, ec);
    if (ec) { std::filesystem::remove(temporal, ec); return false; }
    return true;
}

}

Repositorio::Repositorio(std::string carpeta) : carpeta_(std::move(carpeta)) {
    if (!carpeta_.empty()) cargar();
}

Repositorio::Repositorio(const Repositorio& otro)
    : carpeta_(otro.carpeta_),
      tareas_(otro.tareas_),
      notas_(otro.notas_),
      prendas_(otro.prendas_),
      sigIdTarea_(otro.sigIdTarea_),
      sigIdNota_(otro.sigIdNota_),
      sigIdPrenda_(otro.sigIdPrenda_) {
    reconstruirIndices();
}

Repositorio::Repositorio(Repositorio&& otro)
    : carpeta_(std::move(otro.carpeta_)),
      tareas_(std::move(otro.tareas_)),
      notas_(std::move(otro.notas_)),
      prendas_(std::move(otro.prendas_)),
      notasVista_(std::move(otro.notasVista_)),
      notasVistaValida_(otro.notasVistaValida_),
      sigIdTarea_(otro.sigIdTarea_),
      sigIdNota_(otro.sigIdNota_),
      sigIdPrenda_(otro.sigIdPrenda_) {
    otro.notasVistaValida_ = false;
    otro.sigIdTarea_ = otro.sigIdNota_ = otro.sigIdPrenda_ = 1;
    reconstruirIndices();
    otro.reconstruirIndices();
}

Repositorio& Repositorio::operator=(const Repositorio& otro) {
    if (this != &otro) {
        carpeta_ = otro.carpeta_;
        tareas_ = otro.tareas_;
        notas_ = otro.notas_;
        prendas_ = otro.prendas_;
        notasVista_.clear();
        notasVistaValida_ = false;
        sigIdTarea_ = otro.sigIdTarea_;
        sigIdNota_ = otro.sigIdNota_;
        sigIdPrenda_ = otro.sigIdPrenda_;
        reconstruirIndices();
    }
    return *this;
}

Repositorio& Repositorio::operator=(Repositorio&& otro) {
    if (this != &otro) {
        carpeta_ = std::move(otro.carpeta_);
        tareas_ = std::move(otro.tareas_);
        notas_ = std::move(otro.notas_);
        prendas_ = std::move(otro.prendas_);
        notasVista_ = std::move(otro.notasVista_);
        notasVistaValida_ = otro.notasVistaValida_;
        sigIdTarea_ = otro.sigIdTarea_;
        sigIdNota_ = otro.sigIdNota_;
        sigIdPrenda_ = otro.sigIdPrenda_;
        otro.notasVistaValida_ = false;
        otro.sigIdTarea_ = otro.sigIdNota_ = otro.sigIdPrenda_ = 1;
        reconstruirIndices();
        otro.reconstruirIndices();
    }
    return *this;
}

void Repositorio::insertarTareaOrdenada(const Tarea& tarea) {
    auto posicion = tareas_.insertarOrdenado(tarea, [](const Tarea& a, const Tarea& b) { return a < b; });
    registrarTarea(posicion);
}

void Repositorio::registrarTarea(ListaEnlazada<Tarea>::iterator posicion) {
    const int id = posicion->id();
    nix_detail::EntradaIndice<Tarea> clave{id, {}};
    auto* entrada = indiceTareas_.search(clave);
    if (!entrada) {
        indiceTareas_.insert({id, posicion});
        return;
    }
    for (auto it = tareas_.begin(); it != tareas_.end(); ++it) {
        if (it->id() == id) {
            entrada->posicion = it;
            return;
        }
    }
}

void Repositorio::registrarNota(ListaEnlazada<Nota>::iterator posicion) {
    const int id = posicion->id();
    nix_detail::EntradaIndice<Nota> clave{id, {}};
    auto* entrada = indiceNotas_.search(clave);
    if (!entrada) {
        indiceNotas_.insert({id, posicion});
        return;
    }
    for (auto it = notas_.begin(); it != notas_.end(); ++it) {
        if (it->id() == id) {
            entrada->posicion = it;
            return;
        }
    }
}

void Repositorio::registrarPrenda(ListaEnlazada<Prenda>::iterator posicion) {
    const int id = posicion->id();
    nix_detail::EntradaIndice<Prenda> clave{id, {}};
    auto* entrada = indicePrendas_.search(clave);
    if (!entrada) {
        indicePrendas_.insert({id, posicion});
        return;
    }
    for (auto it = prendas_.begin(); it != prendas_.end(); ++it) {
        if (it->id() == id) {
            entrada->posicion = it;
            return;
        }
    }
}

void Repositorio::quitarTareaDelIndice(int id) {
    nix_detail::EntradaIndice<Tarea> clave{id, {}};
    indiceTareas_.remove(clave);
    for (auto it = tareas_.begin(); it != tareas_.end(); ++it) {
        if (it->id() == id) {
            indiceTareas_.insert({id, it});
            return;
        }
    }
}

void Repositorio::quitarNotaDelIndice(int id) {
    nix_detail::EntradaIndice<Nota> clave{id, {}};
    indiceNotas_.remove(clave);
    for (auto it = notas_.begin(); it != notas_.end(); ++it) {
        if (it->id() == id) {
            indiceNotas_.insert({id, it});
            return;
        }
    }
}

void Repositorio::quitarPrendaDelIndice(int id) {
    nix_detail::EntradaIndice<Prenda> clave{id, {}};
    indicePrendas_.remove(clave);
    for (auto it = prendas_.begin(); it != prendas_.end(); ++it) {
        if (it->id() == id) {
            indicePrendas_.insert({id, it});
            return;
        }
    }
}

void Repositorio::reconstruirIndices() {
    indiceTareas_.clear();
    indiceNotas_.clear();
    indicePrendas_.clear();
    for (auto it = tareas_.begin(); it != tareas_.end(); ++it) registrarTarea(it);
    for (auto it = notas_.begin(); it != notas_.end(); ++it) registrarNota(it);
    for (auto it = prendas_.begin(); it != prendas_.end(); ++it) registrarPrenda(it);
}

void Repositorio::cargar() {
    tareas_.limpiar();
    notas_.limpiar();
    prendas_.limpiar();
    indiceTareas_.clear();
    indiceNotas_.clear();
    indicePrendas_.clear();
    notasVistaValida_ = false;
    std::string linea;
    {


        std::vector<Tarea> leidas;
        std::ifstream f(carpeta_ + "/tareas.txt");
        while (std::getline(f, linea))
            if (auto t = Tarea::deserializar(linea)) {
                sigIdTarea_ = std::max(sigIdTarea_, t->id() + 1);
                leidas.push_back(std::move(*t));
            }
        std::sort(leidas.begin(), leidas.end());
        for (Tarea& t : leidas) {
            tareas_.push_back(std::move(t));
            auto posicion = tareas_.end();
            --posicion;
            registrarTarea(posicion);
        }
    }
    {
        std::ifstream f(carpeta_ + "/notas.txt");
        while (std::getline(f, linea))
            if (auto n = Nota::deserializar(linea)) {
                sigIdNota_ = std::max(sigIdNota_, n->id() + 1);
                notas_.push_back(*n);
                auto posicion = notas_.end();
                --posicion;
                registrarNota(posicion);
            }
    }
    {
        std::vector<Prenda> leidas;
        std::ifstream f(carpeta_ + "/closet.txt");
        while (std::getline(f, linea))
            if (auto p = Prenda::deserializar(linea)) {
                sigIdPrenda_ = std::max(sigIdPrenda_, p->id() + 1);
                leidas.push_back(std::move(*p));
            }
        std::sort(leidas.begin(), leidas.end(), [](const Prenda& a, const Prenda& b) { return a.id() < b.id(); });
        for (Prenda& p : leidas) {
            prendas_.push_back(std::move(p));
            auto posicion = prendas_.end();
            --posicion;
            registrarPrenda(posicion);
        }
    }
}

void Repositorio::persistirTareas() const {
    if (carpeta_.empty()) return;
    escribirAtomico(carpeta_ + "/tareas.txt", [&](std::ostream& f) {
        for (const Tarea& t : tareas_) f << t.serializar() << '\n';
    });
}

void Repositorio::persistirNotas() const {
    if (carpeta_.empty()) return;
    escribirAtomico(carpeta_ + "/notas.txt", [&](std::ostream& f) {
        for (const Nota& n : notas_) f << n.serializar() << '\n';
    });
}

void Repositorio::persistirCloset() const {
    if (carpeta_.empty()) return;
    escribirAtomico(carpeta_ + "/closet.txt", [&](std::ostream& f) {
        for (const Prenda& p : prendas_) f << p.serializar() << '\n';
    });
}

void Repositorio::guardar() const {
    persistirTareas();
    persistirNotas();
    persistirCloset();
}

Tarea Repositorio::agregarTarea(Tarea t) {
    t.setId(sigIdTarea_++);
    insertarTareaOrdenada(t);
    persistirTareas();
    return t;
}

template <typename F>
bool Repositorio::modificar(int id, F&& f) {
    nix_detail::EntradaIndice<Tarea> clave{id, {}};
    auto* entrada = indiceTareas_.search(clave);
    if (!entrada) return false;
    auto posicion = entrada->posicion;
    Tarea t = std::move(*posicion);
    tareas_.erase(posicion);
    quitarTareaDelIndice(id);
    f(t);
    insertarTareaOrdenada(t);
    persistirTareas();
    return true;
}

bool Repositorio::completarTarea(int id) { return modificar(id, [](Tarea& t) { t.completar(); }); }

bool Repositorio::reabrirTarea(int id) { return modificar(id, [](Tarea& t) { t.reabrir(); }); }

bool Repositorio::reprogramarTarea(int id, std::time_t cuando, bool tieneHora) {
    return modificar(id, [&](Tarea& t) { t.reprogramar(cuando, tieneHora); });
}

Tarea Repositorio::restaurarTarea(Tarea t) {
    sigIdTarea_ = std::max(sigIdTarea_, t.id() + 1);
    insertarTareaOrdenada(t);
    persistirTareas();
    return t;
}

bool Repositorio::eliminarTarea(int id) {
    nix_detail::EntradaIndice<Tarea> clave{id, {}};
    auto* entrada = indiceTareas_.search(clave);
    if (!entrada) return false;
    auto posicion = entrada->posicion;
    tareas_.erase(posicion);
    quitarTareaDelIndice(id);
    persistirTareas();
    return true;
}

std::optional<Tarea> Repositorio::obtenerTarea(int id) const {
    nix_detail::EntradaIndice<Tarea> clave{id, {}};
    const auto* entrada = indiceTareas_.search(clave);
    if (!entrada) return std::nullopt;
    return *entrada->posicion;
}

std::vector<Tarea> Repositorio::tareas() const { return tareas_.comoVector(); }

std::vector<Tarea> Repositorio::pendientes() const {
    std::vector<Tarea> r;
    for (const Tarea& t : tareas_) if (!t.completada()) r.push_back(t);
    return r;
}

size_t Repositorio::contarPendientes() const {
    size_t n = 0;
    for (const Tarea& t : tareas_) if (!t.completada()) ++n;
    return n;
}

std::optional<int> Repositorio::buscarTarea(const std::string& consulta, bool soloPendientes) const {
    std::string q = texto::normalizar(consulta);
    if (q.empty()) return std::nullopt;

    if (q.size() <= 3 && std::all_of(q.begin(), q.end(), [](unsigned char c) { return std::isdigit(c); })) {

        const size_t idx = static_cast<size_t>(std::stoi(q));
        size_t n = 0;
        if (idx >= 1)
            for (const Tarea& t : tareas_)
                if (!t.completada() && ++n == idx) return t.id();
        return std::nullopt;
    }

    static const std::set<std::string> vacias = {"de", "la", "el", "los", "las", "del", "un", "una", "que",
                                                 "para", "con", "por", "mi", "en", "y", "a", "tarea"};
    std::vector<std::string> palabras;
    for (auto& w : texto::dividir(q)) if (!vacias.count(w)) palabras.push_back(w);
    if (palabras.empty()) return std::nullopt;

    int mejorId = -1, mejorPuntaje = 0;
    for (const Tarea& t : tareas_) {
        if (soloPendientes && t.completada()) continue;
        const std::string titulo = texto::normalizar(t.titulo());
        int puntaje = 0;
        for (auto& w : palabras) if (texto::contiene(titulo, w)) ++puntaje;
        if (puntaje > mejorPuntaje) { mejorPuntaje = puntaje; mejorId = t.id(); }
    }
    if (mejorId < 0) return std::nullopt;
    return mejorId;
}

Nota Repositorio::agregarNota(Nota n) {
    n.setId(sigIdNota_++);
    notas_.push_back(n);
    auto posicion = notas_.end();
    --posicion;
    registrarNota(posicion);
    notasVistaValida_ = false;
    persistirNotas();
    return n;
}

bool Repositorio::eliminarNota(int id) {
    nix_detail::EntradaIndice<Nota> clave{id, {}};
    auto* entrada = indiceNotas_.search(clave);
    if (!entrada) return false;
    auto posicion = entrada->posicion;
    notas_.erase(posicion);
    quitarNotaDelIndice(id);
    notasVistaValida_ = false;
    persistirNotas();
    return true;
}

Prenda Repositorio::agregarPrenda(Prenda p) {
    p.setId(sigIdPrenda_++);
    prendas_.push_back(p);
    auto posicion = prendas_.end();
    --posicion;
    registrarPrenda(posicion);
    persistirCloset();
    return p;
}

Prenda Repositorio::restaurarPrenda(Prenda p) {
    sigIdPrenda_ = std::max(sigIdPrenda_, p.id() + 1);
    auto posicion = prendas_.insertarOrdenado(p, [](const Prenda& a, const Prenda& b) { return a.id() < b.id(); });
    registrarPrenda(posicion);
    persistirCloset();
    return p;
}

bool Repositorio::eliminarPrenda(int id) {
    nix_detail::EntradaIndice<Prenda> clave{id, {}};
    auto* entrada = indicePrendas_.search(clave);
    if (!entrada) return false;
    auto posicion = entrada->posicion;
    prendas_.erase(posicion);
    quitarPrendaDelIndice(id);
    persistirCloset();
    return true;
}

size_t Repositorio::vaciarCloset() {
    const size_t n = prendas_.size();
    indicePrendas_.clear();
    prendas_.limpiar();
    persistirCloset();
    return n;
}

std::optional<Prenda> Repositorio::obtenerPrenda(int id) const {
    nix_detail::EntradaIndice<Prenda> clave{id, {}};
    const auto* entrada = indicePrendas_.search(clave);
    if (!entrada) return std::nullopt;
    return *entrada->posicion;
}

bool Repositorio::existePrenda(const Prenda& nueva) const {
    const std::string nombre = texto::normalizar(nueva.nombre());
    for (const Prenda& p : prendas_)
        if (p.categoria() == nueva.categoria() && p.estilo() == nueva.estilo() && texto::normalizar(p.nombre()) == nombre)
            return true;
    return false;
}

std::optional<int> Repositorio::buscarPrenda(const std::string& consulta) const {
    const std::string q = texto::normalizar(consulta);
    if (q.empty()) return std::nullopt;
    if (q.size() <= 3 && std::all_of(q.begin(), q.end(), [](unsigned char c) { return std::isdigit(c); })) {
        const size_t idx = static_cast<size_t>(std::stoi(q));
        size_t n = 0;
        if (idx >= 1)
            for (const Prenda& p : prendas_)
                if (++n == idx) return p.id();
        return std::nullopt;
    }
    static const std::set<std::string> vacias = {"de", "la", "el", "los", "las", "del", "un", "una", "mi", "mis", "en", "y", "a", "prenda"};
    std::vector<std::string> palabras;
    for (auto& w : texto::dividir(q)) if (!vacias.count(w)) palabras.push_back(w);
    if (palabras.empty()) return std::nullopt;
    int mejorId = -1, mejorPuntaje = 0;
    for (const Prenda& p : prendas_) {
        const std::string campo = texto::normalizar(p.nombre() + " " + p.categoria() + " " + p.color());
        int puntaje = 0;
        for (auto& w : palabras) if (texto::contiene(campo, w)) ++puntaje;
        if (puntaje > mejorPuntaje) { mejorPuntaje = puntaje; mejorId = p.id(); }
    }
    if (mejorId < 0) return std::nullopt;
    return mejorId;
}
