# Kick Explorer

[![Build](https://github.com/Diee1/kick-explorer/actions/workflows/build.yml/badge.svg)](https://github.com/Diee1/kick-explorer/actions/workflows/build.yml)

Un sintetizador de kicks para techno: plugin VST3 y programa suelto para Windows, gratis y de código abierto. Cada kick se calcula desde cero. No trae samples ni tiene forma de cargarlos.

![Kick Explorer con el preset Diee Kick](docs/images/kick-explorer.es.png)

**[Descargar](https://github.com/Diee1/kick-explorer/releases)** · [Guía](docs/guide.es.md) · [Todas las perillas](docs/knobs.es.md) · [In English](README.md)

Hago techno y quería libertad total para personalizar mi sonido, así que creé mi propio motor de audio. Empecé por lo que considero la base de todo, el 4 to the floor, y de esos primeros prototipos salió Kick Explorer: un lugar para crear y desarmar tu propio kick, mover cada parte y escuchar qué hace. Tiene muchas perillas a propósito. Si necesitás un kick en diez segundos, un pack de samples es más rápido. Si querés saber por qué funciona el tuyo, esto es para vos.

https://github.com/user-attachments/assets/dea042ba-2643-47b0-9dc7-49322f71843c

## Qué podés hacer

- **Arrancar de un kick que ya funciona.** Trae tres presets, todos de techno: Diee Kick, Rolling y Warehouse.
- **Elegir la key de tu tema.** El cuerpo, el golpe y el click se mueven a sus notas. Cambiar de preset nunca te toca la key.
- **Trabajar en el orden en que suena:** transiente, cuerpo y cola. Pasás por cualquier perilla y la línea de abajo te cuenta qué vas a escuchar.
- **Bloquear lo que te gusta.** Cerrás el candado de una perilla, de un bloque o de una sección entera y queda quieto mientras probás otros presets, deshacés o comparás A y B.
- **Arrastrar el kick a tu proyecto** como WAV de 24 bits, o tocarlo por MIDI. Cualquier nota toca el kick entero; la nota y la velocity no lo cambian.
- **Compartir un kick como texto.** Copiar te da la receta y Pegar la carga. También la puede escribir una IA: [así se hace](docs/guide.es.md#pedile-un-kick-a-una-ia).

La interfaz está en inglés, castellano y portugués.

## Instalar

1. Bajá el zip de [Releases](https://github.com/Diee1/kick-explorer/releases) y descomprimilo.
2. Copiá la carpeta `Kick Explorer.vst3` entera en `C:\Program Files\Common Files\VST3`.
3. Abrí tu DAW y buscá los plugins nuevos. En FL Studio: *Options › Manage plugins › Find installed plugins*.

`Kick Explorer.exe` es el mismo sintetizador, sin DAW.

Hace falta Windows 10 u 11 de 64 bits. Hasta ahora lo usé solo en FL Studio 21, con Windows 11. Si lo probás en otro DAW, [contame cómo te fue](https://github.com/Diee1/kick-explorer/issues/new/choose).

**Windows puede protestar**, porque el plugin todavía no tiene firma digital:

- La primera vez que abras `Kick Explorer.exe` puede aparecer un aviso.
- Si tu DAW no encuentra el plugin, fijate en *Seguridad de Windows › Control de aplicaciones y navegador*. En algunas PC, el Control inteligente de aplicaciones (Smart App Control) bloquea los plugins sin firma.

No pide cuenta, no manda estadísticas y no se conecta a internet por su cuenta. Tus presets y tus WAV van a `Documentos\Kick Explorer`. Para sacar el plugin, borrá su carpeta.

**¿Solo querés escucharlo?** [Tocalo en el navegador](https://diee1.github.io/kick-explorer/). Es el mismo sintetizador y no hay que instalar nada. En la compu es más cómodo; en el celu, ponelo acostado.

## Se buscan presets, sumate

Los tres presets son de techno porque es lo que hago. Si hiciste un kick que te gusta, del estilo que sea, [compartí la receta](https://github.com/Diee1/kick-explorer/issues/new?template=2-preset.yml) y puede venir en la próxima versión, con tu nombre.

## Rompelo, criticalo, auditalo, hacelo tuyo

Es mi primer plugin público. Usalo, auditalo, rompelo, decime qué le falta y qué suena mal. Con el plugin podés ser todo lo duro que quieras; con las personas, respeto. [Abrí un issue](https://github.com/Diee1/kick-explorer/issues/new/choose) en castellano, inglés o portugués.

Para ayudar con el código, los textos o los presets, empezá por [CONTRIBUTING.md](CONTRIBUTING.md) (está en inglés, pero podés escribir en castellano).

## Compilarlo

Hacen falta Windows, Visual Studio 2022 o más nuevo con las herramientas de C++, CMake 3.24 o más nuevo, y Node.js 20 o más nuevo para las pruebas.

```
git clone https://github.com/Diee1/kick-explorer
cd kick-explorer
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release -j4
powershell -ExecutionPolicy Bypass -File tools\install_vst3.ps1
```

El primer `cmake` baja JUCE y el SDK de WebView2 de Microsoft. La última línea copia el plugin a la carpeta que leen los DAW, y Windows pide permiso.

En macOS y Linux todavía no lo probó nadie. El sintetizador, en `engine/`, es C++ puro, sin nada de Windows, así que debería poder hacerse, y toda ayuda es bienvenida.

## ¿Cómo se hizo?

Yo decido todo lo que tiene que hacer, escucho, pruebo y se lo mando de vuelta al agente cuando quiero modificar o personalizar algo, o cuando algo no está bien. El código lo escribe un agente de IA (Claude Code), con una regla: medí, no infieras. El sintetizador está dos veces, en C++ para el plugin y en JavaScript para la página, y una prueba controla que los dos hagan el mismo kick. Otras pruebas recorren la interfaz con clics en un navegador de verdad, cargan el plugin terminado como lo haría un DAW y controlan que un proyecto suene igual después de guardarlo y abrirlo.

## ¡Gracias!

- [JUCE](https://juce.com), el framework con el que está hecho el plugin, usado bajo la AGPL-3.0.
- Jezar at Dreampoint, por Freeverb, de donde sale el room.
- Robert Bristow-Johnson, por el *Audio EQ Cookbook*, de donde salen los filtros.
- George Marsaglia, por xorshift, de donde sale el ruido.
- Steinberg, por el SDK de VST3. VST es una marca registrada de Steinberg Media Technologies GmbH.

## Licencia

Copyright (C) 2026 Diee_1.

[AGPL-3.0](LICENSE.md). Los kicks que hagas son tuyos, para cualquier tema, comercial o no. Si distribuís una versión modificada de Kick Explorer, su código también tiene que ser abierto, con la misma licencia.

Hecho por [Diee_1](https://github.com/Diee1) en Mar del Plata, Argentina.
