# AfroBass — Sintetizador de Bajos para Maschine (Mac 2013 / Intel)

Sintetizador monofónico de bajos diseñado para **Kuduro, Afro House, Amapiano (Log Drum) y 808**, con **8 parámetros** mapeados para encajar directamente en los **8 knobs físicos de la Maschine MK1**.

## Controles (1 a 1 con los 8 encoders de Maschine MK1)

1. **Sub** (`0–100%`): Peso sub-grave puro.
2. **Punch** (`0–100%`): Golpe inicial / caída de pitch tipo Log Drum y 808.
3. **FM Grit** (`0–100%`): Modulación FM para darle carácter de madera o rugido metálico.
4. **Cutoff** (`60 Hz – 12 kHz`): Filtro pasa-bajos analógico de 24dB/oct.
5. **Resonance** (`0–90%`): Resonancia del filtro.
6. **Decay** (`60 ms – 2500 ms`): Duración de la nota.
7. **Drive** (`0–100%`): Saturación cálida tipo cinta/tubo.
8. **Glide** (`0–300 ms`): Deslizamiento (*portamento*) entre notas.

Incluye 4 presets de fábrica: **Log Drum (Afro/Amapiano)**, **Kuduro 808 Punch**, **Deep Afro Sub** y **Acid FM Growl**.

---

## Cómo compilarlo e instalarlo en tu Mac (2013 / Intel)

### Opción 1: Compilar directo en tu Mac
Requisitos en tu Mac: **Xcode Command Line Tools** (`xcode-select --install`), **CMake** (`brew install cmake`) y **Git**.

```bash
cd afrobass-plugin
chmod +x build_mac.sh
./build_mac.sh
```

El script compila automáticamente el plugin para arquitectura `x86_64` (compatible desde macOS 10.13 en adelante) y lo copia en:
* `~/Library/Audio/Plug-Ins/Components/AfroBass.component` (**Audio Unit** — compatible con todas las versiones de Maschine en Mac)
* `~/Library/Audio/Plug-Ins/VST3/AfroBass.vst3` (**VST3** — compatible con Maschine 2.15+)

### Opción 2: Sin instalar compiladores en tu Mac (GitHub Actions)
Si subes la carpeta `afrobass-plugin` como repositorio a tu GitHub, el archivo `.github/workflows/build-macos.yml` compila el plugin automáticamente en servidores Mac y te genera un `.zip` llamado **`AfroBass-macOS-Intel`** en la pestaña **Actions**.
Solo descomprímelo en tu Mac y copia:
* `AfroBass.component` → `~/Library/Audio/Plug-Ins/Components/`
* `AfroBass.vst3` → `~/Library/Audio/Plug-Ins/VST3/`

*(Si macOS bloquea el plugin la primera vez por no estar firmado con cuenta Apple Developer, abre la Terminal en tu Mac y ejecuta:*
`xattr -cr ~/Library/Audio/Plug-Ins/Components/AfroBass.component ~/Library/Audio/Plug-Ins/VST3/AfroBass.vst3`
*)*

---

## Cómo usarlo con tu Maschine MK1

1. Abre **Maschine** en tu Mac.
2. Ve a **Preferences → Plug-ins → Manager** y haz clic en **Rescan**.
3. En un **Sound** vacío, carga el instrumento **AfroviceAudio → AfroBass** (puedes elegir la versión **AU** si tu Maschine es antiguo, o **VST3**).
4. En Maschine, los 8 parámetros aparecerán en la página de control del plugin listos para moverlos desde las **8 perillas físicas de tu Maschine MK1**, y podrás tocar las líneas de bajo directamente desde los **16 pads** en modo **Keyboard**.
