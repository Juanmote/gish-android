# Gish para Android — Ported by Juanmote

Port de **Gish** a Android moderno (64 bits, Android 7 a 15+), basado en el motor libre
[Free Gish](https://github.com/freegish/freegish) (GPLv2).

**La APK no incluye el juego.** Necesitas tu propia copia de Gish para PC (Steam, GOG…).
La primera vez que abres la app eliges la carpeta del juego (o un `.zip` de ella) y se copia
una sola vez al almacenamiento de la app (unos 200 MB).

*English below.*

## Cómo instalarlo
1. Descarga `Gish-Launcher-arm64.apk` de [Releases](../../releases) e instálala.
2. Copia a tu dispositivo la carpeta de Gish de tu PC (en Steam: clic derecho en Gish →
   Administrar → Ver archivos locales). Debe tener dentro `animation`, `level`, `music`,
   `sound`, `texture`, `tile01`…`tile07`. También vale un `.zip` de esa carpeta.
3. Abre la app, pulsa **Elegir la carpeta del juego** (o **Elegir un archivo .zip**) y espera a que termine.

## Qué trae
- Los 5 mundos de la historia, jefes, Versus y los niveles extra (The Lost Levels, Mechanica,
  Sub-conscious, The Pyramid, The Airship, The Dungeon y niveles sueltos).
- Mandos físicos (hasta 4, uno por jugador en Versus y cooperativo) con botones configurables.
- Controles táctiles (automáticos, siempre o nunca; opacidad y tamaño ajustables).
- Vibración (al recibir daño, al saltar y al caer o golpear en modo pesado) en el dispositivo y en los mandos.
- Filtros de imagen (Suave, Scanlines, CRT, CRT curvo, LCD) y paletas de color.
- Trucos: vidas infinitas, invulnerable, elegir mundo y nivel.
- Idiomas: inglés, castellano, portugués e italiano (también las viñetas de la historia).

## Compilar
Requisitos: Android SDK con `build-tools;36.1.0`, `platforms;android-36`, `ndk;28.2.13676358`,
`cmake;3.22.1` (en `/opt/android-sdk`) y Java 17+. No usa Gradle.

```sh
tools/get_deps.sh                          # SDL2, OpenAL Soft, Ogg/Vorbis, libpng, GL4ES en ./deps
ANDROID_HOME=/opt/android-sdk tools/build_native.sh
RES=res_gish PACKS=none STORYFIX=1 PKG=com.juanmote.gish.launcher OUTAPK=Gish-Launcher-arm64.apk bash build_apk.sh
bash build_apk.sh                          # opcional: Free Gish con sus datos libres (datapacks/freegish)
```

La clave de firma no está en el repositorio: si no existe `freegish.keystore`, `build_apk.sh` crea una
nueva (así que tu APK no se instalará encima de las publicadas en Releases).

## Contenido
- `native/` — motor Free Gish con los cambios para Android (`GISH_ANDROID`) y el código del port
  (`android_glue.c`, `android_extras.c`, `android_assets.c`).
- `java/` — pantalla de inicio e importación de archivos (`UnpackActivity`, `GameImport`) y actividad SDL2.
- `storyfix/` — capas con solo el texto traducido de las viñetas; el motor las pinta encima de las imágenes
  originales de cada jugador.
- `datapacks/freegish/` — datos libres de Free Gish (CC-BY-SA 3.0; música con su propia licencia).
- `tools/` — dependencias, compilación nativa, pruebas en PC (`host-test/`), generador de traducciones.

## Licencia
Código bajo GPLv2 (ver `LICENSE`), como Free Gish. Gish es © Cryptic Sea / Chronic Logic: este repositorio
no contiene ningún archivo del juego original. Compra el juego para jugar.

---

## English

Android port (arm64, Android 7–15+) of **Gish**, based on the open-source Free Gish engine (GPLv2).
**The APK does not include the game**: you need your own copy of Gish for PC (Steam, GOG…).
Install `Gish-Launcher-arm64.apk` from Releases, copy your Gish folder (the one containing `animation`,
`level`, `music`, `sound`, `texture`, `tile01`…`tile07`) or a `.zip` of it to the device, open the app and
choose it. It is copied once (about 200 MB).

Features: all 5 story worlds and the extra levels, gamepads (up to 4, configurable buttons), touch controls,
vibration, picture filters, cheats, and English / Spanish / Portuguese / Italian (including the story pictures).
