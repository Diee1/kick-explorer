# Kick Explorer

Sintetizador de kicks para techno: VST3 + Standalone (JUCE) y una página web que suena igual. Todo se calcula; **no hay samples, ni se cargan**. Es para quien quiere entender y explorar un kick, no para bajar uno hecho.

## Qué hay

| Carpeta | Qué hay |
|---|---|
| `engine/` | El sintetizador en C++ (`KXSynth`, namespace `kx`) y la tabla de parámetros del host (`KXParams`), sin JUCE. |
| `ui/kick-explorer.html` | La página y la interfaz del plugin: un solo archivo, con el sintetizador en JavaScript (`KX_SYNTH`), los textos en inglés, español y portugués (`TXT`) y la interfaz. |
| `plugin/` | El plugin (JUCE 9.0.4). `KXProcessor`: el sonido y lo que se guarda con el proyecto. `KXEditor`: la ventana, que es la página en WebView2 más una franja nativa (arrastrar el kick al DAW, Guardar WAV, Abrir carpeta, Salida). `KXFiles`: presets propios, WAV y registro de errores en disco. |
| `presets/` | Un `.json` por preset. `node tools/presets.js` los valida y los copia a la página. |
| `tests/` | `kx_test` (motor y tabla), `check_js.js` (la página suena igual que el motor), `ui_test.js` (la interfaz en Edge o Chrome sin ventana, con mouse simulado), `kx_plugintest` (el procesador, y el `.vst3` terminado cargado en un host) y `vst3_test.js` (el `.vst3` con su ventana abierta, manejada con clics; con `--shots carpeta` saca fotos). |
| `tools/` | `presets.js` y `install_vst3.ps1` (copia el VST3 compilado a la carpeta que leen los DAW; Windows pide permiso). |

## Compilar y probar

```
cmake -S . -B build                      (la primera vez baja JUCE; con una copia propia: -DFETCHCONTENT_SOURCE_DIR_JUCE=ruta)
cmake --build build --config Release
ctest --test-dir build -C Release -j4
powershell -ExecutionPolicy Bypass -File tools\install_vst3.ps1
```

Hace falta el SDK de WebView2 (paquete NuGet `Microsoft.Web.WebView2`). Lo que el plugin guarda: presets y WAV en `Documentos\Kick Explorer`, ajustes y `ui.log` (errores de la interfaz) en `%APPDATA%\Kick Explorer`.

## Reglas

1. **El sintetizador está dos veces** (C++ y JavaScript) y tiene que dar lo mismo: si se toca uno, se toca el otro y se corre `ctest`. Mismo orden de cuentas, `/fp:precise`.
2. **Los IDs de los parámetros son fijos** (`tests/param_ids.txt`): no se renombran, no se borran ni se reordenan. Los nuevos van al final, con un valor neutro, así los proyectos y las recetas viejas suenan igual.
3. **El sonido no cambia sin avisar**: `tests/sonido.txt` guarda muestras de 30 recetas y una prueba las compara.
4. **Cero reservas de memoria en el hilo de audio.**
5. **Todo texto de la interfaz va en los tres idiomas**, corto y en palabras de músico: qué se escucha, no cómo está hecho. `ui_test.js` avisa si falta uno o si no entra.
6. **Candados**: nada de la interfaz mueve lo bloqueado (mouse, presets, pegar, deshacer, A/B); la automatización del DAW sí. Los presets nunca cambian la key.
7. Una perilla que en ese momento no cambia nada se muestra atenuada y dice por qué (`why()`); `ui_test.js` comprueba que sea cierto.
8. **En el plugin mandan los parámetros del DAW**; la página los muestra y los mueve. Lo que se dicen está explicado en la página, en "el puente con el plugin". Para el DAW los parámetros van en una lista sin grupos, en el orden de la tabla.
9. **Un cambio de preset es un solo cambio**: el kick se calcula cuando ya llegaron todas las perillas (`Hold`), nunca a medio camino. Con el tema sonando, elegir un preset no dispara un golpe: se escucha en el próximo.
10. **Un WAV exportado no se pisa nunca**: los proyectos lo usan por su ruta.
11. Las pruebas usan `KICK_EXPLORER_HOME` (una carpeta temporal): no tocan los presets ni los ajustes de nadie.

## Estado

- Hecho: motor, tabla, página (suena sola en el navegador), tres presets y el plugin (VST3 + Standalone).
- Falta: usarlo en temas reales en FL Studio, y lo de GitHub: README, licencia AGPL-3.0, guía para colaborar, formularios de issues, compilación automática y que CMake baje el SDK de WebView2 si no está.
