# Guitarra RD (VST3), por Flakito Gil

## Compilar en Windows 64 bits
Opción A, en tu PC:
1. Instala **Visual Studio 2022 Community** con "Desarrollo para el escritorio con C++".
2. Instala **CMake** (3.22 o más nuevo, marcando "Add to PATH") y **Git**.
3. Descomprime en una ruta corta (ej. `C:\dev\GuitarraRD`) y haz doble clic en `build_windows.bat`.
   La primera vez descarga JUCE 8.0.4, así que necesita internet.
4. Copia la carpeta `build\GuitarraRD_artefacts\Release\VST3\Guitarra RD.vst3`
   a `C:\Program Files\Common Files\VST3\`.

Opción B, sin instalar nada: sube todo el proyecto (incluida la carpeta `.github`) a un repositorio de GitHub,
abre la pestaña **Actions**, ejecuta "Compilar VST3 para Windows" y descarga el resultado.

En FL Studio: Options > Manage plugins > Find installed plugins. En Cubase: Studio > VST Plug-in Manager.

## Uso
- Categorías a la izquierda; el nombre del preset abre la lista; el buscador busca en todas.
- Guardar / Cargar: presets propios (`.grd`) en `Documentos\Guitarra RD\Presets`.
- "Tono" transpone en semitonos (se aplica a las notas nuevas). "Brillo" cambia el timbre.
- Arpegiador: se sincroniza con el tempo del DAW.

## Muestras WAV (opcional)
Botón "Muestras WAV": elige una carpeta con archivos nombrados por nota: `E2.wav`, `A2.wav`, `F#3_v80.wav`
(`_v` = fuerza 1 a 127, C4 = 60). Se usa la muestra más cercana y se transpone. Con muestras cargadas,
los ajustes de cuerda (brillo, púa, caja, apagado, etc.) no actúan; siguen los efectos, EQ y envolvente.
El proyecto guarda la ruta de la carpeta, no el audio.

## Qué está probado y qué no
Probado en Linux: compilación del VST3, pluginval 1.0.3 (nivel 8), sonido en los 360 presets, afinación,
cambios de audio al mover los controles principales, arpegiador, estado del proyecto, presets propios y
carga de WAV. Las pruebas están en `Tests/Tests.cpp` (`-DGRD_TESTS=ON`).

**No probado:** compilación en Windows, FL Studio 26 y Cubase.

## Límites
- **No incluye grabaciones reales.** El sonido es modelado físico de cuerda pulsada; no iguala a una
  guitarra bien sampleada. Para eso hace falta grabar o licenciar un banco WAV.
- Los 360 presets son 15 categorías por 24 articulaciones del mismo motor. Falta afinarlos de oído.
- El sampler no tiene bucles ni round-robin. El arpegiador no tiene editor de patrones.
- JUCE se usa bajo AGPLv3 o licencia comercial; revisa https://juce.com/get-juce antes de vender el plugin.
