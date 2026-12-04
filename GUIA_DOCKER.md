# Nix en Docker: guía paso a paso

Nix corre dentro de un contenedor como **un único programa en C++17** (núcleo, servidor y habilidades) que sirve
la interfaz web. El micrófono y los altavoces los aporta **su navegador**, porque un contenedor no accede a ellos.

## 1. Requisitos
- **Docker** con Compose v2: Docker Desktop (Windows o macOS) o Docker Engine (Linux). Las imágenes funcionan en procesadores
  Intel/AMD y ARM.
- Un navegador con reconocimiento de voz: **Chrome o Edge** (Safari también lo admite; Firefox no).
- Compruebe: `docker --version` y `docker compose version`.

## 2. Preparar
1. Descomprima el proyecto y entre a la carpeta (la que contiene `Dockerfile`).
2. Cree su configuración: `cp .env.example .env`
3. (Opcional) Edite `.env` para configurar el trato, el puerto o la ciudad.

## 3. Arrancar
```
docker compose up --build
```
La primera vez tarda unos minutos: compila todo el C++ y **ejecuta las pruebas del núcleo y del servidor**; si una falla, no se
construye la imagen. Cuando vea `Nix en línea: http://localhost:8080` está listo.

## 4. Usarlo
1. Abra **http://localhost:8080** (use `localhost`: el micrófono lo exige).
2. Pulse **Hablar** (o Ctrl+J) y acepte el permiso del micrófono.
3. En **Ajustes**: forma de trato, ciudad, voz y tema de color (negro, gris, azul, morado, rosado, amarillo,
   verde o dorado).
4. El panel **Closet** permite guardar, filtrar y quitar prendas, y pedir una sugerencia de outfit.
5. **Exportar tareas al Calendario (.ics)**: descargue el archivo y ábralo con su aplicación de calendario para importarlo.
6. Para recibir alarmas de tareas con hora, abra **Ajustes → Alarmas de tareas**, active las notificaciones y permita el
   permiso del navegador. Nix también avisa con sonido y voz; la página debe permanecer abierta para comprobar la hora.

### Funciones integradas
Nix no usa modelos externos ni requiere claves. Entiende frases con errores de escritura, recuerda de qué
hablaban y responde con sus propios recursos:

| Habilidad | Ejemplos |
|---|---|
| Tareas con memoria y alarmas | «Agendar reunión mañana a las 4» (aviso a esa hora) · «complétala» · «cámbiala para el viernes» · «pásala a las 3» · «bórrala» · «deshaz eso» · «¿y mañana?» |
| Limpiar agenda de hoy | «Quiero mi día libre»; Nix pide confirmación. Diga «confirmo» para quitar solo las tareas pendientes de hoy. Puede restaurarlas con «deshaz». |
| Closet | «Guarda mi camisa azul, es formal» · «mi closet» · «qué tengo de ropa informal» · «quita mi camisa azul del closet» · «vacía mi closet» (pide confirmación; se puede deshacer) |
| Qué ponerme | «Qué me pongo para una entrevista» · «qué me pongo para una fiesta con amigos»: usa sus prendas, sus colores favoritos y el clima de su ciudad |
| Avisos inteligentes | Detecta horarios solapados, marca tareas **vencidas** y da un **resumen del día** («resumen», «buenos días») |
| Cálculo | «Cuánto es quince por ocho» · «el 15 por ciento de 80» · «raíz cuadrada de 144» · «dos elevado a diez» |
| Conversiones | «Convierte 5 millas a kilómetros» · «30 grados celsius a fahrenheit» · «cuántos minutos son tres horas» |
| Fechas | «Cuántos días faltan para Navidad» · «qué día cae el 25 de diciembre» · «qué fecha será dentro de 30 días» |
| Hora mundial | «Qué hora es en Tokio» · «en Nueva York» |
| Temporizadores | «Pon un temporizador de 10 minutos» · «de una hora y media» · «cancela el temporizador» |
| Azar y decisiones | «Tira un dado» · «lanza una moneda» · «elige entre pizza o pasta». Se pueden tirar hasta 10 dados a la vez; las monedas se lanzan de una en una. |
| Reiniciar Nix desde cero | Diga o escriba únicamente «autodestrucción» e introduzca la clave; la cuenta regresiva de 10 segundos comienza al validarla y no se puede cancelar |
| Clima (gratis, Open-Meteo) | «Qué clima hace en Mérida» · «va a llover mañana» · «vivo en Mérida» |
| Wikipedia (gratis) | «Qué es la fotosíntesis» · «quién fue Simón Bolívar» · «continúa» · «investiga sobre Marte» |
| Charla | «Quién eres» · «cuéntame un chiste» · «dato curioso» · «estado de los sistemas» |

