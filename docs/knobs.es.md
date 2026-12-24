# Todas las perillas

Con esta lista se escriben las recetas. Una receta es texto: **Copiar** la deja en el portapapeles y **Pegar** la aplica.

```json
{ "kickexplorer": 1, "name": "Mi kick", "params": { "dec": 400, "cut": 330, "g_lev": 4 } }
```

- Lo que la receta no nombra va a su valor **Neutro**. Para cambiar una sola cosa, partí de una receta completa.
- Un valor fuera del rango se lleva al extremo más cercano.
- Interruptores: 1 es prendido y 0, apagado.
- Los presets nunca cambian la key. Una receta pegada sí, si la trae.
- Lo que tiene candado no se mueve.
- Los números van con punto, como en el ejemplo.

Cómo se arma el sonido, paso a paso: [`engine/KXSynth.cpp`](../engine/KXSynth.cpp). Cuál mover según lo que querés escuchar: [la guía](guide.es.md).

## Golpe (interruptor: `g_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `g_lev` | Nivel | -60 a 30 dB | -60 | -1.1 | El «tac» de los primeros milisegundos, como un nudillo en la madera. Si no se nota, bajá Punch: el arranque ya está lleno. |
| `g_f` | Tono | 150 a 5000 Hz | 1000 | 1007 | La nota del tac. Más abajo suena a tabla gruesa; más arriba, a palito. |
| `g_n` | Resonancias | 1 a 4 | 3 | 4 | Con una suena a bip; con tres o cuatro, a objeto de verdad. |
| `g_spr` | Separación | 1.05 a 3 × | 1.6 | 1.6 | Juntas suenan a tambor; separadas, a algo más metálico. |
| `g_tilt` | Graves / agudos | -100 a 100 % | -30 | -30 | Qué resonancias pesan más: las graves (madera) o las agudas (filo). |
| `g_dec` | Largo | 1 a 80 ms | 10 | 10 | Corto es un golpe seco; largo empieza a sonar a nota. |
| `g_damp` | Agudos mueren antes | 0 a 2 | 1 | 1 | En la madera de verdad los agudos mueren primero. En cero suena más a metal. |
| `g_noise` | Ruido | 0 a 100 % | 30 | 30 | De un tono limpio (toc) a puro ruido (chss). |
| `g_q` | Foco del ruido | 1 a 40 | 8 | 8 | Alto silba en la nota; bajo es más aire. |
| `g_bend` | Caída de tono | 0 a 24 st | 4 | 4 | Cuántos semitonos cae apenas empieza: la sensación de impacto. |
| `g_bt` | Tiempo de la caída | 0.2 a 30 ms | 2 | 2 | Cuánto tarda esa caída. Más corta, más seco. |
| `g_att` | Ataque | 0 a 5 ms | 0.1 | 0.1 | En cero entra de golpe; un poquito más lo redondea. |
| `g_sat` | Dureza | 0 a 30 dB | 0 | 0 | Satura solo el tac, sin tocar el cuerpo. |
| `g_tune` | Afinación | 0 Libre, 1 A la escala | 1 | 1 | A la escala: con una key elegida, cada resonancia cae en una nota de la escala. |
| `g_pre` | Satura con el cuerpo | 0 No, 1 Sí | 0 | 0 | No: pasa limpio por encima del cuerpo. Sí: va por la misma saturación y queda más pegado. |

