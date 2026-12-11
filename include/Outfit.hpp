
#pragma once
#include <optional>
#include <string>
#include <vector>

#include "Modelos.hpp"

struct Outfit {
    std::string estilo;
    bool vestidoPreferido = false;
    std::optional<Prenda> superior, inferior, vestido, calzado, abrigo;
    std::vector<std::string> faltantes;
    bool completo() const { return vestidoPreferido ? vestido && calzado : superior && inferior && calzado; }
    bool vacio() const { return !superior && !inferior && !vestido && !calzado && !abrigo; }
};





Outfit armarOutfit(const std::vector<Prenda>& closet, const std::string& estilo,
                   const std::string& colorPreferido = "", bool necesitaAbrigo = false,
                   bool vestidoPreferido = false, unsigned variacion = 0);


std::string describirOutfit(const Outfit& outfit);
