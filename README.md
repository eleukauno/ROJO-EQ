# ROJO EQ (111)


**Novedad:** ventana escalable. Arrastrá la esquina de abajo a la derecha (60 % a 200 %); el tamaño se guarda con el proyecto.

EQ clase A al estilo de los módulos de consola británica de los 70, con selectores de frecuencia por pasos y color de transformador. Para FL Studio, Ableton y cualquier DAW con VST3 o AU.

## Descargar

- **Windows:** https://github.com/eleukauno/ROJO-EQ/raw/main/descargas/ROJO-EQ-Windows.zip
- **Mac:** https://github.com/eleukauno/ROJO-EQ/raw/main/descargas/ROJO-EQ-macOS.zip

Se actualizan solos cada vez que se compila una versión nueva.

## Controles

| Sección | Controles |
|---|---|
| **Filtro** | High Pass de 18 dB/oct: OFF, 50, 80, 160, 300 Hz |
| **Graves** | Shelf en OFF, 35, 60, 110, 220 Hz, ±16 dB, con el "bump" clásico arriba de la frecuencia |
| **Medios** | Campana en 360 Hz, 700 Hz, 1.6, 3.2, 4.8, 7.2 kHz, ±18 dB. **HI-Q** la hace más angosta |
| **Agudos** | Shelf fijo en 12 kHz, ±16 dB |
| **Salida** | Output ±12 dB, EQ IN, FASE y **TRAFO** (color del transformador clase A) |

Presets: Voz (cuerpo y aire, rap, R&B), Kick, Snare, 808/Bajo, Guitarra acústica, Bus de batería, Master.

## Instalar

- **Windows:** copiá `ROJO-EQ.vst3` a `C:\Program Files\Common Files\VST3`
- **Mac:** `ROJO-EQ.vst3` → `/Library/Audio/Plug-Ins/VST3` y `ROJO-EQ.component` → `/Library/Audio/Plug-Ins/Components`

Después reescaneá los plugins en el DAW.

## Compilar a mano

```
cmake -B build
cmake --build build --config Release
```
