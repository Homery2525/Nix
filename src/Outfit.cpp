#include "Outfit.hpp"

#include <set>

#include "Texto.hpp"

namespace {

bool neutro(const std::string& color) {
    static const std::set<std::string> n = {"negro", "blanco", "gris", "beige", "crema", "marron"};
    return n.count(color) > 0;
}

bool sonTacones(const Prenda& prenda) {
    for (const std::string& palabra : texto::dividir(texto::normalizar(prenda.nombre())))
        if (palabra == "tacon" || palabra == "tacones") return true;
    return false;
}

std::optional<Prenda> mejor(const std::vector<Prenda>& closet, const std::string& categoria, const std::string& estilo,
                            const std::string& colorPreferido, const std::string& colorSuperior, unsigned variacion,
                            bool preferirTacones = false) {
    std::vector<const Prenda*> candidatas;
    int mejorPuntaje = -1000;
    for (const Prenda& p : closet) {
        if (p.categoria() != categoria || (!estilo.empty() && p.estilo() != estilo)) continue;
        int puntaje = 0;
        if (preferirTacones && sonTacones(p)) puntaje += 10;
        if (!colorPreferido.empty() && p.color() == colorPreferido)
            puntaje += (categoria == "superior" || categoria == "vestido") ? 3 : 1;
        if (categoria != "superior") {
            if (neutro(p.color())) puntaje += 2;
            if (!colorSuperior.empty() && p.color() == colorSuperior && !neutro(p.color())) puntaje -= 3;
        }
        if (puntaje > mejorPuntaje) {
            mejorPuntaje = puntaje;
            candidatas.clear();
        }
        if (puntaje == mejorPuntaje) candidatas.push_back(&p);
    }
    if (candidatas.empty()) return std::nullopt;
    return *candidatas[variacion % candidatas.size()];
}

std::string etiquetaFaltante(const std::string& categoria, const std::string& estilo) {
    const std::string base = categoria == "superior" ? "parte de arriba" : categoria == "inferior" ? "parte de abajo" : categoria;
    return estilo.empty() ? base : base + " " + estilo;
}

}

Outfit armarOutfit(const std::vector<Prenda>& closet, const std::string& estilo, const std::string& colorPreferido,
                   bool necesitaAbrigo, bool vestidoPreferido, unsigned variacion) {
    Outfit o;
    o.estilo = estilo;
    o.vestidoPreferido = vestidoPreferido;
    std::string colorBase;
    if (vestidoPreferido) {
        o.vestido = mejor(closet, "vestido", estilo, colorPreferido, "", variacion);
        if (o.vestido) colorBase = o.vestido->color();
        if (!o.vestido) o.faltantes.push_back(etiquetaFaltante("vestido", estilo));
    } else {
        o.superior = mejor(closet, "superior", estilo, colorPreferido, "", variacion);
        if (o.superior) colorBase = o.superior->color();
        o.inferior = mejor(closet, "inferior", estilo, colorPreferido, colorBase, variacion);
        if (!o.superior) o.faltantes.push_back(etiquetaFaltante("superior", estilo));
        if (!o.inferior) o.faltantes.push_back(etiquetaFaltante("inferior", estilo));
    }
    o.calzado = mejor(closet, "calzado", estilo, colorPreferido, colorBase, variacion, vestidoPreferido);
    if (necesitaAbrigo) o.abrigo = mejor(closet, "abrigo", estilo, colorPreferido, colorBase, variacion);
    if (!o.calzado) o.faltantes.push_back(etiquetaFaltante("calzado", estilo));
    if (necesitaAbrigo && !o.abrigo) o.faltantes.push_back(etiquetaFaltante("abrigo", estilo));
    return o;
}

std::string describirOutfit(const Outfit& o) {
    std::vector<std::string> piezas;
    for (const auto* p : {&o.superior, &o.inferior, &o.vestido, &o.calzado})
        if (*p) piezas.push_back((*p)->nombre());
    std::string r;
    for (size_t i = 0; i < piezas.size(); ++i)
        r += (i == 0 ? "" : i + 1 == piezas.size() ? " y " : ", ") + piezas[i];
    if (o.abrigo) r += (r.empty() ? "" : " y, por encima, ") + o.abrigo->nombre();
    return r;
}
