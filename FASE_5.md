# Hito 5 de 6 — Cerebros, ajustes y recomendación con closet

Este paquete es un **hito acumulativo** del plan de trabajo replanteado: contiene todo lo de los hitos anteriores más lo que se añade aquí.

**Objetivo.** Un servidor completo y una recomendación de ropa hecha con las prendas del usuario.

## Qué se añade en este hito
- **5.1** `Ajustes`: trato, ciudad, cerebro y modelos, validados y guardados en `ajustes.json`.
- **5.2** `Cerebros`: Claude, Gemini y Ollama con errores comprensibles.
- **5.3** `Servidor` completo: enrutado por capas (habilidades → núcleo → cerebro), API, calendario `.ics` y memoria de conversación.
- **5.4 Recomendación personalizada.** «¿Qué me pongo?» usa el closet: el estilo sale de la frase, de la pregunta de seguimiento o del primer compromiso de hoy con estilo; se prioriza el color de las notas «Preferencias» y se añade abrigo si el pronóstico marca frío o lluvia. Admite vestidos formales e informales y no los combina con prendas de arriba o abajo. Si falta una categoría, Nix recomienda lo que sí hay y dice qué falta; con el closet vacío (o sin prendas de ese estilo) conserva la recomendación genérica de siempre.
- **5.5 Privacidad.** Los nombres de las prendas no se envían a ningún cerebro (hay una prueba que lo comprueba).
- **5.6 Interfaz.** Diálogo de Ajustes, temas de color, tarjeta «Outfit sugerido» en el chat y panel «¿Qué me pongo?» en el closet (con el abrigo marcado según el clima).
- **Pruebas.** `src/pruebas/tests_servidor.cpp` con casos de closet vacío, incompleto, evento formal frente a informal, lluvia o frío, y privacidad.

## Cómo compilarlo y probarlo
Consulte [README.md](README.md): compilación con CMake, pruebas con `ctest` y Docker.

## Siguiente hito
Voz, holograma, Docker y documentación.