## Click (interruptor: `c_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `click` | Nivel | -60 a 30 dB | -24 | 5.4 | Una ráfaga corta de ruido: aire y borde para el ataque. |
| `cdur` | Largo | 0.2 a 150 ms | 3 | 50 | Corto es un click; largo, un soplido. |
| `cflt` | Filtro | 0 Pasabanda, 1 Altos + bajos | 0 | 0 | Pasabanda: el ruido se junta alrededor de un tono. Altos + bajos: elegís desde dónde hasta dónde. |
| `ctone` | Tono | 100 a 16000 Hz | 4000 | 523 | Dónde está el ruido. Grave engorda, agudo da brillo. Con key va a la nota de la escala más cercana. |
| `cq` | Foco | 0.3 a 30 | 0.7 | 1.46 | Alto suena a nota; bajo, a aire. |
| `nhp` | Desde | 50 a 16000 Hz | 1000 | 200 | Saca el ruido que está por debajo de esta frecuencia. |
| `nlp` | Hasta | 200 a 20000 Hz | 16000 | 1000 | Saca el ruido que está por encima de esta frecuencia. |

## Tick (interruptor: `ton`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `tlev` | Nivel | -60 a 24 dB | -60 | -60 | Un bip afinado y cortísimo que define el ataque. |
| `tfreq` | Tono | 200 a 8000 Hz | 2500 | 500 | La nota del bip. Con key va a la tónica más cercana. |
| `tdur` | Largo | 0.3 a 40 ms | 2 | 8 | Cuánto tarda en apagarse. |
| `tsq` | Forma | 0 a 100 % | 0 | 100 | De seno (redondo) a cuadrada (áspera). |
| `tsw` | Barrido | 1 a 4 × | 1 | 1 | Cuánto más agudo arranca antes de caer a su nota. |

## Punch (interruptor: `p_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `plev` | Fuerza | 0 a 36 dB | 0 | 14.2 | Empuja el arranque por encima del resto. Con mucha saturación se aplasta. |
| `pdur` | Largo | 0.2 a 80 ms | 3 | 18.8 | Cuánto dura el empujón. |

## Tono

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `end` | Nota final | 30 a 120 Hz | 50 | 49 | La nota en la que se asienta el kick. |
| `start` | Tono inicial | 40 a 2000 Hz | 300 | 268 | Desde dónde arranca el barrido. Más alto, más «piu»; más bajo, más redondo. |
| `t1` | Caída rápida | 0.5 a 100 ms | 8 | 31.9 | La primera caída del tono: le da forma al ataque. |
| `t2` | Caída lenta | 5 a 600 ms | 60 | 47 | La segunda caída: le da cuerpo al «tuc». |
| `mix` | Peso de la rápida | 0 a 100 % | 40 | 34 | Cómo se reparten el barrido las dos caídas: más alto, más hace la rápida. |
| `trans` | Transponer | -12 a 12 st | 0 | 0 | Sube o baja el kick entero, en semitonos. |
| `phase` | Fase inicial | 0 a 180 ° | 0 | 19 | En qué punto de la onda arranca: cambia el primer empujón del parlante. |

## Volumen

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `att` | Ataque | 0 a 80 ms | 0.5 | 20 | Cómo entra el cuerpo. Con unos 20 ms le deja lugar al golpe. |
| `hold` | Sostén | 0 a 1000 ms | 100 | 0 | Cuánto se queda a todo volumen antes de caer. |
| `dec` | Caída | 10 a 2000 ms | 400 | 604 | Cuánto dura el cuerpo. Es lo que más choca con el bajo. |
| `curve` | Curva | 0.2 a 8 × | 1 | 3.02 | Alta cae enseguida; baja sostiene y se cae al final. |
| `cut` | Corte | 0 a 2000 ms | 0 | 776 | Termina el kick en seco en ese punto, para dejarle lugar al bajo. En cero no corta. |

## Saturación (interruptor: `s_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `drive` | Cantidad | 0 a 36 dB | 6 | 2.1 | Más armónicos y densidad: se escucha más fuerte sin subir el pico. |
| `dtype` | Tipo | 0 Suave, 1 Dura, 2 Plegado | 0 | 1 | Suave redondea la onda, Dura la recorta y Plegado dobla las puntas para adentro. |
| `asym` | Asimetría | -100 a 100 % | 0 | 0 | Suma armónicos pares: un timbre más cálido. |
| `grit` | Textura | 0 a 100 % | 0 | 100 | Satura la nota antes del volumen: el color acompaña toda la caída. |
| `gdrive` | Dureza de la textura | 0 a 36 dB | 12 | 0 | Con cuánta fuerza muerde la textura. |