Clima y Wikipedia necesitan internet; las demás funciones se ejecutan localmente.

**Atención:** la autodestrucción elimina permanentemente los datos personales de Nix. Configure `CLAVE_AUTODESTRUCCION` en
`src/main.cpp` y vuelva a construir la aplicación. Al reconocerla, el servidor ejecuta el borrado tras diez segundos,
incluso si se cierra la página. Al terminar, la interfaz queda negra; el botón «Reiniciar todos los sistemas» muestra una
animación de carga y luego revela gradualmente Nix vacío. No incluya claves reales en repositorios públicos; ingresar
contraseñas por voz puede hacer que otras personas cercanas las escuchen.

Las recomendaciones sencillas funcionan incluso en modo local: por ejemplo, «¿qué me recomiendas hacer?» usa la urgencia
y fecha de sus tareas pendientes. Para ropa, Nix da sugerencias concisas, distingue una reunión de una salida informal y
menciona solo los gustos aplicados («anota que me gusta vestir de azul» o «anota que prefiero zapatos cómodos»). Si falta el
lugar o el plan, preguntará y usará su respuesta para completar la recomendación. También recuerda localmente declaraciones
explícitas como «mi mamá se llama Ana»; «vivo en Mérida» guarda la ciudad. No inventa gustos. Los nombres y notas personales
permanecen en el equipo y no se envían a servicios de modelos externos.
Las tareas importantes y reuniones muestran una etiqueta formal/informal. Para recomendar un plan, puede guardar comida o
bebida favorita como preferencia; Nix las usará para sugerir un restaurante o una bebida en un café. Con una ciudad
configurada y conexión a internet, también revisa el pronóstico antes de recomendar un paseo y aconseja si llevar paraguas
o abrigo.

### Holograma
La esfera de partículas reacciona a Nix: se contrae y brilla al
escucharle, gira y se retuerce al procesar, y vibra y se dispersa con cada palabra al hablar. En Ajustes puede elegir entre los
temas negro, gris, azul, morado, rosado, amarillo, verde y dorado.

## 5. Día a día
| Acción | Comando |
|---|---|
| Dejarlo en segundo plano | `docker compose up -d` |
| Ver mensajes del servidor | `docker compose logs -f` |
| Apagarlo (los datos se conservan) | `docker compose down` |
| Aplicar cambios del código | `docker compose up --build -d` |
| Ver el resultado de las pruebas | `docker compose build --no-cache --progress=plain` (se ejecutan durante la construcción) |
| Respaldar tareas, notas y closet | `docker compose cp nix:/data ./respaldo` |
| Borrar TODO, incluidos los datos | `docker compose down -v` |

Tras cambiar `.env` ejecute `docker compose up -d` para aplicar la configuración nueva.

## 6. Si algo falla
- **El micrófono no funciona**: use `http://localhost:8080` (no la IP) y revise el candado de la barra de direcciones.
  Firefox no admite reconocimiento de voz. En Chrome el reconocimiento usa los servidores de Google (necesita internet).
- **No oigo a Nix**: compruebe que «Voz» esté en «sí», instale una voz en español en los ajustes de voz de su sistema y
  elíjala en Ajustes de Nix.
- **El puerto 8080 está ocupado**: ponga `JARVIS_PORT=8081` en `.env` y use http://localhost:8081.
- **Las horas salen corridas**: el navegador envía su zona horaria al abrir la página; recargue la página.
- **La construcción falla en las pruebas**: el mensaje indica cuál; envíelo para corregirlo.
