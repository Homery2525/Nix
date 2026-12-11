# Nix

Nix es un asistente personal en español que puedes usar desde el navegador, por escrito o con voz. También tiene un
holograma animado. Sus funciones están implementadas en C++17 y tus tareas, notas y prendas se guardan localmente. No
necesitas una cuenta ni claves de servicios externos para usar las funciones integradas.

# Qué puedes hacer con Nix

- **Organizar tu agenda:** crea tareas con fecha y hora, revisa lo que tienes pendiente, marca tareas como completadas,
  reprográmalas o elimínalas. Nix también detecta conflictos y puede exportar las tareas a un calendario `.ics`. Las
  alarmas funcionan mientras la página está abierta; si quieres, puedes activar las notificaciones del navegador.
- **Guardar cosas que quieras recordar:** anota preferencias, nombres de familiares y amistades, cumpleaños y otros
  datos personales. Después puedes preguntarle a Nix por lo que guardaste.
- **Armar un outfit:** guarda prendas con su categoría, color y estilo, y pídele sugerencias para distintas ocasiones.
  Las recomendaciones van alternando entre las prendas adecuadas. Suéteres, hoodies, chaquetas y abrigos se guardan en
  **Abrigos**; los tacones, en **Calzado**, y Nix los tiene en cuenta cuando recomienda un vestido.
- **Consultar el clima:** pregunta por tu ciudad guardada o indica otra. Nix obtiene el pronóstico de Open-Meteo y usa
  el promedio de la probabilidad horaria para informar la lluvia del día.
- **Resolver otras consultas:** Nix también hace cálculos y conversiones, ayuda con fechas y horas de otros lugares,
  inicia temporizadores, elige al azar, conversa y consulta Wikipedia.
- **Personalizar la experiencia:** usa el chat escrito o por voz, cambia el tema y el trato, y administra tus tareas,
  notas y prendas desde los paneles de la interfaz.

Ejemplos:

```text
Agendar reunión mañana a las tres y veinticinco
Anota que mi mamá se llama Ana
Anota que mi cumpleaños es el 25 de abril
¿Cuál es el nombre de mi mamá?
¿Cuándo es mi cumpleaños?
Guarda mi hoodie azul, es informal
Guarda mis tacones negros, son formales
¿Qué vestido me pongo para una entrevista?
¿Qué clima hace en Mérida, Venezuela?
Pon un temporizador de 10 minutos
```

# Lo que necesitas

Si vas a compilar Nix en tu equipo, necesitas:

- CMake 3.20 o posterior.
- Compilador C++17 (g++ 9+ o Clang 14+).
- Git, conexión a internet durante la primera configuración para descargar DeSiGNAR y libcurl con sus cabeceras.

Si prefieres usar Docker, instala Docker Engine o Docker Desktop y Docker Compose v2.

# Compilar y probar

Desde la raíz del repositorio:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/nix
```

Al iniciar el servidor, abre <http://localhost:8080> en el navegador. También puedes ejecutar `bash probar.sh` para que el
proyecto se configure, compile y ejecute todas las pruebas. En la primera configuración, CMake descarga DeSiGNAR desde
GitHub. Si ya tienes una copia local, indícale dónde está:

```sh
cmake -S . -B build -DNIX_DESIGNAR_DIR=/ruta/a/DeSiGNAR
```

Nix usa la lista `Designar::DLList` de DeSiGNAR. El archivo `include/Estructuras.hpp` adapta esa lista a la interfaz que
usa el resto del proyecto. No añadas una copia local de `list.hpp`: podría ocultar el encabezado de la dependencia.

# Usar Docker

```sh
cp .env.example .env   # opcional: ajustar puerto, ciudad, trato o zona horaria
docker compose up --build
```

Abre <http://localhost:8080> (o el puerto que hayas configurado en `.env`). Al construir la imagen se ejecuta `ctest`;
si alguna prueba falla, la imagen no se termina de construir. Tus datos se conservan en el volumen `nix_datos` aunque
reinicies o actualices el contenedor. En [GUIA_DOCKER.md](GUIA_DOCKER.md) encontrarás más detalles sobre la
configuración, los respaldos y los problemas habituales.

# Configuración

Si quieres cambiar algún valor, copia `.env.example` a `.env` y edita solo lo necesario:

| Variable | Descripción | Valor predeterminado |
|---|---|---|
| `JARVIS_PORT` | Puerto de la máquina anfitriona publicado en `127.0.0.1`. | `8080` |
| `JARVIS_TRATO` | Forma de trato inicial. | `señor` |
| `JARVIS_CIUDAD` | Ciudad inicial para las consultas de clima. | Vacía |
| `TZ` | Zona horaria inicial del servidor. La interfaz envía la zona del navegador al conectarse. | `UTC` |

Cuando ejecutas Nix sin Docker, puedes usar `PORT` para cambiar el puerto (por defecto, `8080`), `JARVIS_WEB` para indicar
dónde está la interfaz (`./web`) y `JARVIS_DATA` para elegir dónde guardar los datos (`./datos`). Ahí se almacenan las
tareas, notas, prendas y ajustes.

# Datos y privacidad

Tus tareas, notas, nombres, cumpleaños, preferencias y prendas se guardan en tu equipo o en el volumen de Docker. Para
consultar el clima o Wikipedia, Nix necesita internet y envía al servicio correspondiente la ciudad o el tema de la
consulta. El reconocimiento de voz depende del navegador y, según cuál uses, puede recurrir a sus propios servicios.

Las alarmas funcionan mientras la página de Nix permanece abierta. Si quieres recibir avisos del navegador, permite las
notificaciones en **Ajustes → Alarmas de tareas**.

# Eliminación de datos

Nix incluye una función de autodestrucción que elimina los datos de forma permanente y no se puede cancelar una vez que
empieza la cuenta regresiva. Antes de habilitarla o exponerla, cambia la clave de compilación `CLAVE_AUTODESTRUCCION` en
`src/main.cpp`, vuelve a construir la aplicación y no publiques esa clave. Si solo quieres borrar los datos de Docker,
ten presente que `docker compose down -v` elimina para siempre el volumen `nix_datos`.
