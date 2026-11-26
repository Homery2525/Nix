#include "Servidor.hpp"
#include "ClosetApi.hpp"
#include "Texto.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using habilidades::norm;

namespace {

RespuestaServidor respuestaJson(const Json& j, int estado = 200) {
    return {estado, "application/json; charset=utf-8", j.dump(), {}};
}

RespuestaServidor error(int estado, const std::string& mensaje) {
    Json j = Json::objeto();
    j["error"] = mensaje;
    return respuestaJson(j, estado);
}

std::string recortar(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

std::string tipoDe(const fs::path& p) {
    static const std::map<std::string, std::string> tipos = {
        {".html", "text/html; charset=utf-8"}, {".js", "text/javascript; charset=utf-8"}, {".css", "text/css; charset=utf-8"},
        {".svg", "image/svg+xml"}, {".png", "image/png"}, {".ico", "image/x-icon"}, {".json", "application/json"}};
    auto it = tipos.find(p.extension().string());
    return it == tipos.end() ? "application/octet-stream" : it->second;
}

const std::set<std::string> VERBOS_INVESTIGACION = {"investiga", "investigame", "busca", "buscame", "averigua", "googlea", "navega",
                                                    "analiza", "piensa", "razona", "compara", "explica", "explicame", "resume"};
const std::set<std::string> RELLENO = {"jarvis", "por", "favor", "oye", "hey"};

std::vector<std::string> separar(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream ss(s);
    for (std::string w; ss >> w;) out.push_back(w);
    return out;
}

bool contieneUna(const std::string& texto, const std::vector<std::string>& opciones) {
    const std::string rodeado = " " + texto + " ";
    for (const auto& opcion : opciones)
        if (rodeado.find(" " + opcion + " ") != std::string::npos) return true;
    return false;
}

std::optional<std::pair<std::string, std::string>> separarOpciones(const std::string& texto) {
    const std::string q = norm(texto);
    if (contieneUna(q, {"compara", "comparar"})) {
        const size_t pos = q.find(" y ");
        if (pos != std::string::npos) {
            std::string primero = recortar(q.substr(0, pos));
            std::string segundo = recortar(q.substr(pos + 3));
            if (!primero.empty() && !segundo.empty()) return std::make_pair(primero, segundo);
        }
    }
    const std::vector<std::string> conectores = {
        " frente a ", " versus ", " contra ", " vs ", " o ", " y la opcion b ", " y opcion b ",
        " y la alternativa b ", " y el plan b ", " y el modelo b ", " y la marca b ",
        " y la segunda ", " y el segundo ", " y segunda ", " y segundo ",
        " y el otro ", " y la otra ", " y otro ", " y otra ",
        " por otro lado ", " mientras que ", " en cambio "};
    for (const std::string& conector : conectores) {
        const size_t pos = q.find(conector);
        if (pos == std::string::npos) continue;
        std::string primero = recortar(q.substr(0, pos));
        std::string segundo = recortar(q.substr(pos + conector.size()));
        for (const char* inicioPregunta : {" deberia ", " cual es ", " cual ", " que elijo ",
                                            " cual elegir ", " entonces "}) {
            const size_t fin = segundo.find(inicioPregunta);
            if (fin != std::string::npos) segundo = recortar(segundo.substr(0, fin));
        }
        if (!primero.empty() && !segundo.empty()) return std::make_pair(primero, segundo);
    }

    const size_t opcionB = q.find("opcion b ");
    const size_t opcionA = q.find("opcion a ");
    if (opcionB != std::string::npos && opcionB > opcionA) {
        std::string primero = recortar(q.substr(opcionA + 9, opcionB - (opcionA + 9)));
        std::string segundo = recortar(q.substr(opcionB + 9));
        if (!primero.empty() && !segundo.empty()) return std::make_pair(primero, segundo);
    }
    return std::nullopt;
}

std::string criterioLibre(const std::string& texto) {
    const std::string q = norm(texto);
    static const std::vector<std::string> marcadores = {
        "lo que mas valoro es ", "lo mas importante es ", "mi prioridad es ",
        "me importa mas ", "me importa ", "priorizo ", "me interesa "};
    size_t inicio = std::string::npos;
    for (const std::string& marcador : marcadores) {
        const size_t pos = q.rfind(marcador);
        if (pos != std::string::npos &&
            (inicio == std::string::npos || pos + marcador.size() > inicio)) {
            inicio = pos + marcador.size();
        }
    }
    if (inicio == std::string::npos) return "";
    std::string valor = recortar(q.substr(inicio));
    for (const char* articuloTexto : {"el ", "la ", "lo ", "los ", "las ", "un ", "una "}) {
        const std::string articulo(articuloTexto);
        if (valor.rfind(articulo, 0) == 0) { valor.erase(0, articulo.size()); break; }
    }
    for (const char* finTexto : {" y ", " pero ", " aunque ", " al elegir ", " para mi "}) {
        const std::string fin(finTexto);
        const size_t pos = valor.find(fin);
        if (pos != std::string::npos) valor.resize(pos);
    }
    auto palabras = separar(valor);
    if (palabras.empty()) return "";
    valor.clear();
    for (size_t i = 0; i < palabras.size() && i < 3; ++i)
        valor += (i ? " " : "") + palabras[i];
    return valor;
}

std::optional<double> primerNumero(const std::string& texto) {
    static const std::regex numero(R"(([0-9]+(?:[.,][0-9]+)?))");
    std::smatch coincidencia;
    if (!std::regex_search(texto, coincidencia, numero)) return std::nullopt;
    std::string valor = coincidencia[1].str();
    std::replace(valor.begin(), valor.end(), ',', '.');
    try { return std::stod(valor); } catch (const std::exception&) { return std::nullopt; }
}

std::string describirOpcion(size_t indice) {
    return indice == 0 ? "la primera" : "la segunda";
}

std::optional<std::string> compararOpcionesLocal(const std::string& texto, const std::string& contextoPrevio,
                                                 const std::string& contextoCompleto) {
    const auto opciones = separarOpciones(texto);
    if (!opciones) return std::nullopt;
    const std::vector<std::pair<std::string, std::string>> criterios = {
        {"presupuesto", "el presupuesto"}, {"precio", "el precio"}, {"economico", "el precio"},
        {"bateria", "la autonomía"}, {"duracion", "la duración"}, {"rendimiento", "el rendimiento"},
        {"rapidez", "la rapidez"}, {"comodidad", "la comodidad"}, {"seguridad", "la seguridad"},
        {"calidad", "la calidad"}, {"tiempo", "el tiempo"}, {"estabilidad", "la estabilidad"},
        {"confiabilidad", "la confiabilidad"}, {"confiable", "la confiabilidad"},
        {"peso", "el peso"}, {"tamano", "el tamaño"}, {"espacio", "el espacio"},
        {"memoria", "la memoria"}, {"alcance", "el alcance"}, {"distancia", "la distancia"},
        {"facilidad", "la facilidad de uso"}, {"durable", "la durabilidad"}, {"durabilidad", "la durabilidad"}};
    const std::pair<std::string, std::string>* criterioElegido = nullptr;
    for (const auto& criterio : criterios)
        if (contieneUna(contextoCompleto, {criterio.first})) { criterioElegido = &criterio; break; }
    const std::string criterioPersonalizado = criterioElegido
        ? "" : criterioLibre(contextoPrevio.empty() ? contextoCompleto : contextoPrevio);
    if (!criterioElegido && criterioPersonalizado.empty())
        return "Ya tengo las dos alternativas. ¿Qué pesa más para usted al elegirlas: precio, calidad, comodidad, tiempo u otro criterio?";

    const std::string criterio = criterioElegido ? criterioElegido->first : criterioPersonalizado;
    const std::string etiquetaCriterio = criterioElegido ? criterioElegido->second : criterioPersonalizado;
    const std::string& a = opciones->first;
    const std::string& b = opciones->second;
    const auto numA = primerNumero(a), numB = primerNumero(b);
    std::optional<size_t> elegida;
    const bool menorEsMejor = criterio == "precio" || criterio == "presupuesto" ||
                              criterio == "economico" || criterio == "peso" ||
                              criterio == "tamano" || criterio == "tiempo";
    if (numA && numB && *numA != *numB)
        elegida = (menorEsMejor ? *numA < *numB : *numA > *numB) ? 0 : 1;

    auto contieneCualquiera = [](const std::string& lado, const std::vector<std::string>& palabras) {
        return contieneUna(lado, palabras);
    };
    if (!elegida) {
        std::vector<std::string> favorables;
        std::vector<std::string> desfavorables;
        if (criterio == "precio" || criterio == "presupuesto" || criterio == "economico") {
            favorables = {"barato", "barata", "economico", "economica", "cuesta menos", "mas barato", "mas barata"};
            desfavorables = {"caro", "cara", "cuesta mas"};
        } else if (criterio == "estabilidad" || criterio == "confiabilidad" || criterio == "confiable") {
            favorables = {"estable", "confiable", "fiable", "seguro", "segura", "resistente"};
            desfavorables = {"inestable", "poco fiable", "poco confiable", "fragil"};
        } else if (criterio == "comodidad") {
            favorables = {"comodo", "comoda", "ergonomico", "ergonomica", "ligero", "ligera"};
            desfavorables = {"incomodo", "incomoda", "pesado", "pesada"};
        } else if (criterio == "calidad" || criterio == "durable" || criterio == "durabilidad") {
            favorables = {"alta calidad", "mejor calidad", "durable", "duradero", "duradera", "resistente"};
            desfavorables = {"baja calidad", "mala calidad", "fragil", "desgastado"};
        } else if (criterio == "rendimiento" || criterio == "rapidez") {
            favorables = {"rapido", "rapida", "potente", "eficiente", "mejor rendimiento"};
            desfavorables = {"lento", "lenta", "menos potente"};
        } else if (criterio == "bateria" || criterio == "duracion") {
            favorables = {"dura mas", "mayor duracion", "larga duracion", "mas autonomia"};
            desfavorables = {"dura menos", "menor duracion", "poca autonomia"};
        } else {
            favorables = {"mas " + criterio, "mayor " + criterio, "mejor " + criterio,
                          "alta " + criterio, "alto " + criterio};
            desfavorables = {"menos " + criterio, "menor " + criterio, "peor " + criterio,
                             "baja " + criterio, "bajo " + criterio};
        }
        const bool aFavorable = contieneCualquiera(a, favorables);
        const bool bFavorable = contieneCualquiera(b, favorables);
        const bool aDesfavorable = contieneCualquiera(a, desfavorables);
        const bool bDesfavorable = contieneCualquiera(b, desfavorables);
        if (aFavorable != bFavorable) elegida = aFavorable ? 0 : 1;
        else if (aDesfavorable != bDesfavorable) elegida = aDesfavorable ? 1 : 0;
    }
    if (!elegida) {
        const std::string palabraCriterio = criterio == "economico" ? "precio" : criterio;
        const bool aMas = a.find("mas " + palabraCriterio) != std::string::npos;
        const bool bMas = b.find("mas " + palabraCriterio) != std::string::npos;
        const bool aMenos = a.find("menos " + palabraCriterio) != std::string::npos;
        const bool bMenos = b.find("menos " + palabraCriterio) != std::string::npos;
        if (aMas != bMas) elegida = aMas ? 0 : 1;
        else if (aMenos != bMenos) elegida = menorEsMejor ? (aMenos ? 0 : 1) : (aMenos ? 1 : 0);
    }
    if (!elegida)
        return "Entiendo que prioriza " + etiquetaCriterio +
               ", pero con esos datos no puedo distinguir cuál alternativa lo cumple mejor. ¿Qué diferencia concreta hay entre ellas en ese aspecto?";

    if (criterio == "estabilidad" || criterio == "confiabilidad" || criterio == "confiable")
        return "De las dos, le recomiendo la opción más estable porque usted prioriza la estabilidad.";
    const std::string razon = (criterio == "precio" || criterio == "presupuesto" || criterio == "economico")
        ? "prioriza el precio" : "prioriza " + (criterioElegido ? etiquetaCriterio.substr(3) : etiquetaCriterio);
    return "De las dos, le recomiendo " + describirOpcion(*elegida) +
           " porque, según lo que indica, es la que mejor cumple el criterio que " + razon + ".";
}

std::string minusculaInicial(std::string texto) {
    if (!texto.empty() && texto.front() >= 'A' && texto.front() <= 'Z')
        texto.front() = static_cast<char>(texto.front() - 'A' + 'a');
    return texto;
}

bool declaraPreferencia(const std::string& frase) {
    std::string normalizado = norm(frase);
    for (const char* prefijo : {"anota que ", "apunta que ", "guarda que ", "recuerda que "}) {
        const std::string textoPrefijo(prefijo);
        if (normalizado.rfind(textoPrefijo, 0) == 0) {
            normalizado.erase(0, textoPrefijo.size());
            break;
        }
    }
    for (const char* prefijo : {"me gusta ", "me gustan ", "me encanta ", "me encantan ",
                                "me fascina ", "me fascinan ", "me apasiona ", "me apasionan ",
                                "prefiero ", "adoro ", "mi color favorito es ", "mi comida favorita es ",
                                "mi bebida favorita es ", "mi estilo favorito es ", "mi actividad favorita es ",
                                "mis actividades favoritas son ", "disfruto "}) {
        const std::string p(prefijo);
        if (normalizado.rfind(p, 0) == 0 && normalizado.size() > p.size()) return true;
    }
    return false;
}

std::string quitarInvocacion(const std::string& frase) {
    const auto normalizado = texto::normalizarConMapa(frase);
    static const std::vector<std::string> invocaciones = {
        "oye nix", "hey nix", "ey nix", "hola nix", "nix",
        "oye jarvis", "hey jarvis", "ey jarvis", "hola jarvis", "jarvis"};
    for (const std::string& invocacion : invocaciones) {
        if (normalizado.s.compare(0, invocacion.size(), invocacion) != 0 ||
            normalizado.s.size() <= invocacion.size() || normalizado.s[invocacion.size()] != ' ')
            continue;
        const size_t contenido = normalizado.s.find_first_not_of(' ', invocacion.size());
        if (contenido == std::string::npos) return "";
        return recortar(frase.substr(normalizado.origen[contenido].first));
    }
    return frase;
}

bool consultaPreferencias(const std::string& frase) {
    const std::string q = norm(frase);
    if (contieneUna(q, {"mis cosas favoritas", "mis cosas preferidas", "mis favoritos", "mis favoritas",
                        "mis gustos", "mis preferencias", "mis preferencia", "que me gusta",
                        "que cosas me gustan", "cosas que me gustan", "que cosas prefiero",
                        "que me gusta hacer", "que me gusta realizar", "que actividades me gustan",
                        "que actividades disfruto", "cuales son mis actividades favoritas",
                        "cual es mi actividad favorita", "mis actividades favoritas",
                        "que es lo que me gusta", "que es lo que mas me gusta", "lo que mas me gusta",
                        "que es lo que prefiero", "que sabes de mis gustos", "que sabes de mis preferencias",
                        "recuerdas mis gustos", "recuerdas mis preferencias", "dime mis gustos",
                        "dime mis favoritos", "cuales son mis favoritos", "cuales son mis favoritas",
                        "cuales son mis preferencias", "que favoritos tengo", "que favoritas tengo"}))
        return true;

    const bool pregunta = contieneUna(q, {"que", "cual", "cuales", "dime", "recuerdas", "sabes",
                                          "lista", "muestra", "enumera"});
    const bool expresaGusto = q.find("favorit") != std::string::npos ||
                              contieneUna(q, {"prefiero", "preferidos", "preferidas", "gusta", "gustan",
                                             "encanta", "encantan", "disfruto", "disfruta", "pasatiempo",
                                             "pasatiempos"});
    return pregunta && expresaGusto;
}

enum class TipoPreferencia { Todas, Actividad, Comida, Bebida };

TipoPreferencia tipoConsultaPreferencias(const std::string& frase) {
    const std::string q = norm(frase);
    if (contieneUna(q, {"actividad", "actividades", "hacer", "pasatiempo", "pasatiempos"}))
        return TipoPreferencia::Actividad;
    if (contieneUna(q, {"comida", "comidas", "comer", "plato", "platos"}))
        return TipoPreferencia::Comida;
    if (contieneUna(q, {"bebida", "bebidas", "beber", "tomar"}))
        return TipoPreferencia::Bebida;
    return TipoPreferencia::Todas;
}

bool coincideTipoPreferencia(const std::string& contenido, TipoPreferencia tipo) {
    const std::string p = norm(contenido);
    if (tipo == TipoPreferencia::Todas) return true;
    if (tipo == TipoPreferencia::Actividad)
        return contieneUna(p, {"actividad", "actividades", "hacer", "caminar", "pasear", "senderismo",
                               "leer", "musica", "bailar", "cocinar", "jardineria", "plantas",
                               "dibujar", "pintar", "pelicula", "cine", "serie", "videojuegos",
                               "fotografia", "bicicleta", "correr", "natacion", "yoga", "ejercicio",
                               "mascota", "perro", "gato", "amigos", "familia", "jugar"});
    if (tipo == TipoPreferencia::Comida)
        return contieneUna(p, {"comida", "comer", "plato", "pizza", "pasta", "sushi", "arepa",
                               "taco", "hamburguesa", "restaurante", "receta", "cocina", "almorzar",
                               "cenar", "desayunar"});
    return contieneUna(p, {"bebida", "beber", "tomar", "cafe", "te", "jugo", "chocolate",
                           "limonada", "cerveza", "vino", "mate", "agua"});
}

std::string describirPreferencias(const std::vector<Nota>& notas, TipoPreferencia tipo) {
    const std::string etiqueta = tipo == TipoPreferencia::Actividad ? "actividades favoritas"
                               : tipo == TipoPreferencia::Comida ? "comidas favoritas"
                               : tipo == TipoPreferencia::Bebida ? "bebidas favoritas" : "gustos";
    std::string respuesta = "Esto es lo que tengo guardado sobre sus " + etiqueta + ":";
    size_t cantidad = 0;
    for (auto nota = notas.rbegin(); nota != notas.rend(); ++nota) {
        if (nota->categoria() != "Preferencias" || !coincideTipoPreferencia(nota->contenido(), tipo)) continue;
        respuesta += "\n• " + nota->contenido();
        ++cantidad;
    }
    if (cantidad == 0)
        return tipo == TipoPreferencia::Todas
                   ? "Aún no tengo preferencias guardadas en sus notas."
                   : "Aún no tengo guardadas sus " + etiqueta + ".";
    return respuesta;
}

std::optional<std::string> responderConsultaPersona(const std::string& frase, const std::vector<Nota>& notas) {
    const std::string q = norm(frase);
    if (!contieneUna(q, {"como se llama", "como se llaman", "quien es", "quienes son",
                         "cual es el nombre", "dime el nombre", "dime los nombres", "nombres de"}))
        return std::nullopt;

    struct Relacion {
        const char* consulta;
        const char* guardada;
        const char* etiquetaSingular;
        const char* etiquetaPlural;
        bool plural;
    };
    static const std::vector<Relacion> relaciones = {
        {"mi mejor amigo", "mejor amigo", "su mejor amigo", "sus mejores amigos", false},
        {"mi mejor amiga", "mejor amiga", "su mejor amiga", "sus mejores amigas", false},
        {"mis mejores amigos", "mejor amigo", "sus mejores amigos", "sus mejores amigos", true},
        {"mis mejores amigas", "mejor amiga", "sus mejores amigas", "sus mejores amigas", true},
        {"mi mama", "mamá", "su mamá", "sus mamás", false}, {"mi madre", "madre", "su madre", "sus madres", false},
        {"mi papa", "papá", "su papá", "sus papás", false}, {"mi padre", "padre", "su padre", "sus padres", false},
        {"mi hermano", "hermano", "su hermano", "sus hermanos", false},
        {"mi hermana", "hermana", "su hermana", "sus hermanas", false},
        {"mi abuelo", "abuelo", "su abuelo", "sus abuelos", false},
        {"mi abuela", "abuela", "su abuela", "sus abuelas", false},
        {"mi primo", "primo", "su primo", "sus primos", false}, {"mi prima", "prima", "su prima", "sus primas", false},
        {"mis amigos", "amigo", "su amigo", "sus amigos", true},
        {"mis amigas", "amiga", "su amiga", "sus amigas", true},
        {"mi amigo", "amigo", "su amigo", "sus amigos", false},
        {"mi amiga", "amiga", "su amiga", "sus amigas", false},
        {"mi pareja", "pareja", "su pareja", "sus parejas", false}};

    std::string respuesta;
    for (const Relacion& relacion : relaciones) {
        if (!contieneUna(q, {relacion.consulta})) continue;
        std::vector<std::string> nombres;
        std::vector<std::string> guardadas = {relacion.guardada};
        if (relacion.plural && std::string(relacion.guardada) == "amigo")
            guardadas.push_back("amiga");
        for (const Nota& nota : notas) {
            if (nota.categoria() != "Contexto personal") continue;
            bool coincideRelacion = false;
            for (const std::string& guardada : guardadas) {
                const std::string prefijo = "Persona: " + guardada;
                coincideRelacion = coincideRelacion || nota.titulo() == prefijo ||
                                   nota.titulo().rfind(prefijo + ": ", 0) == 0;
            }
            if (!coincideRelacion) continue;
            const size_t marca = nota.contenido().find(" se llama ");
            if (marca == std::string::npos) continue;
            const std::string nombre = nota.contenido().substr(marca + 10);
            if (std::find(nombres.begin(), nombres.end(), nombre) == nombres.end()) nombres.push_back(nombre);
        }

        if (!respuesta.empty()) respuesta += " ";
        const bool plural = relacion.plural || nombres.size() > 1;
        const std::string etiqueta = plural ? relacion.etiquetaPlural : relacion.etiquetaSingular;
        if (nombres.empty()) {
            respuesta += plural ? "Aún no tengo guardados los nombres de " + etiqueta + "."
                                : "Aún no tengo guardado el nombre de " + etiqueta + ".";
            continue;
        }
        respuesta += etiqueta + (plural ? " se llaman " : " se llama ");
        for (size_t i = 0; i < nombres.size(); ++i)
            respuesta += (i ? (i + 1 == nombres.size() ? " y " : ", ") : "") + nombres[i];
        respuesta += ".";
    }
    if (respuesta.empty()) return std::nullopt;
    return respuesta;
}

std::vector<std::string> actividadesPreferidas(const std::vector<Nota>& notas) {
    static const std::vector<std::pair<std::string, std::string>> actividades = {
        {"caminar", "Salir a caminar"}, {"pasear", "Salir a pasear"}, {"senderismo", "Hacer senderismo"},
        {"parque", "Dar un paseo por el parque"}, {"naturaleza", "Disfrutar de la naturaleza"},
        {"leer", "Leer un rato"}, {"musica", "Escuchar música"}, {"bailar", "Bailar"},
        {"cocinar", "Cocinar algo que disfrute"}, {"jardineria", "Cuidar sus plantas"},
        {"plantas", "Cuidar sus plantas"}, {"dibujar", "Dibujar"}, {"pintar", "Pintar"},
        {"pelicula", "Ver una película"}, {"cine", "Ver una película"}, {"serie", "Ver una serie"},
        {"videojuegos", "Jugar videojuegos"}, {"jugar", "Jugar algo que disfrute"},
        {"fotografia", "Salir a tomar fotografías"}, {"bicicleta", "Dar un paseo en bicicleta"},
        {"correr", "Salir a correr"}, {"natacion", "Ir a nadar"}, {"yoga", "Hacer yoga"},
        {"ejercicio", "Hacer ejercicio suave"}, {"mascota", "Pasar un rato con su mascota"},
        {"perro", "Pasar un rato con su perro"}, {"gato", "Pasar un rato con su gato"},
        {"amigos", "Compartir un rato con sus amigos"}, {"familia", "Compartir un rato con su familia"}};
    std::vector<std::string> resultado;
    for (auto nota = notas.rbegin(); nota != notas.rend(); ++nota) {
        if (nota->categoria() != "Preferencias") continue;
        const std::string preferencia = norm(nota->contenido());
        for (const auto& [clave, sugerencia] : actividades)
            if (contieneUna(preferencia, {clave}) &&
                std::find(resultado.begin(), resultado.end(), sugerencia) == resultado.end())
                resultado.push_back(sugerencia);
        if (resultado.size() >= 3) break;
    }
    return resultado;
}

bool expresaMalDia(const std::string& texto) {
    const std::string q = norm(texto);
    if (contieneUna(q, {"no estoy triste", "no tuve un mal dia", "no me siento mal", "estoy bien"}))
        return false;
    return contieneUna(q, {"mal dia", "dia dificil", "dia horrible", "estoy triste", "me siento triste",
                           "estoy desanimado", "estoy desanimada", "me siento desanimado", "me siento desanimada",
                           "estoy deprimido", "estoy deprimida", "me siento solo", "me siento sola",
                           "necesito animarme", "quiero animarme", "estoy de bajon", "me fue mal hoy",
                           "me fue fatal", "me fue terrible", "que dia tan malo", "hoy no ha sido mi dia",
                           "estoy teniendo un mal dia", "estoy pasando un mal momento", "ando triste",
                           "ando de bajon", "me siento mal", "me siento fatal", "estoy frustrado",
                           "estoy frustrada", "me siento agobiado", "me siento agobiada",
                           "necesito levantar el animo", "necesito distraerme", "no tengo ganas de nada",
                           "todo me sale mal", "nada me sale bien", "tuve un dia de perros",
                           "tuve un dia pesado", "tuve un dia terrible"});
}

// «llámame Daniel», «me llamo Daniel», «mi nombre es Daniel» (también tras «Nix,»).
std::optional<std::string> nombreDeclarado(const std::string& frase) {
    static const std::vector<std::vector<std::string>> patrones = {
        {"llamame"}, {"me", "llamo"}, {"mi", "nombre", "es"}, {"puedes", "llamarme"}, {"puede", "llamarme"}};
    const auto originales = separar(frase);
    std::vector<std::string> normales;
    for (const auto& w : originales) normales.push_back(norm(w));
    for (const auto& pat : patrones) {
        for (size_t k = 0; k <= 1 && k + pat.size() < originales.size() + 0; ++k) {  // como mucho un «Jarvis» delante
            bool igual = true;
            for (size_t j = 0; j < pat.size(); ++j) igual = igual && k + j < normales.size() && normales[k + j] == pat[j];
            if (!igual) continue;
            std::string nombre;
            size_t n = 0;
            for (size_t j = k + pat.size(); j < originales.size(); ++j, ++n) nombre += (n ? " " : "") + originales[j];
            while (!nombre.empty() && std::string(" .,;:!?¡¿\"'").find(nombre.back()) != std::string::npos) nombre.pop_back();
            while (!nombre.empty() && std::string(" .,;:!?\"'").find(nombre.front()) != std::string::npos) nombre.erase(nombre.begin());
            if (n >= 1 && n <= 3 && !nombre.empty()) return nombre;
        }
    }
    return std::nullopt;
}

std::string escaparIcs(const std::string& t) {
    std::string out;
    for (char c : t) {
        if (c == '\\' || c == ';' || c == ',') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

std::string formatoUtc(std::time_t t) {
    std::tm tm{};
    gmtime_r(&t, &tm);
    char b[24];
    std::strftime(b, sizeof b, "%Y%m%dT%H%M%SZ", &tm);
    return b;
}

std::string formatoDia(int y, int m, int d, int sumarDias = 0) {
    std::tm tm{};
    tm.tm_year = y - 1900; tm.tm_mon = m - 1; tm.tm_mday = d + sumarDias;
    std::time_t t = timegm(&tm);
    gmtime_r(&t, &tm);
    char b[16];
    std::strftime(b, sizeof b, "%Y%m%d", &tm);
    return b;
}

long idDe(const Json& j) {
    if (j.tipo() == Json::Tipo::Numero) return j.entero(-1);
    try { return std::stol(j.texto("-1")); } catch (...) { return -1; }
}

}  // namespace

// ───────────────────────── Construcción ─────────────────────────

Servidor::Servidor(ConfigServidor cfg, FuncionHttp http) : cfg_(std::move(cfg)), http_(std::move(http)), inicio_(std::time(nullptr)) {
    fs::create_directories(cfg_.datos);
    const std::string rutaAjustes = cfg_.datos + "/ajustes.json";
    const bool existia = fs::exists(rutaAjustes);
    ajustes_.trato = cfg_.tratoInicial.empty() ? "señor" : cfg_.tratoInicial;
    ajustes_.ciudad = cfg_.ciudadInicial;
    ajustes_.proveedor = !cfg_.claveClaude.empty() ? "claude" : !cfg_.claveGemini.empty() ? "gemini" : "local";
    if (existia) ajustes_.cargar(rutaAjustes);

    tz_ = habilidades::tzValida(cfg_.zonaInicial) ? cfg_.zonaInicial : "UTC";
    habilidades::fijarZona(tz_);
    asistente_ = std::make_unique<Asistente>(cfg_.datos, ajustes_.trato);
    if (cfg_.reloj) asistente_->usarReloj(cfg_.reloj);

    ctxHab_.memoria = &memHab_;
    ctxHab_.http = http_;
    ctxHab_.reloj = cfg_.reloj;
}

void Servidor::cambiarTrato(const std::string& nuevo) {
    ajustes_.trato = nuevo;
    asistente_ = std::make_unique<Asistente>(cfg_.datos, nuevo);  // recarga los mismos archivos
    if (cfg_.reloj) asistente_->usarReloj(cfg_.reloj);
}

habilidades::Contexto& Servidor::contextoHabilidades() {
    ctxHab_.trato = ajustes_.trato;
    ctxHab_.tz = tz_;
    ctxHab_.ciudad = ajustes_.ciudad;
    ctxHab_.estado = [this] {
        habilidades::EstadoSistema e;
        for (const Tarea& t : asistente_->tareas()) e.tareas += t.completada() ? 0 : 1;
        e.notas = static_cast<int>(asistente_->notas().size());
        e.nube = ajustes_.proveedor != "local";
        e.proveedor = ajustes_.proveedor == "claude" ? "Claude" : ajustes_.proveedor == "gemini" ? "Gemini" : ajustes_.proveedor == "ollama" ? "Ollama" : "";
        e.minutos = static_cast<int>((std::time(nullptr) - inicio_) / 60);
        return e;
    };
    return ctxHab_;
}

// ───────────────────────── Datos de la API ─────────────────────────

Json Servidor::estadoAjustes() const {
    Json j = Json::objeto();
    j["proveedor"] = ajustes_.proveedor; j["nivel"] = ajustes_.nivel; j["modeloGemini"] = ajustes_.modeloGemini;
    j["modeloOllama"] = ajustes_.modeloOllama; j["trato"] = ajustes_.trato; j["ciudad"] = ajustes_.ciudad; j["tz"] = tz_;
    j["claves"]["claude"] = !cfg_.claveClaude.empty();
    j["claves"]["gemini"] = !cfg_.claveGemini.empty();
    return j;
}

Json Servidor::tareasJson() const {
    Json lista = Json::lista();
    for (const Tarea& t : asistente_->tareas()) {
        Json o = Json::objeto();
        o["id"] = t.id(); o["titulo"] = t.titulo();
        o["cuando"] = t.cuando() ? asistente_->describirCuando(t.cuando(), t.tieneHora()) : "";
        o["epoch"] = static_cast<long long>(t.cuando()); o["tieneHora"] = t.tieneHora();
        o["prioridad"] = static_cast<int>(t.prioridad()); o["completada"] = t.completada();
        o["estiloEvento"] = t.estiloEvento();
        lista.push(o);
    }
    Json j = Json::objeto();
    j["tareas"] = lista;
    return j;
}

Json Servidor::climaJson() {
    const std::time_t t = std::time(nullptr);
    if (!climaCache_.esNulo() && climaCiudad_ == ajustes_.ciudad && t - climaHora_ < 600) return climaCache_;
    const habilidades::ConsejoClima c = habilidades::consejoClimaLocal(contextoHabilidades());
    Json j = Json::objeto();
    j["disponible"] = c.disponible;
    j["ciudad"] = c.ciudad;
    j["probabilidadLluvia"] = c.probabilidadLluvia;
    j["temperaturaMaxima"] = c.temperaturaMaxima;
    j["paraguas"] = c.paraguas;
    j["abrigo"] = c.abrigo;
    if (c.disponible) { climaCache_ = j; climaHora_ = t; climaCiudad_ = ajustes_.ciudad; }  // un fallo no se guarda: se reintenta
    return j;
}

Json Servidor::notasJson() const {
    Json lista = Json::lista();
    for (const Nota& n : asistente_->notas()) {
        Json o = Json::objeto();
        o["id"] = n.id(); o["titulo"] = n.titulo(); o["contenido"] = n.contenido(); o["categoria"] = n.categoria();
        lista.push(o);
    }
    Json j = Json::objeto();
    j["notas"] = lista;
    return j;
}

std::string Servidor::contextoTareas() const {
    std::string lista;
    int n = 0;
    for (const Tarea& t : asistente_->tareas()) {
        if (t.completada() || n >= 15) continue;
        lista += (n++ ? "; " : "") + t.titulo() + (t.cuando() ? " (" + asistente_->describirCuando(t.cuando(), t.tieneHora()) + ")" : "");
    }
    return lista.empty() ? "ninguna" : lista;
}

std::string Servidor::contextoPreferencias() const {
    std::string preferencias;
    size_t restantes = 1000;
    const auto notas = asistente_->notas();
    for (auto it = notas.rbegin(); it != notas.rend(); ++it) {
        const Nota& n = *it;
        if (n.categoria() != "Preferencias" || restantes == 0) continue;
        const std::string nota = recortarUtf8(n.contenido(), restantes);
        if (nota.empty()) continue;
        preferencias += (preferencias.empty() ? "" : "; ") + nota;
        restantes -= nota.size();
    }
    return preferencias.empty() ? "ninguna registrada" : preferencias;
}

std::string Servidor::contextoConversacionLocal() const {
    if (memoriaLocal_.empty()) return "";
    if (memoriaLocal_.back().second.find("le recomiendo") != std::string::npos) return "";
    const std::string anterior = memoriaLocal_.back().first;
    const std::string p = norm(anterior);
    if (contieneUna(p, {"anota", "agendar", "agenda", "recomendar", "recomiendame", "recomendame",
                        "recomienda", "recomiendas", "recomendacion", "aconsejame", "aconseja", "sugiere"}))
        return "";
    if (!contieneUna(p, {"voy a", "vamos a", "ire a", "saldre", "salir", "con mis amigos", "con mi pareja",
                        "reunion", "entrevista", "trabajo", "cena", "boda", "fiesta", "bar", "restaurante",
                        "terraza", "parque", "lugar", "plan"}))
        return "";
    return anterior;
}

std::optional<std::string> Servidor::recomendarLocal(const std::string& texto, const std::string& contextoPrevio) {
    const bool continuacion = !recomendacionPendiente_.empty() || !contextoPrevio.empty();
    const std::string entrada = norm(texto);
    const bool pideComparacion = contieneUna(entrada, {"compara", "comparar", "comparacion"}) &&
                                separarOpciones(entrada).has_value();
    const bool pideContexto = contieneUna(entrada, {"recomienda", "recomiendas", "recomendar", "recomendacion",
        "aconseja", "sugiere", "que me pongo", "que plan", "que deberia", "que hago", "conviene",
        "que compro", "que regalo", "ideas para", "quiero", "quisiera", "me gustaria", "me provoca",
        "pasear", "caminar", "comer", "almorzar", "cenar", "conversar", "charlar", "salir", "vestido", "vestidos",
        "beber", "tomar algo", "hacer algo", "actividad"});
    const std::string contexto = contextoPrevio.empty() && (continuacion || pideContexto)
                                     ? contextoConversacionLocal() : contextoPrevio;
    const std::string analisis = texto + (contexto.empty() ? "" : " " + contexto);
    const std::string q = norm(analisis);
    const bool pideRecomendacion = contieneUna(q, {"recomienda", "recomiendas", "recomendar", "recomendarme", "recomiendame",
                         "recomendame", "recomendacion", "aconseja", "aconsejas", "aconsejame", "sugiere", "sugiereme",
                         "sugerencia", "que me pongo", "que ropa uso", "que ropa me pongo", "que deberia elegir",
                         "que deberia vestir", "que deberia hacer", "que hago", "que priorizo", "que le regalo",
                         "que regalo", "deberia", "conviene", "vale la pena", "mejor opcion", "que es mejor",
                         "cual es mejor", "cual me conviene", "que compro", "que deberia comprar", "debo elegir",
                         "me aconsejas", "que plan", "ideas para", "que puedo hacer", "que vestido"});
    const bool quiereActividad = contieneUna(q, {"quiero", "quisiera", "me gustaria", "me provoca", "se me antoja"});
    const bool actividad = contieneUna(q, {"pasear", "paseo", "caminar", "comer", "almorzar", "cenar",
                                           "tomar algo", "beber algo", "beber", "conversar", "charlar",
                                           "hablar", "salir", "hacer algo", "actividad"});
    const bool consultaActividadesHoy = contieneUna(q, {"actividades", "actividad"}) &&
                                        contieneUna(q, {"hoy", "hacer", "puedo"});
    if (!pideRecomendacion && !pideComparacion && !consultaActividadesHoy &&
        !(quiereActividad && actividad) && !continuacion)
        return std::nullopt;
    if (continuacion || pideComparacion) {
        if (auto comparacion = compararOpcionesLocal(texto, contextoPrevio, q)) {
            if (comparacion->rfind("De las dos,", 0) != 0) recomendacionPendiente_ = texto;
            else recomendacionPendiente_.clear();
            return comparacion;
        }
    }
    recomendacionPendiente_.clear();

    const bool ropa = contieneUna(q, {"ponerme", "vestir", "ropa", "outfit", "vestido", "vestidos",
                                      "que me pongo", "que vestido", "que ropa uso", "que ropa me pongo"});
    const bool vestidoSolicitado = contieneUna(q, {"vestido", "vestidos"});
    const bool contextoInformal = contieneUna(q, {"informal", "casual", "familia", "familiar", "amigos", "amigas",
                                                  "pareja", "fiesta"});
    bool formal = contieneUna(q, {"formal", "entrevista", "trabajo", "oficina", "cliente", "presentacion",
                                  "asunto laboral", "evento formal", "boda"}) ||
                  (contieneUna(q, {"reunion"}) && !contextoInformal);
    for (const Tarea& t : asistente_->tareas()) {
        if (t.estiloEvento().empty() || !contieneUna(q, {norm(t.titulo())})) continue;
        formal = t.estiloEvento() == "formal";
        break;
    }
    const bool casual = contieneUna(q, {"amigos", "amigas", "salir", "informal", "casual", "bar", "terraza",
                                        "parque", "paseo", "fiesta"});
    const bool planConcreto = contieneUna(q, {"bar", "terraza", "parque", "paseo", "fiesta", "restaurante",
                                              "cine", "playa", "casa", "cena"});

    auto preferencia = [&](const std::vector<std::pair<std::string, std::string>>& opciones, const std::string& tipo) {
        const auto notas = asistente_->notas();
        for (auto it = notas.rbegin(); it != notas.rend(); ++it) {
            const Nota& n = *it;
            if (n.categoria() != "Preferencias") continue;
            const std::string p = norm(n.contenido());
            for (const auto& [clave, valor] : opciones)
                if (contieneUna(p, {clave})) return valor;
        }
        const std::vector<std::string> marcadores = tipo == "comida"
            ? std::vector<std::string>{"comida favorita es ", "comida favorita son ", "prefiero comer "}
            : std::vector<std::string>{"bebida favorita es ", "bebida favorita son ", "prefiero tomar ",
                                       "me gusta tomar ", "me encanta tomar "};
        for (auto it = notas.rbegin(); it != notas.rend(); ++it) {
            const Nota& n = *it;
            if (n.categoria() != "Preferencias") continue;
            const std::string p = norm(n.contenido());
            for (const auto& marcador : marcadores) {
                const size_t pos = p.find(marcador);
                if (pos == std::string::npos) continue;
                std::string valor = p.substr(pos + marcador.size());
                const size_t conjuncion = valor.find(" y ");
                if (conjuncion != std::string::npos) valor.resize(conjuncion);
                for (const auto& articulo : {"el ", "la ", "los ", "las ", "un ", "una "})
                    if (valor.rfind(articulo, 0) == 0) { valor.erase(0, std::char_traits<char>::length(articulo)); break; }
                if (!valor.empty()) return valor;
            }
        }
        return std::string{};
    };
    auto climaPlan = [&](bool alAireLibre) {
        std::string consejo;
        if (ajustes_.ciudad.empty()) return std::string(" No tengo una ciudad configurada para consultar el clima.");
        try {
            const auto pronostico = habilidades::pronosticoLocal(contextoHabilidades());
            if (!pronostico) return std::string(" No pude obtener el pronóstico para su ciudad.");
            if (alAireLibre && pronostico->probabilidadLluvia >= 40)
                consejo += " Hay " + std::to_string(pronostico->probabilidadLluvia) +
                           "% de lluvia; lleve paraguas y considere un plan bajo techo.";
            else if (pronostico->probabilidadLluvia >= 30)
                consejo += " Hay " + std::to_string(pronostico->probabilidadLluvia) + "% de lluvia; lleve paraguas por precaución.";
            else if (alAireLibre)
                consejo += " La probabilidad de lluvia es baja (" + std::to_string(pronostico->probabilidadLluvia) +
                           "%); no parece necesario el paraguas.";
            if (pronostico->temperaturaMaxima <= 18)
                consejo += " La máxima será de " + std::to_string(static_cast<int>(std::lround(pronostico->temperaturaMaxima))) +
                           "°C; lleve un abrigo.";
            else if (pronostico->temperaturaMaxima >= 24)
                consejo += " No parece necesitar abrigo.";
            return consejo;
        } catch (const std::exception&) {
            return std::string(" No pude verificar el clima; revise su conexión a internet.");
        }
    };

    const bool paseo = contieneUna(q, {"pasear", "paseo", "caminar", "aire libre", "parque", "playa"});
    const bool beber = contieneUna(q, {"beber", "bebida", "tomar algo", "tomarme algo", "tomar un cafe",
                                       "tomar una copa", "salir a tomar"});
    const bool conversar = contieneUna(q, {"conversar", "charlar", "hablar", "tomar algo", "beber"}) || beber;
    const bool comer = contieneUna(q, {"comer", "comida", "almorzar", "cenar", "restaurante"});
    if (paseo || conversar || comer) {
        const std::string comida = preferencia({{"pizza", "pizza"}, {"pasta", "pasta"},
            {"sushi", "sushi"}, {"arepa", "arepas"}, {"taco", "comida mexicana"},
            {"hamburguesa", "hamburguesas"}, {"comida italiana", "comida italiana"},
            {"comida mexicana", "comida mexicana"}, {"comida japonesa", "comida japonesa"}}, "comida");
        const std::string bebida = preferencia({{"cafe", "café"}, {"te", "té"}, {"jugo", "jugo"},
            {"chocolate", "chocolate caliente"}, {"limonada", "limonada"}, {"cerveza", "cerveza"},
            {"vino", "vino"}, {"mate", "mate"}}, "bebida");
        const auto tareas = asistente_->tareas();
        const Tarea* proxima = nullptr;
        for (const Tarea& t : tareas)
            if (!t.completada() && t.cuando() && (!proxima || t.cuando() < proxima->cuando())) proxima = &t;
        if (proxima && mismoDia(proxima->cuando(), ahora()))
            return "Tiene «" + proxima->titulo() + "» en su agenda de hoy; le sugiero dejar el plan para después de ese compromiso.";

        if (paseo) {
            std::string respuesta = "Para pasear, le recomiendo un parque o una ruta peatonal.";
            return respuesta + climaPlan(true);
        }
        if (conversar) {
            std::string respuesta = beber ? "Para salir a tomar algo, le recomiendo un café tranquilo"
                                          : "Para conversar, le recomiendo un café tranquilo";
            if (!bebida.empty()) respuesta += " donde pueda pedir " + bebida;
            respuesta += ".";
            return respuesta + climaPlan(false);
        }
        std::string respuesta = "Para comer, le recomiendo un restaurante";
        if (!comida.empty()) respuesta += " de " + comida;
        respuesta += ".";
        return respuesta + climaPlan(false);
    }
    const bool quiereActividadHoy = contieneUna(q, {"hacer algo", "alguna actividad", "actividad hoy",
                                                      "plan para hoy", "que hago hoy", "que hacer hoy",
                                                      "que puedo hacer hoy"});
    if (quiereActividadHoy) {
        const auto favoritas = actividadesPreferidas(asistente_->notas());
        const std::string sugerencia = favoritas.empty() ? "salir a caminar un rato por un parque"
                                                         : minusculaInicial(favoritas.front());
        std::string compromiso;
        for (const Tarea& t : asistente_->tareas()) {
            if (!t.completada() && t.cuando() && mismoDia(t.cuando(), ahora())) {
                compromiso = t.titulo();
                break;
            }
        }
        std::string respuesta = "Para hoy, le recomiendo " + sugerencia +
                                (favoritas.empty() ? "." : ", una actividad que ya disfruta.");
        if (!compromiso.empty()) respuesta += " Puede hacerlo después de su compromiso «" + compromiso + "».";
        return respuesta + climaPlan(favoritas.empty());
    }
    if (ropa) {
        std::string color;
        bool comodo = false;
        const auto notas = asistente_->notas();
        for (auto it = notas.rbegin(); it != notas.rend(); ++it) {
            const Nota& n = *it;
            if (n.categoria() != "Preferencias") continue;
            const std::string p = norm(n.contenido());
            if (color.empty()) {
                for (const auto& c : std::vector<std::string>{"azul", "negro", "blanco", "verde", "rojo", "gris", "beige", "morado"})
                    if (contieneUna(p, {c})) { color = c; break; }
            }
            comodo = comodo || contieneUna(p, {"comodo", "comoda", "comodos", "comodas", "comodidad", "confortable"});
        }
        const std::string colorPrenda = color == "rojo" ? "roja" : color == "negro" ? "negra" :
                                        color == "blanco" ? "blanca" : color == "morado" ? "morada" : color;
        std::string ocasion;
        for (const auto& e : std::vector<std::pair<std::string, std::string>>{
                 {"entrevista", "una entrevista"}, {"reunion", "una reunión"}, {"trabajo", "el trabajo"},
                 {"oficina", "la oficina"}, {"cliente", "una reunión de trabajo"}, {"presentacion", "una presentación"},
                 {"boda", "una boda"}, {"cena", "una cena"}, {"fiesta", "una fiesta"}, {"clase", "una clase"},
                 {"bar", "un plan informal"}, {"terraza", "un plan informal"}, {"parque", "un paseo"},
                 {"amigos", "una salida con amigos"}, {"amigas", "una salida con amigas"}}) {
            if (contieneUna(q, {e.first})) { ocasion = e.second; break; }
        }
        // Con prendas guardadas, la recomendación sale del closet del usuario; el texto genérico queda de respaldo.
        std::string sufijoCloset;
        if (!asistente_->prendas().empty()) {
            std::string compromisoHoy;
            bool estiloDeAgenda = false;
            if (!formal && !casual && !contextoInformal) {  // sin pista en la frase: manda el primer compromiso de hoy con estilo
                std::optional<Tarea> elegida;  // copia: tareas() devuelve un vector temporal
                for (const Tarea& t : asistente_->tareas()) {
                    if (t.completada() || !t.cuando() || !mismoDia(t.cuando(), ahora()) || t.estiloEvento().empty()) continue;
                    if (!elegida || t.cuando() < elegida->cuando()) elegida = t;
                }
                if (elegida) {
                    estiloDeAgenda = true;
                    formal = elegida->estiloEvento() == "formal";
                    compromisoHoy = elegida->titulo();
                }
            }
            if (formal || estiloDeAgenda || (casual && planConcreto && !ocasion.empty()) ||
                (vestidoSolicitado && (formal || casual))) {
                const std::string estilo = formal ? "formal" : "informal";
                bool necesitaAbrigo = false;
                std::string clima;
                if (!ajustes_.ciudad.empty()) {
                    const habilidades::ConsejoClima c = habilidades::consejoClimaLocal(contextoHabilidades());
                    if (c.disponible) {
                        necesitaAbrigo = c.abrigo || c.paraguas;
                        if (c.paraguas) clima += " Hay " + std::to_string(c.probabilidadLluvia) + "% de lluvia; lleve paraguas.";
                        if (c.abrigo) clima += " La máxima será de " + std::to_string(static_cast<int>(std::lround(c.temperaturaMaxima))) + "°C.";
                    }
                }
                const Outfit o = asistente_->outfitPara(estilo, color, necesitaAbrigo, vestidoSolicitado);
                if (!o.vacio()) {
                    outfitJson_ = outfitJson(o);
                    std::string respuesta = "Para " + (!compromisoHoy.empty() ? "su compromiso «" + compromisoHoy + "»"
                                                       : ocasion.empty() ? std::string("esa ocasión") : ocasion) +
                                            ", con las prendas de su closet le recomiendo " + describirOutfit(o);
                    if (!color.empty() && o.superior && o.superior->color() == color) respuesta += ", siguiendo sus preferencias de color";
                    respuesta += ".";
                    if (!o.faltantes.empty()) {
                        respuesta += " Le falta: ";
                        for (size_t i = 0; i < o.faltantes.size(); ++i)
                            respuesta += (i == 0 ? "" : i + 1 == o.faltantes.size() ? " y " : ", ") + o.faltantes[i];
                        respuesta += ".";
                    }
                    return respuesta + clima;
                }
                sufijoCloset = " Su closet no tiene prendas " + estilo + "es todavía; guárdelas y le recomendaré con las suyas.";
            }
        }
        if (formal) {
            std::string prenda = "una camisa";
            if (!color.empty()) prenda += " " + colorPrenda;
            std::string respuesta = "Para " + (ocasion.empty() ? std::string("esa ocasión") : ocasion) +
                                    ", le recomiendo " + prenda;
            if (comodo) respuesta += " y zapatos cómodos";
            else respuesta += " y calzado formal";
            if (!color.empty() || comodo) respuesta += ", siguiendo sus preferencias";
            return respuesta + ". Mantendría el conjunto sobrio." + sufijoCloset;
        }
        if (casual && planConcreto && !ocasion.empty()) {
            std::string prenda = color.empty() ? "una camiseta sencilla" : "una camiseta " + colorPrenda;
            std::string respuesta = "Para " + ocasion + ", le recomiendo " + prenda;
            if (comodo) respuesta += " y calzado cómodo";
            return respuesta + (color.empty() && !comodo ? "." : ", siguiendo sus preferencias.") + sufijoCloset;
        }
        if (vestidoSolicitado && !formal && !casual) {
            recomendacionPendiente_ = texto;
            return "¿Prefiere un vestido formal o informal? Así elijo uno adecuado de su closet.";
        }
        if (casual || ocasion.empty()) {
            recomendacionPendiente_ = texto;
            return "¿Qué plan tienen y a qué lugar irán? Así le sugiero algo acorde, sin asumir sus gustos.";
        }
        recomendacionPendiente_ = texto;
        return "¿Qué ocasión tiene y qué estilo o prenda prefiere? Con eso puedo afinar la recomendación.";
    }

    if (consultaActividadesHoy) {
        const auto favoritas = actividadesPreferidas(asistente_->notas());
        if (!favoritas.empty()) {
            std::string respuesta = "Hoy podría ";
            for (size_t i = 0; i < favoritas.size(); ++i)
                respuesta += (i ? (i + 1 == favoritas.size() ? " o " : ", ") : "") + minusculaInicial(favoritas[i]);
            return respuesta + ", según las actividades que ya disfruta.";
        }
        return "Hoy le propongo una actividad sencilla: salir a caminar, conversar con alguien de confianza, leer o preparar algo que disfrute.";
    }

    const bool preguntaDeAgenda = contieneUna(q, {"priorizo", "mi dia", "hoy", "agenda", "tareas", "pendientes"}) ||
                                  (contieneUna(q, {"hacer"}) &&
                                   !contieneUna(q, {"amigos", "amigas", "pareja", "familia", "mama", "madre", "papa", "padre"}));
    if (preguntaDeAgenda) {
        const auto tareas = asistente_->tareas();
        std::vector<Tarea> pendientes;
        for (const Tarea& t : tareas) if (!t.completada()) pendientes.push_back(t);
        if (pendientes.empty()) {
            const auto favoritas = actividadesPreferidas(asistente_->notas());
            if (favoritas.empty()) return "No tiene tareas pendientes. ¿Qué decisión o tema quiere valorar?";
            std::string respuesta = "No tiene tareas pendientes. Puede dedicar el rato a ";
            for (size_t i = 0; i < favoritas.size(); ++i)
                respuesta += (i ? (i + 1 == favoritas.size() ? " o " : ", ") : "") + minusculaInicial(favoritas[i]);
            return respuesta + ". ¿Cuál le apetece más?";
        }

        const std::tm hoy = tmLocal(ahora());
        auto fase = [&](const Tarea& t) {
            if (!t.cuando()) return 3;
            const std::tm fecha = tmLocal(t.cuando());
            if (fecha.tm_year < hoy.tm_year || (fecha.tm_year == hoy.tm_year && fecha.tm_yday < hoy.tm_yday)) return 0;
            if (fecha.tm_year == hoy.tm_year && fecha.tm_yday == hoy.tm_yday) return 1;
            return 2;
        };
        auto antes = [&](const Tarea& a, const Tarea& b) {
            const int faseA = fase(a), faseB = fase(b);
            if (faseA != faseB) return faseA < faseB;
            if (faseA == 2 && a.cuando() != b.cuando()) return a.cuando() < b.cuando();
            if (a.prioridad() != b.prioridad()) return static_cast<int>(a.prioridad()) > static_cast<int>(b.prioridad());
            return a.cuando() < b.cuando();
        };
        const Tarea& siguiente = *std::min_element(pendientes.begin(), pendientes.end(),
                                                    [&](const Tarea& a, const Tarea& b) { return antes(a, b); });
        std::string motivo = fase(siguiente) == 0 ? "está vencida" : fase(siguiente) == 1 ? "es para hoy"
                                 : fase(siguiente) == 2 ? "es su próximo compromiso" : "es la pendiente de mayor prioridad";
        if (siguiente.prioridad() == Prioridad::Alta) motivo += " y es prioritaria";
        std::string respuesta = "Le recomiendo empezar por «" + siguiente.titulo() + "»: " + motivo + ".";
        const auto favoritas = actividadesPreferidas(asistente_->notas());
        if (!favoritas.empty()) respuesta += " Después, podría " + minusculaInicial(favoritas.front()) + ".";
        return respuesta;
    }

    if (contieneUna(q, {"regalo", "regalar"})) {
        std::string persona;
        for (const auto& relacion : std::vector<std::pair<std::string, std::string>>{
                 {"mejor amigo", "mejor amigo"}, {"mejor amiga", "mejor amiga"},
                 {"mama", "mamá"}, {"madre", "madre"}, {"papa", "papá"}, {"padre", "padre"},
                 {"hermana", "hermana"}, {"hermano", "hermano"}, {"abuelo", "abuelo"},
                 {"abuela", "abuela"}, {"primo", "primo"}, {"prima", "prima"},
                 {"pareja", "pareja"}, {"amigo", "amigo"}, {"amiga", "amiga"}}) {
            if (!contieneUna(q, {relacion.first})) continue;
            for (const Nota& n : asistente_->notas())
                if (n.categoria() == "Contexto personal" &&
                    (n.titulo() == "Persona: " + relacion.second ||
                     n.titulo().rfind("Persona: " + relacion.second + ": ", 0) == 0)) {
                    const std::string contenido = n.contenido();
                    const size_t marca = contenido.find(" se llama ");
                    if (marca != std::string::npos) {
                        if (!persona.empty()) persona += ", ";
                        persona += contenido.substr(marca + 10);
                    }
                }
            if (!persona.empty()) break;
        }
        if (contieneUna(q, {"libro", "libros", "leer", "lectura"}))
            return "Si disfruta la lectura, le recomiendo un libro de un tema o autor que ya le interese; así el regalo será personal sin adivinar sus gustos.";
        if (contieneUna(q, {"cocina", "cocinar", "receta", "recetas"}))
            return "Si disfruta cocinar, le recomiendo un libro de recetas o un utensilio de buena calidad relacionado con lo que más prepara.";
        recomendacionPendiente_ = texto;
        return persona.empty() ? "¿Para quién es el regalo y qué le gusta? Con esos dos datos puedo proponer algo más acertado."
                               : "¿Qué le gusta a " + persona + " y cuál es la ocasión? No asumiré sus gustos.";
    }

    if (contieneUna(q, {"amigos", "amigas", "pareja", "familia"})) {
        if (contieneUna(q, {"comer", "comida", "restaurante"}))
            return "Les recomiendo un lugar tranquilo donde puedan conversar mientras comen.";
        if (contieneUna(q, {"aire libre", "parque", "paseo", "playa"}))
            return "Les recomiendo un paseo o actividad al aire libre; dígame la zona si quiere una idea más concreta." +
                   climaPlan(true);
        recomendacionPendiente_ = texto;
        return "¿Qué tipo de plan prefieren: comer, conversar o salir al aire libre? Si me dice dónde, adapto la idea.";
    }

    if (continuacion) {
        const std::string actual = norm(texto);
        const std::vector<std::pair<std::string, std::string>> criterios = {
            {"presupuesto", "el presupuesto"}, {"precio", "el precio"}, {"economico", "el precio"},
            {"bateria", "la autonomía"}, {"duracion", "la duración"}, {"rendimiento", "el rendimiento"},
            {"rapidez", "la rapidez"}, {"comodidad", "la comodidad"}, {"seguridad", "la seguridad"},
            {"calidad", "la calidad"}, {"tiempo", "el tiempo"}, {"estabilidad", "la estabilidad"},
            {"confiabilidad", "la confiabilidad"}, {"confiable", "la confiabilidad"},
            {"peso", "el peso"}, {"tamano", "el tamaño"}, {"espacio", "el espacio"},
            {"memoria", "la memoria"}, {"alcance", "el alcance"}, {"distancia", "la distancia"},
            {"facilidad", "la facilidad de uso"}, {"durable", "la durabilidad"}, {"durabilidad", "la durabilidad"}};
        for (const auto& criterio : criterios) {
            if (!contieneUna(q, {criterio.first})) continue;
            recomendacionPendiente_ = texto;
            return "Entiendo: prioriza " + criterio.second + ". Describa las dos alternativas como «A … y B …» o «A frente a B», y las compararé con ese criterio.";
        }
        const std::string criterioPersonalizado = criterioLibre(contextoPrevio.empty() ? q : contextoPrevio);
        if (!criterioPersonalizado.empty()) {
            recomendacionPendiente_ = texto;
            return "Entiendo que prioriza " + criterioPersonalizado +
                   ". Describa las dos alternativas como «A … y B …» o «A frente a B», y las compararé con ese criterio.";
        }
        recomendacionPendiente_ = texto;
        if (contieneUna(actual, {"opcion", "opciones", "oferta", "ofertas", "alternativa", "alternativas"}))
            return "Entiendo las alternativas. ¿Qué criterio pesa más para usted: precio, tiempo, comodidad, calidad u otro?";
        return "Entiendo el contexto. ¿Qué criterio pesa más para usted: precio, tiempo, comodidad, calidad u otro?";
    }
    recomendacionPendiente_ = texto;
    return "¿Qué opciones considera y qué pesa más para usted: precio, tiempo, comodidad o calidad?";
}

std::string Servidor::generarIcs() const {
    std::string s = "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//Jarvis//ES\r\nCALSCALE:GREGORIAN\r\n";
    const std::string sello = formatoUtc(std::time(nullptr));
    for (const Tarea& t : asistente_->tareas()) {
        if (t.completada() || !t.cuando()) continue;
        s += "BEGIN:VEVENT\r\nUID:jarvis-" + std::to_string(t.id()) + "@jarvis.local\r\nDTSTAMP:" + sello + "\r\n";
        if (t.tieneHora()) {
            s += "DTSTART:" + formatoUtc(t.cuando()) + "\r\nDTEND:" + formatoUtc(t.cuando() + 3600) + "\r\n";
        } else {
            auto f = habilidades::fechaEn(t.cuando(), tz_);
            s += "DTSTART;VALUE=DATE:" + formatoDia(f.anio, f.mes, f.dia) + "\r\nDTEND;VALUE=DATE:" + formatoDia(f.anio, f.mes, f.dia, 1) + "\r\n";
        }
        s += "SUMMARY:" + escaparIcs(t.titulo()) + "\r\n";
        if (!t.estiloEvento().empty()) s += "CATEGORIES:" + t.estiloEvento() + "\r\n";
        s += "BEGIN:VALARM\r\nACTION:DISPLAY\r\nTRIGGER:-PT10M\r\nDESCRIPTION:" +
             escaparIcs(t.titulo()) + "\r\nEND:VALARM\r\nEND:VEVENT\r\n";
    }
    return s + "END:VCALENDAR\r\n";
}

// ───────────────────────── Enrutado de mensajes ─────────────────────────

Json Servidor::responder(const std::string& entrada) {
    const std::string texto = recortarUtf8(recortar(entrada), 2000);
    Json out = Json::objeto();
    auto fin = [&](const std::string& respuesta, const char* origen) {
        out["respuesta"] = respuesta;
        out["origen"] = origen;
        if (!outfitJson_.esNulo()) { out["outfit"] = outfitJson_; outfitJson_ = Json(); }  // la interfaz lo dibuja como tarjeta
        memoriaLocal_.push_back({texto, respuesta});
        if (memoriaLocal_.size() > 6) memoriaLocal_.erase(memoriaLocal_.begin());
        return out;
    };
    if (texto.empty()) return fin("", "local");

    std::unique_lock<std::mutex> lk(m_);
    if (asistente_->esperandoRespuesta())  // confirmaciones y «¿formal o informal?»: la respuesta es para el núcleo
        return fin(procesarNucleo(texto), "local");

    const std::string fraseSinInvocacion = quitarInvocacion(texto);
    const bool llamadaDirecta = fraseSinInvocacion != texto;
    if (consultaPreferencias(fraseSinInvocacion) && !declaraPreferencia(fraseSinInvocacion)) {
        recomendacionPendiente_.clear();
        esperandoEleccionAnimo_ = false;
        esperandoHoraAnimo_ = false;
        opcionesAnimo_.clear();
        actividadAnimoElegida_.clear();
        return fin(describirPreferencias(asistente_->notas(), tipoConsultaPreferencias(fraseSinInvocacion)), "local");
    }

    if (auto nuevo = nombreDeclarado(texto)) {
        cambiarTrato(*nuevo);
        guardarAjustes();
        return fin("Entendido. A partir de ahora me dirigiré a usted como " + *nuevo + ".", "local");
    }

    if (auto respuesta = responderConsultaPersona(texto, asistente_->notas()))
        return fin(*respuesta, "local");

    const bool guardoPreferencia = declaraPreferencia(fraseSinInvocacion);
    std::string confirmacionPreferencia;
    if (guardoPreferencia) {
        const std::string normalizado = norm(fraseSinInvocacion);
        const bool yaEsNota = normalizado.rfind("anota que ", 0) == 0 ||
                              normalizado.rfind("apunta que ", 0) == 0 ||
                              normalizado.rfind("guarda que ", 0) == 0 ||
                              normalizado.rfind("recuerda que ", 0) == 0;
        confirmacionPreferencia =
            asistente_->procesar(yaEsNota ? fraseSinInvocacion : "Anota que " + fraseSinInvocacion);
    }
    if (guardoPreferencia && llamadaDirecta) {
        recomendacionPendiente_.clear();
        esperandoEleccionAnimo_ = false;
        esperandoHoraAnimo_ = false;
        opcionesAnimo_.clear();
        actividadAnimoElegida_.clear();
        return fin(confirmacionPreferencia, "local");
    }
    if (guardoPreferencia && !esperandoEleccionAnimo_ && !esperandoHoraAnimo_ &&
        recomendacionPendiente_.empty())
        return fin(confirmacionPreferencia, "local");

    if (auto persona = asistente_->recordarPersona(texto)) return fin(*persona, "local");
    const bool nuevaRecomendacion = contieneUna(norm(texto), {"recomienda", "recomiendas", "recomiendame",
                                                              "recomendame", "recomendacion", "aconseja",
                                                              "aconsejame", "sugiere", "sugiereme", "que me pongo",
                                                              "que plan", "ideas para"});
    const bool entiende = asistente_->entiende(texto);
    const std::string normalizado = norm(texto);
    const bool cierreRecomendacion = normalizado == "gracias" || normalizado == "muchas gracias" ||
                                     normalizado == "perfecto" || normalizado == "listo" ||
                                     normalizado == "eso es todo" || normalizado == "con eso basta" ||
                                     normalizado == "me sirve";
    auto empiezaCon = [&](const std::vector<std::string>& comandos) {
        for (const std::string& comando : comandos)
            if (normalizado == comando || normalizado.rfind(comando + " ", 0) == 0) return true;
        return false;
    };
    const bool ordenNueva = entiende && empiezaCon({
        "agendar", "agenda", "anota", "anotar", "apunta", "apuntar", "recuerda", "recuerdame",
        "completa", "completala", "elimina", "eliminala", "borra", "borrala", "reprograma",
        "pospone", "deshaz", "cancela la tarea", "marca la tarea", "mueve la tarea",
        "limpia mi agenda", "quiero mi dia libre", "mis tareas", "mis pendientes", "mis notas",
        "ayuda", "que hora es", "que fecha es", "resumen", "como va mi dia",
        "guarda", "agrega", "agregame", "registra", "vacia", "mi closet", "mi armario"});
    if (ordenNueva) {
        esperandoEleccionAnimo_ = false;
        esperandoHoraAnimo_ = false;
        opcionesAnimo_.clear();
        actividadAnimoElegida_.clear();
    }
    if (!recomendacionPendiente_.empty() && (ordenNueva || nuevaRecomendacion || cierreRecomendacion))
        recomendacionPendiente_.clear();

    auto presentarOpcionesAnimo = [&]() {
        opcionesAnimo_ = actividadesPreferidas(asistente_->notas());
        if (opcionesAnimo_.empty())
            return std::string("Lamento que esté pasando un mal día. Aún no tengo guardada ninguna actividad que disfrute; dígame qué suele ayudarle y la recordaré para proponerle opciones.");
        std::string respuesta = "Lamento que esté pasando un mal día. Podría ";
        for (size_t i = 0; i < opcionesAnimo_.size(); ++i)
            respuesta += (i ? (i + 1 == opcionesAnimo_.size() ? " o " : ", ") : "") +
                         minusculaInicial(opcionesAnimo_[i]);
        respuesta += ". ¿Cuál le apetece hacer?";
        return respuesta;
    };

    if (esperandoEleccionAnimo_) {
        if (opcionesAnimo_.empty()) {
            if (guardoPreferencia) return fin(presentarOpcionesAnimo(), "local");
            return fin("Dígame una actividad que disfrute —por ejemplo, caminar, leer o escuchar música— y la guardaré para ofrecerle opciones que sí le gusten.", "local");
        }
        const std::string eleccion = norm(texto);
        size_t seleccion = opcionesAnimo_.size();
        for (const char* ordinal : {"primera", "primero", "1"})
            if (contieneUna(eleccion, {ordinal})) { seleccion = 0; break; }
        for (const char* ordinal : {"segunda", "segundo", "2"})
            if (contieneUna(eleccion, {ordinal})) { seleccion = opcionesAnimo_.size() > 1 ? 1 : opcionesAnimo_.size(); break; }
        for (const char* ordinal : {"tercera", "tercero", "3"})
            if (contieneUna(eleccion, {ordinal})) { seleccion = opcionesAnimo_.size() > 2 ? 2 : opcionesAnimo_.size(); break; }
        if (seleccion == opcionesAnimo_.size()) {
            for (size_t i = 0; i < opcionesAnimo_.size(); ++i) {
                for (const std::string& palabra : separar(norm(opcionesAnimo_[i]))) {
                    if (palabra.size() > 3 && contieneUna(eleccion, {palabra})) {
                        seleccion = i;
                        break;
                    }
                }
                if (seleccion != opcionesAnimo_.size()) break;
            }
        }
        if (seleccion == opcionesAnimo_.size()) {
            if (entiende && ordenNueva) {  // una orden explícita inicia otro hilo
                esperandoEleccionAnimo_ = false;
                opcionesAnimo_.clear();
            } else {
                return fin("Elija una de las actividades que le propuse, por su nombre o diciendo «la primera» o «la segunda».", "local");
            }
        } else {
            actividadAnimoElegida_ = opcionesAnimo_[seleccion];
            esperandoEleccionAnimo_ = false;
            esperandoHoraAnimo_ = true;
            return fin("Buena elección. ¿A qué hora le gustaría " + actividadAnimoElegida_ + "?", "local");
        }
    }

    if (esperandoHoraAnimo_) {
        const Entidades fechaHora = Nlu{}.fechaDe(texto, ahora());
        if (!fechaHora.tieneHora)
            return fin("Para agendarlo necesito la hora. ¿A qué hora le gustaría " + actividadAnimoElegida_ + "?", "local");
        const std::string titulo = actividadAnimoElegida_;
        esperandoHoraAnimo_ = false;
        actividadAnimoElegida_.clear();
        opcionesAnimo_.clear();
        return fin(asistente_->procesar("Agendar " + titulo + " " + texto), "local");
    }

    if (expresaMalDia(texto)) {
        esperandoEleccionAnimo_ = true;
        esperandoHoraAnimo_ = false;
        return fin(presentarOpcionesAnimo(), "local");
    }

    if (!recomendacionPendiente_.empty()) {
        const std::string pregunta = recomendacionPendiente_;
        if (auto recomendacion = recomendarLocal(texto, pregunta))
            return fin(*recomendacion, "local");
    }

    habilidades::Contexto& ctx = contextoHabilidades();
    if (auto h = habilidades::manejar(texto, ctx, entiende)) {  // cálculo, clima, Wikipedia… sin IA
        recomendacionPendiente_.clear();
        if (!h->ajusteCiudad.empty()) { ajustes_.ciudad = h->ajusteCiudad; guardarAjustes(); }
        fin(h->respuesta, "habilidad");
        out["habilidad"] = h->habilidad;
        if (!h->accion.esNulo()) out["accion"] = h->accion;
        return out;
    }

    if (auto recomendacion = recomendarLocal(texto)) return fin(*recomendacion, "local");

    bool investiga = false;
    {
        auto p = separar(norm(texto));
        size_t i = 0;
        while (i < p.size() && RELLENO.count(p[i])) ++i;
        investiga = i < p.size() && VERBOS_INVESTIGACION.count(p[i]);
    }
    if (investiga || !entiende) {
        const std::string trato = ajustes_.trato, proveedor = ajustes_.proveedor;
        if (proveedor == "local") {  // sin IA: «investiga X» / «busca X» se resuelve con Wikipedia
            if (auto w = habilidades::wikipedia(texto, ctx)) { fin(w->respuesta, "habilidad"); out["habilidad"] = w->habilidad; return out; }
            return fin("Me temo que no he comprendido la orden, " + trato + ". Con mis propios recursos puedo gestionar tareas y notas, "
                       "calcular, convertir unidades, decir la hora en el mundo, consultar el clima y Wikipedia, poner temporizadores y "
                       "charlar un poco. Diga «ayuda» para consultar mis funciones. Para razonar sobre temas abiertos, puede conectar un cerebro en Ajustes.", "local");
        }
        cerebros::Peticion pet{texto, trato, contextoTareas(), contextoPreferencias(), habilidades::ahoraTexto(ahora(), tz_), memoria_};
        const std::string nivel = ajustes_.nivel, modeloG = ajustes_.modeloGemini, modeloO = ajustes_.modeloOllama;
        const cerebros::Claves claves{cfg_.claveClaude, cfg_.claveGemini, cfg_.ollamaUrl};
        bool sinBusqueda = geminiSinBusqueda_;
        lk.unlock();  // la consulta a la nube puede tardar: no se bloquea al resto
        std::string respuesta, fallo;
        try {
            if (proveedor == "claude") respuesta = cerebros::consultarClaude(pet, nivel, claves, http_);
            else if (proveedor == "gemini") respuesta = cerebros::consultarGemini(pet, modeloG, claves, http_, sinBusqueda);
            else respuesta = cerebros::consultarOllama(pet, modeloO, claves, http_);
        } catch (const cerebros::ErrorNube& e) {
            fallo = e.what();
        }
        lk.lock();
        geminiSinBusqueda_ = sinBusqueda;
        if (!fallo.empty()) return fin("Me temo que no puedo completar la consulta, " + trato + ". " + fallo, "error");
        memoria_.push_back({texto, respuesta});
        if (memoria_.size() > 6) memoria_.erase(memoria_.begin());
        fin(respuesta, "nube");
        out["proveedor"] = proveedor;
        return out;
    }
    return fin(procesarNucleo(texto), "local");
}

std::string Servidor::procesarNucleo(const std::string& texto) {
    std::string respuesta = asistente_->procesar(texto);
    if (const auto& o = asistente_->ultimoOutfit()) outfitJson_ = outfitJson(*o);
    return respuesta;
}

// ───────────────────────── HTTP ─────────────────────────

bool Servidor::hostPermitido(const PeticionHttp& p) const {
    auto it = p.cabeceras.find("host");
    const std::string host = it == p.cabeceras.end() ? "" : it->second;
    std::string nombre = host;
    if (!host.empty() && host[0] == '[') nombre = host.substr(0, host.find(']') + 1);
    else nombre = host.substr(0, host.find(':'));
    if (nombre == "localhost" || nombre == "127.0.0.1" || nombre == "[::1]") return true;  // frena el «DNS rebinding»
    return std::find(cfg_.hostsPermitidos.begin(), cfg_.hostsPermitidos.end(), nombre) != cfg_.hostsPermitidos.end();
}

RespuestaServidor Servidor::manejar(const PeticionHttp& p) {
    if (!hostPermitido(p)) return error(403, "host no permitido");
    if (p.metodo == "GET") return get(p);
    if (p.metodo == "POST") {
        auto it = p.cabeceras.find("x-jarvis");
        if (it == p.cabeceras.end() || it->second != "1") return error(403, "falta la cabecera X-Jarvis");  // una web ajena no puede añadirla
        return post(p);
    }
    return error(404, "no existe");
}

RespuestaServidor Servidor::get(const PeticionHttp& p) {
    if (p.ruta == "/salud") return {200, "text/plain", "ok", {}};
    std::lock_guard<std::mutex> g(m_);
    if (p.ruta == "/api/ajustes") return respuestaJson(estadoAjustes());
    if (p.ruta == "/api/tareas") return respuestaJson(tareasJson());
    if (p.ruta == "/api/notas") return respuestaJson(notasJson());
    if (p.ruta == "/api/closet") return respuestaJson(closetJson(asistente_->prendas()));
    if (p.ruta == "/api/clima") return respuestaJson(climaJson());
    if (p.ruta == "/api/calendario.ics")
        return {200, "text/calendar; charset=utf-8", generarIcs(), {{"Content-Disposition", "attachment; filename=\"jarvis.ics\""}}};
    if (p.ruta.rfind("/api/", 0) == 0) return error(404, "no existe");
    return estatico(p.ruta);
}

RespuestaServidor Servidor::post(const PeticionHttp& p) {
    auto datos = Json::parse(p.cuerpo.empty() ? "{}" : p.cuerpo);
    if (!datos) return error(400, "JSON inválido");
    if (p.ruta == "/api/mensaje") return respuestaJson(responder(datos->at("texto").texto()));

    std::lock_guard<std::mutex> g(m_);
    if (p.ruta == "/api/ajustes") {
        const std::string tz = recortar(datos->at("tz").texto());
        if (!tz.empty() && tz != tz_ && habilidades::tzValida(tz)) { tz_ = tz; habilidades::fijarZona(tz_); }  // zona horaria del navegador
        const std::string tratoAntes = ajustes_.trato;
        ajustes_.actualizar(*datos);
        if (ajustes_.trato != tratoAntes) cambiarTrato(ajustes_.trato);
        guardarAjustes();
        return respuestaJson(estadoAjustes());
    }
    if (p.ruta == "/api/tarea/completar" || p.ruta == "/api/tarea/eliminar" || p.ruta == "/api/nota/eliminar") {
        const int id = static_cast<int>(idDe(datos->at("id")));
        bool ok = p.ruta == "/api/tarea/completar" ? asistente_->completarTarea(id)
                  : p.ruta == "/api/tarea/eliminar" ? asistente_->eliminarTarea(id) : asistente_->eliminarNota(id);
        Json j = Json::objeto();
        j["ok"] = ok;
        return respuestaJson(j);
    }
    if (p.ruta == "/api/closet/agregar") {  // formulario de la interfaz
        std::string motivo;
        auto prenda = asistente_->agregarPrenda(datos->at("nombre").texto(), datos->at("categoria").texto(),
                                                datos->at("color").texto(), datos->at("estilo").texto(), motivo);
        if (!prenda) return error(400, motivo);
        Json j = Json::objeto();
        j["ok"] = true;
        j["prenda"] = prendaJson(*prenda);
        return respuestaJson(j);
    }
    if (p.ruta == "/api/closet/eliminar") {
        Json j = Json::objeto();
        j["ok"] = asistente_->eliminarPrenda(static_cast<int>(idDe(datos->at("id"))));
        return respuestaJson(j);
    }
    if (p.ruta == "/api/outfit") {  // la tarjeta «Outfit sugerido»: estilo formal|informal, color y abrigo opcionales
        const std::string estilo = datos->at("estilo").texto();
        if (!estilo.empty() && !Prenda::estiloValido(estilo)) return error(400, "El estilo debe ser formal o informal.");
        const std::string tipo = datos->at("tipo").texto("separado");
        if (tipo != "separado" && tipo != "vestido") return error(400, "El tipo debe ser separado o vestido.");
        std::string color = datos->at("color").texto();
        if (color.empty()) color = asistente_->colorPreferido();
        Json j = outfitJson(asistente_->outfitPara(estilo, color, datos->at("abrigo").booleano(), tipo == "vestido"));
        j["colorPreferido"] = color;
        return respuestaJson(j);
    }
    return error(404, "no existe");
}

RespuestaServidor Servidor::estatico(const std::string& ruta) {
    if (ruta.find('\0') != std::string::npos) return error(404, "no existe");
    const std::string rel = ruta == "/" ? "index.html" : ruta.substr(1);
    std::error_code ec;
    const fs::path raiz = fs::weakly_canonical(cfg_.web, ec);
    const fs::path archivo = fs::weakly_canonical(raiz / rel, ec);
    const std::string r = raiz.string(), a = archivo.string();
    if (ec || a.compare(0, r.size() + 1, r + "/") != 0 || !fs::is_regular_file(archivo, ec)) return error(404, "no existe");  // nada fuera de web/
    std::ifstream in(archivo, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return {200, tipoDe(archivo), ss.str(), {}};
}
