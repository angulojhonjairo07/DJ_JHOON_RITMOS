# DJ JHOON – RITMOS (Fase 1)

## Compilar en GitHub
1. Crea un repositorio nuevo y sube TODO el contenido de esta carpeta, incluida `.github`.
2. Pestaña Actions → "Windows x64" → espera el resultado.
3. Descarga el artefacto DJ-JHOON-RITMOS-Windows.

## Compilar en tu PC (Visual Studio 2022 con C++, CMake y Git)
    cmake -B build -A x64
    cmake --build build --config Release
Resultado en build/Ritmos_artefacts/Release/.

## Instalar
- Copia la carpeta `DJ JHOON RITMOS.vst3` completa a `C:\Program Files\Common Files\VST3\`.
- FL Studio: Options → Manage plugins → Find installed plugins.
- El .exe Standalone se abre directamente.

## Uso (Fase 1)
Género, tonalidad, escala, BPM y Tempo Sync funcionan y se guardan con el proyecto.
Los paneles marcados con "Fase N" todavía no generan nada.
