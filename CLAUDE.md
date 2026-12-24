# Kick Explorer

Sintetizador de kicks para techno: VST3 + Standalone (JUCE) y una página web que suena igual. Todo se calcula; **no hay samples, ni se cargan**. Es para quien quiere entender y explorar un kick, no para bajar uno hecho.

## Qué hay

| Carpeta | Qué hay |
|---|---|
| `engine/` | El sintetizador en C++ (`KXSynth`, namespace `kx`) y la tabla de parámetros del host (`KXParams`), sin JUCE. |
| `ui/kick-explorer.html` | La página y la interfaz del plugin: un solo archivo, con el sintetizador en JavaScript (`KX_SYNTH`), los textos en inglés, español y portugués (`TXT`) y la interfaz. |
| `presets/` | Un `.json` por preset. `node tools/presets.js` los valida y los copia a la página. |
| `tests/` | `kx_test` (motor y tabla), `check_js.js` (la página suena igual que el motor), `ui_test.js` (la interfaz en Edge o Chrome sin ventana, con mouse simulado). |

## Compilar y probar

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release -j4
```

## Reglas

1. **El sintetizador está dos veces** (C++ y JavaScript) y tiene que dar lo mismo: si se toca uno, se toca el otro y se corre `ctest`. Mismo orden de cuentas, `/fp:precise`.
2. **Los IDs de los parámetros son fijos** (`tests/param_ids.txt`): no se renombran, no se borran ni se reordenan. Los nuevos van al final, con un valor neutro, así los proyectos y las recetas viejas suenan igual.
3. **El sonido no cambia sin avisar**: `tests/sonido.txt` guarda muestras de 30 recetas y una prueba las compara.
4. **Cero reservas de memoria en el hilo de audio.**
5. **Todo texto de la interfaz va en los tres idiomas**, corto y en palabras de músico: qué se escucha, no cómo está hecho. `ui_test.js` avisa si falta uno o si no entra.
6. **Candados**: nada de la interfaz mueve lo bloqueado (mouse, presets, pegar, deshacer, A/B); la automatización del DAW sí. Los presets nunca cambian la key.
7. Una perilla que en ese momento no cambia nada se muestra atenuada y dice por qué (`why()`); `ui_test.js` comprueba que sea cierto.

## Estado

- Hecho: motor, tabla, página completa (suena sola en el navegador) y tres presets. *Rolling* y *Warehouse* están hechos midiendo, falta ajustarlos de oído.
- Falta: el plugin (procesador, puente con la página, presets en disco, candados y A/B en el estado del proyecto) y lo de GitHub (README, licencia AGPL-3.0, guía para colaborar, formularios de issues, compilación automática).