## Filtros (interruptor: `f_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `hp` | Pasa altos | 10 a 300 Hz | 20 | 10 | Saca graves que ocupan volumen y no se escuchan. |
| `lp` | Pasa bajos | 200 a 20000 Hz | 16000 | 20000 | Bajalo para un kick más oscuro. |

## Room (interruptor: `r_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `room` | Cantidad | 0 a 100 % | 0 | 2 | Un ambiente corto en estéreo; el sub queda mono. Con 2 o 3 % suele alcanzar. |
| `rtime` | Tiempo | 50 a 2000 ms | 400 | 2000 | Cuánto queda sonando el ambiente. |
| `rsize` | Tamaño | 30 a 150 % | 70 | 150 | Chico suena a caja; grande, a sala. |
| `rtone` | Brillo | 500 a 16000 Hz | 5000 | 16000 | Qué tan brillante es el ambiente. |
| `rtune` | Resonancias | 0 Libres, 1 Afinadas | 0 | 0 | Afinadas: el ambiente resuena en notas de la escala. |

## Cola (interruptor: `cl_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `cl_lev` | Nivel | -60 a 12 dB | -60 | -60 | El sub que queda después del cuerpo. Es lo primero que choca con el bajo. |
| `cl_from` | Entra a los | 0 a 400 ms | 60 | 60 | Cuándo entra, contando desde el golpe. |
| `cl_xf` | Fundido de entrada | 1 a 200 ms | 30 | 30 | Qué tan suave entra. |
| `cl_hold` | Sostén | 0 a 1000 ms | 120 | 120 | Cuánto se queda a todo volumen antes de caer. |
| `cl_dec` | Caída | 10 a 2000 ms | 300 | 300 | Cuánto tarda en apagarse. |
| `cl_curve` | Curva | 0.2 a 8 × | 2 | 2 | Alta cae enseguida; baja sostiene y se cae al final. |
| `cl_hp` | Pasa altos | 10 a 150 Hz | 10 | 10 | Afina el sub para que no pelee con el bajo. |
| `cl_sat` | Saturación | 0 a 24 dB | 0 | 0 | Suma armónicos, así la cola también se escucha en parlantes chicos. |

## Clipper (interruptor: `m_on`)

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `m_clip` | Cantidad | 0 a 24 dB | 0 | 1.6 | Recorta los picos de todo el kick: más fuerte y más compacto. |
| `m_ctype` | Tipo | 0 Suave, 1 Duro | 0 | 1 | Suave redondea los picos; Duro los corta al ras. |

## Key y salida

| ID | Perilla | Rango | Neutro | Diee Kick | Qué se escucha |
|---|---|---|---|---|---|
| `key` | Key | 0 Libre, 1 Do, 2 Do#, 3 Re, 4 Re#, 5 Mi, 6 Fa, 7 Fa#, 8 Sol, 9 Sol#, 10 La, 11 La#, 12 Si | 0 | 6 | La nota de tu tema. Todo lo que suena a nota se acomoda solo. |
| `kmode` | Modo | 0 Menor, 1 Mayor | 0 | 0 | La escala que siguen el golpe, el click y el room. |
| `ktgt` | Afinar a | 0 Tónica, 1 Quinta | 0 | 0 | La quinta sirve cuando la tónica queda muy aguda. |
| `koct` | Octava | -1 a 1 | 0 | 0 | Sube o baja el kick entero una octava. |
| `mon` | Escuchar | 0 Todo, 1 Golpe, 2 Cuerpo, 3 Cola | 0 | 0 | Una parte sola, con su nivel en la mezcla (click, tick y punch van con el cuerpo). El WAV sale como lo escuchás. |
