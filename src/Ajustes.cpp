#include "Ajustes.hpp"

#include <fstream>
#include <sstream>

std::string recortarUtf8(const std::string& s, size_t maxBytes) {
    if (s.size() <= maxBytes) return s;
    size_t n = maxBytes;
    while (n > 0 && n < s.size() && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}

namespace {

std::string recortar(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

}

void Ajustes::actualizar(const Json& c) {
    auto texto = [&](const char* clave) { return recortarUtf8(recortar(c.at(clave).texto()), 80); };
    if (c.contiene("trato") && !texto("trato").empty()) trato = texto("trato");
    if (c.contiene("ciudad")) ciudad = texto("ciudad");
}

void Ajustes::cargar(const std::string& ruta) {
    std::ifstream in(ruta);
    if (!in) return;
    std::stringstream ss;
    ss << in.rdbuf();
    if (auto j = Json::parse(ss.str())) actualizar(*j);
}

void Ajustes::guardar(const std::string& ruta) const {
    Json j = Json::objeto();
    j["trato"] = trato; j["ciudad"] = ciudad;
    std::ofstream out(ruta, std::ios::trunc);
    out << j.dump();
}
