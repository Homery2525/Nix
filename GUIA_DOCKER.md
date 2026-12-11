# Nix con Docker

Esta guía te acompaña desde la primera configuración hasta el mantenimiento de Nix en Docker. El contenedor ejecuta el
servidor y sirve la interfaz web; el micrófono y las funciones de voz dependen del navegador que uses.

# Requisitos

- Docker Desktop en Windows o macOS, o Docker Engine en Linux.
- Docker Compose v2 (`docker compose`; no el comando antiguo `docker-compose`).
- Un navegador compatible con las funciones de voz del dispositivo. La escritura y el resto de la interfaz no requieren
  micrófono.

Para comprobar que todo está instalado, ejecuta:

```sh
docker --version
docker compose version
```

# Antes de arrancar

1. Abre una terminal en la carpeta del proyecto, donde están `Dockerfile` y `docker-compose.yml`.
2. Si quieres personalizar la instalación, crea un archivo `.env` a partir de la plantilla:

   ```sh
   cp .env.example .env
   ```

3. Edita `.env` solo para los valores que quieras cambiar. Por ejemplo:

   ```dotenv
   TZ=America/Caracas
   JARVIS_TRATO=Daniel
   JARVIS_PORT=8080
   JARVIS_CIUDAD=Mérida, Venezuela
   ```

   No hace falta definir todos esos valores. En Windows PowerShell, puedes crear el archivo con
   `Copy-Item .env.example .env`.

# Construir e iniciar

```sh
docker compose up --build
```

La primera vez, Docker descargará las dependencias, compilará Nix y ejecutará las pruebas. Si alguna falla, la imagen no
se termina de construir. Cuando veas el mensaje `Nix en línea: http://localhost:8080`, abre esa dirección en el
navegador. Si cambiaste `JARVIS_PORT`, usa el puerto que elegiste.

Si prefieres dejarlo funcionando en segundo plano, usa:

```sh
docker compose up --build -d
```

Por defecto, el servicio solo está disponible desde tu propio equipo (`127.0.0.1`); no queda expuesto al resto de la red.

# Usar Nix

- Escribe en el chat o pulsa **Hablar** para usar el micrófono. El atajo es `Ctrl+J`; en macOS también puedes usar
  `⌘+J`.
- Si quieres hablar con Nix, permite el acceso al micrófono cuando el navegador te lo pida. Para las funciones de voz,
  el navegador debe ofrecer `SpeechRecognition` y `speechSynthesis`. La disponibilidad y el reconocimiento en línea
  dependen del navegador y del sistema operativo.
- Cambia el trato, la ciudad, el tema y la voz desde **Ajustes**. También puedes cambiar la ciudad diciendo, por
  ejemplo, «vivo en Mérida, Venezuela».
- En **Pendientes**, **Notas** y **Closet** puedes revisar y organizar lo que guardaste. Desde el closet puedes
  sugerir outfits y el enlace **Exportar tareas al Calendario (.ics)** descarga las tareas para importarlas en una
  aplicación de calendario.
- Si quieres avisos emergentes, actívalos en **Ajustes → Alarmas de tareas** y permite las notificaciones en el
  navegador. Las alarmas se procesan mientras la página de Nix permanece abierta.

# Ejemplos de órdenes

```text
Agendar reunión mañana a las tres y veinticinco
¿Qué tengo pendiente hoy?
Anota que mi mamá se llama Ana
Anota que mi cumpleaños es el 25 de abril
¿Cuándo es mi cumpleaños?
Guarda mi suéter negro, es informal
Guarda mis tacones negros, son formales
¿Qué vestido me pongo para una entrevista?
¿Va a llover mañana en Mérida, Venezuela?
Convierte 5 millas a kilómetros
Pon un temporizador de 10 minutos
```

Además de crear tareas, puedes completarlas, reprogramarlas, eliminarlas o deshacer cambios. Las tareas con hora activan
alarmas, y también puedes pedir un resumen o exportarlas a tu calendario. En el closet, Nix organiza la ropa por tipo,
estilo y color, y considera el clima y tus preferencias al sugerir outfits. Si tienes tacones guardados, los tendrá en
cuenta al recomendarte un vestido. También puedes usar sus herramientas de cálculo, fechas, hora mundial, azar y
temporizadores, o conversar y consultar Wikipedia. Para el clima y Wikipedia hace falta conexión a internet.

