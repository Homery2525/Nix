# Nix — Hito 6 de 6: Producto final: voz, holograma, Docker y documentación

Asistente personal en español escrito en **C++17**. Este paquete es un hito acumulativo: contiene todo lo de los hitos anteriores
más lo que se describe en [FASE_6.md](FASE_6.md). La lista que usa Nix para tareas, notas y closet está construida sobre la
biblioteca **DeSiGNAR** (`Designar::DLList`).

## Estructura
```
nix_fase6/
├── include/            ← todos los .hpp (núcleo y servidor)
├── src/                ← todos los .cpp
│   └── pruebas/        ← pruebas (también .cpp)
├── web/                ← interfaz gráfica (chat, voz, holograma, ajustes, temas y closet)
├── CMakeLists.txt      ← compilación (CMake ≥ 3.20, C++17)
├── Dockerfile · docker-compose.yml · .dockerignore · .env.example
├── probar.sh           ← atajo: configura, compila y ejecuta las pruebas
└── FASE_6.md           ← qué incluye este hito
```

## DeSiGNAR
[DeSiGNAR](https://r3mmurd.github.io/DeSiGNAR) es una biblioteca de estructuras de datos y algoritmos en C++17 (repositorio:
https://github.com/r3mmurd/DeSiGNAR). Nix la usa en un único punto, `include/Estructuras.hpp`: la clase `ListaEnlazada<T>` conserva
la interfaz de siempre (`push_back`, `insertarOrdenado`, `erase`, `comoVector`…) pero guarda sus elementos en una
`Designar::DLList<T>` (`#include <list.hpp>`). El resto del programa conserva su comportamiento.
Además, el repositorio mantiene tablas hash de encadenamiento separado de DeSiGNAR para indexar por id las tareas,
notas y prendas; las listas siguen siendo la fuente de verdad y conservan el orden para mostrar y persistir.
Así, las consultas y eliminaciones por id evitan recorrer toda la lista; las búsquedas por texto siguen recorriéndola.
`CMakeLists.txt` descarga DeSiGNAR de GitHub al configurar (necesita internet la primera vez).

## Requisitos
- **g++ ≥ 9** o Clang ≥ 14 (C++17), **CMake ≥ 3.20** y **git** (para descargar DeSiGNAR).
- **libcurl** con cabeceras (`sudo apt install libcurl4-openssl-dev` en Debian/Ubuntu).
- **Docker** con Compose v2 (solo si prefiere no instalar nada más).

## Compilar y probar con CMake
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure      # ejecuta todas las pruebas
./build/nix                                     # arranca en http://localhost:8080
```
`bash probar.sh` hace los tres primeros pasos. Si ya tiene DeSiGNAR en su equipo (o no hay internet), indíquelo:
`cmake -S . -B build -DNIX_DESIGNAR_DIR=/ruta/a/DeSiGNAR`. Ejecute `./build/nix` desde la carpeta del proyecto (así encuentra
`./web`) o defina `JARVIS_WEB` y `JARVIS_DATA`.

Pruebas incluidas (`src/pruebas/`): `tests_fase1`, `tests_fase2`, `tests`, `tests_closet`, `tests_servidor`.

## Compilar y ejecutar con Docker
```
cp .env.example .env          # opcional
docker compose up --build     # la primera vez compila, ejecuta todas las pruebas y arranca
```
Abra **http://localhost:8080**. Los datos viven en el volumen `nix_datos` (`/data`).
Solo imagen, sin Compose:
```
docker build -t nix .
docker run --rm -p 127.0.0.1:8080:8080 -v nix_datos:/data nix
```
El `Dockerfile` tiene dos etapas: la primera compila con CMake (descarga DeSiGNAR) y ejecuta `ctest`; **si una prueba falla, la
imagen no se construye**. La segunda contiene solo el programa y la carpeta `web/`, y corre como usuario sin privilegios.

Comandos útiles: `docker compose logs -f nix` · `docker compose down` · `docker compose cp nix:/data ./respaldo`.

## Variables de entorno
| Variable | Para qué sirve | Valor por defecto |
|---|---|---|
| `PORT` | Puerto del servidor | `8080` |
| `JARVIS_WEB` | Carpeta de la interfaz | `./web` |
| `JARVIS_DATA` | Carpeta de datos (`tareas.txt`, `notas.txt`, `closet.txt`, `ajustes.json`) | `./datos` |
| `JARVIS_TRATO` | Cómo le llama Nix | `señor` |
| `JARVIS_CIUDAD` | Ciudad para el clima | vacía |
| `TZ` | Zona horaria | `UTC` |

## Uso
Es el producto completo: la interfaz añade **voz** (Nix habla y escucha; atajo Ctrl+J) y el **holograma** de partículas, con
ocho temas de color. Todo lo demás (closet, outfit, clima, temporizadores y ajustes) viene de los hitos anteriores.
La guía de uso con Docker está en [GUIA_DOCKER.md](GUIA_DOCKER.md).
```
guarda mi camisa azul, es formal · mi closet · qué me pongo para una entrevista · quiero mi día libre (pide confirmación)
resuelve x^3 - 6x^2 + 11x - 6 = 0 · calcula 12 más 30 · pon un temporizador de 10 minutos
```

El closet conserva todas las categorías de fase 5, incluidos los vestidos:
```
guarda mi vestido negro, es formal · qué vestido me pongo para una entrevista
```

Las tareas agendadas con una hora («agendar reunión mañana a las cuatro») activan una alarma a esa hora: Nix avisa con sonido
y voz, y puede mostrar una notificación del navegador. Para las notificaciones emergentes, actívelas en **Ajustes → Alarmas
de tareas** y permita el acceso cuando el navegador lo solicite. Mantenga Nix abierto; si cierra la página, no se ejecutan
alarmas en segundo plano. Las tareas sin hora no generan alarma.

Para borrar los datos de Nix, diga o escriba únicamente **«autodestrucción»**. Luego ingrese la contraseña (por teclado o
voz); al validarse, la cuenta regresiva de 10 segundos comienza automáticamente, Nix la cuenta en voz alta y al llegar a
cero muestra la explosión y dice «Adiós, [nombre configurado]» (o «señor» si no hay nombre). Después queda una pantalla
negra con el botón **«Reiniciar todos los sistemas»**; al pulsarlo aparece una animación de carga y la interfaz vuelve a
mostrarse gradualmente, ya vacía. No hay forma de detener la
cuenta regresiva, que continúa aunque se cierre o recargue la página. Configure `CLAVE_AUTODESTRUCCION` en `src/main.cpp`
y vuelva a compilar. No guarde
claves reales en repositorios públicos ni las dicte donde otras personas puedan escucharlas.
