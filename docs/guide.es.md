# Cómo se arma un kick

[In English](guide.md) · [Todas las perillas](knobs.es.md)

## Las tres partes

**Transiente: los primeros 30 ms.** Es lo que te hace decir «ahí está el kick». Tiene cuatro piezas: el *golpe* (un tac corto, de madera), el *click* (una ráfaga de ruido), el *tick* (un bip afinado, apagado en los presets) y el *punch*, que empuja el arranque por encima del resto.

**Cuerpo: la nota y el peso.** Una onda senoidal que arranca aguda y cae hasta su nota. Esa caída es el «tuc». En el Diee Kick, con la key en Fa, va de 239 Hz a 43,7 Hz, y tarda casi 190 ms en quedar a menos de un semitono de su nota. Por eso el arranque decide tanto del carácter, y el final decide cómo se lleva con el bajo.

**Cola: el sub que queda.** Los tres presets la traen apagada, porque un sub largo y una línea de bajo se pelean por el mismo lugar.

## Decilo y movelo

Los números los medí en el Diee Kick, en Fa. En Rolling y Warehouse el cambio va para el mismo lado, en otra medida.

| Qué querés | Qué mover | Qué hizo |
|---|---|---|
| «Se pelea con el bajo» | **Volumen › Caída** para abajo, o **Curva** para arriba | Caída de 604 a 400 ms: 5 dB menos después de la primera semicorchea, a 130 BPM |
| «Quiero un hueco limpio para el bajo» | **Volumen › Corte**, en la primera línea punteada de la onda | 18 dB menos después de ese punto |
| «Le falta peso» | **Volumen › Sostén** para arriba, o **Curva** para abajo | Sostén de 0 a 100 ms: casi 5 dB más después de la primera semicorchea |
| «El ataque está opaco» | **Click › Tono** para arriba | De 523 a 3000 Hz: 12 dB más arriba de 2 kHz en los primeros 30 ms |
| «Mucho click», «muy brillante» | **Click › Nivel** para abajo, o **Filtros › Pasa bajos** para abajo | Pasa bajos en 1 kHz: 9 dB menos arriba de 2 kHz |
| «Quiero más golpe» | **Golpe › Nivel** para arriba. Si casi no se nota, bajá antes **Punch › Fuerza** a la mitad | El arranque ya estaba lleno. Con la mitad de punch, la misma vuelta del Golpe hace más del doble |
| «En el celu desaparece» | **Tono › Tono inicial** para arriba, o **Saturación › Dureza de la textura** para arriba | Tono inicial de 268 a 500 Hz: 5 dB más arriba de 200 Hz, que es lo que reproduce un parlante chico |
| «Más sucio, más duro» | **Saturación › Dureza de la textura** para arriba, o **Tipo** en Plegado | Dureza de la textura de 0 a 12 dB: más de 5 dB más de armónicos en el cuerpo |
| «Más redondo» | **Tono › Tono inicial** para abajo | De 268 a 150 Hz: 2 dB menos arriba de 200 Hz |
| «Más fuerte» | **Clipper › Cantidad** para arriba | 4 dB más: suena 1,3 dB más fuerte con el mismo pico |
| «Cambié la key y quedó muy agudo» | **Key › Afinar a** en Quinta, u **Octava** para abajo | En Do el kick termina en 65 Hz; afinado a la quinta, en 49 Hz |

Tres costumbres que ayudan:

- **Compará al mismo volumen.** Lo que suena más fuerte siempre parece mejor. Todos los kicks salen con el mismo pico, pero no con el mismo volumen.
- **Poné el candado antes de explorar.** Si el transiente está bien, cerralo y pasá de preset: cambia solo el resto.
- **Escuchá una parte sola** con los botones de *Escuchar*, arriba de la onda, y después volvé al kick entero.

## Pedile un kick a una IA

Una receta es texto, así que la puede escribir cualquier chat de IA. Poné el candado en lo que no quieras perder, apretá **Copiar** y mandale esto con tu receta y [la lista de perillas](knobs.es.md):

> Estoy armando un kick con Kick Explorer, un sintetizador. Abajo te dejo la lista de sus perillas, con los rangos, y mi receta actual. Quiero esto: **(decilo con tus palabras: «más seco», «más madera», «que deje lugar para un bajo rolling a 132 BPM»)**. Devolveme la receta completa, en el mismo formato JSON, cambiando solo lo necesario. Después contame en dos líneas qué moviste y qué tengo que escuchar.

Copiá toda la respuesta y apretá **Pegar**: Kick Explorer encuentra la receta en el texto, y lo que se pase de rango va al valor válido más cercano. Si no te gusta, **Ctrl+Z**.

La IA no puede escuchar tu kick. Sabe qué hace cada perilla, y deciden tus oídos.
