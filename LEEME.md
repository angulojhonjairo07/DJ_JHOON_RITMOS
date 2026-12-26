# DJ JHOON – RITMOS 1.0

## Instalar
Copia la carpeta `DJ JHOON RITMOS.vst3` a `C:\Program Files\Common Files\VST3\` (con FL Studio cerrado)
y busca plugins en Options → Manage plugins. El `.exe` se abre directamente.

## Compilar
GitHub: pestaña Actions → "Windows x64" → descarga el artefacto.
Local (Visual Studio 2022, CMake, Git): `cmake -B build -A x64` y `cmake --build build --config Release`.

## Uso
1. Pulsa un género (elige BPM y escala sugeridos) y ajusta la tonalidad.
2. GENERAR IDEAS crea las pistas; "Generar idea" crea solo una. "Bloq" la protege.
3. Clic en una miniatura abre el piano roll (crear, arrastrar, clic derecho borra; abajo, velocity).
4. Secuenciador de ritmos: clic pone/quita, arrastrar cambia fuerza, Shift+clic probabilidad.
5. Exportar/Importar MIDI: por pista o todo, o arrastrar a FL Studio.
6. Presets y proyectos: presets por género, favoritos, historial y archivos .ritmos.

## Límites actuales
Patrones de 4 compases. El sonido es solo de prueba. Sin efectos, medidores ni samples propios.