# Datos persistentes y respaldos

Docker Compose guarda los datos en el volumen `nix_datos`, que el contenedor ve en `/data`. Por eso tus tareas, notas,
preferencias, prendas y ajustes siguen ahí aunque reinicies o recrees el servicio.

Para crear un respaldo en la carpeta actual:

```sh
docker compose cp nix:/data ./respaldo
```

Guarda ese respaldo en un lugar seguro: puede contener información personal. Para restaurarlo, detén el servicio y copia
los archivos al volumen antes de iniciarlo de nuevo.

# Comandos de mantenimiento

| Acción | Comando |
|---|---|
| Ver logs | `docker compose logs -f nix` |
| Detener y conservar datos | `docker compose down` |
| Iniciar en segundo plano | `docker compose up -d` |
| Reconstruir tras cambios de código | `docker compose up --build -d` |
| Volver a ejecutar la construcción y pruebas sin caché | `docker compose build --no-cache --progress=plain` |
| Respaldar datos | `docker compose cp nix:/data ./respaldo` |
| Eliminar también los datos persistentes | `docker compose down -v` |

Ten cuidado con `docker compose down -v`: también elimina para siempre el volumen `nix_datos`. Haz un respaldo antes si
quieres conservar tus datos.

# Configuración disponible

| Variable | Uso | Predeterminado |
|---|---|---|
| `JARVIS_PORT` | Puerto de la máquina anfitriona; se enlaza a `127.0.0.1`. | `8080` |
| `JARVIS_TRATO` | Forma de trato inicial. | `señor` |
| `JARVIS_CIUDAD` | Ciudad inicial para el clima. | Vacía |
| `TZ` | Zona horaria inicial del contenedor. El navegador envía su zona al conectarse. | `UTC` |

Después de editar `.env`, recrea el servicio para aplicar los cambios:

```sh
docker compose up -d
```

# Seguridad y privacidad

Por defecto, Nix solo acepta conexiones desde tu propio equipo. Si necesitas acceder desde otros dispositivos, configura
primero la exposición de red y sus controles de acceso.

Tus datos personales permanecen en el volumen local. Para consultar el clima o Wikipedia, Nix necesita internet y envía
la ciudad o el tema al servicio correspondiente. El reconocimiento de voz también puede comunicarse con el servicio
que utilice tu navegador.

Nix incluye una función de autodestrucción que borra los datos de forma permanente y no se puede cancelar una vez que
empieza la cuenta regresiva. Antes de habilitarla o exponerla, cambia la clave de compilación `CLAVE_AUTODESTRUCCION` en
`src/main.cpp`, vuelve a construir la imagen y no publiques la clave. Para borrar los datos de Docker también puedes
eliminar el volumen con `docker compose down -v`.

# Solución de problemas

- **No abre la página:** comprueba que el servicio está activo con `docker compose ps` y revisa los logs con
  `docker compose logs -f nix`. Asegúrate de usar el puerto definido en `JARVIS_PORT`.
- **El puerto ya está ocupado:** cambia `JARVIS_PORT` en `.env` (por ejemplo, a `8081`), ejecuta
  `docker compose up -d` y abre <http://localhost:8081>.
- **No funciona el micrófono:** prueba con `http://localhost`, revisa los permisos del navegador y confirma que el
  navegador y el sistema admitan el reconocimiento de voz. Mientras tanto, puedes seguir usando el chat escrito.
- **No se oye a Nix:** activa **Voz** en la interfaz, comprueba el volumen y elige una voz instalada en
  **Ajustes → Voz de Nix**.
- **El clima no está disponible:** revisa la conexión a internet y prueba a indicar la ciudad con más detalle. Si el
  nombre puede referirse a varios lugares, Nix te pedirá el país o la región.
- **La hora no coincide:** al conectarse, la interfaz le envía al servidor la zona horaria del navegador. Recarga la
  página y revisa la zona horaria configurada en tu dispositivo.
- **Falla la construcción:** `docker compose up --build` ejecuta las pruebas como parte del proceso. Busca en los logs
  el primer error de CMake, del compilador o de `ctest`.
