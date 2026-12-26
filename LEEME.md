# CYBER REVERB

Plugin de reverberación estéreo VST3 (Windows 10/11, 64 bits) hecho con C++, JUCE 8.0.18 y CMake.

## Compilar con GitHub Actions

### 1. Extraer el ZIP
Clic derecho en `CYBER_REVERB_PROYECTO.zip` > **Extraer todo**. Aparece la carpeta `CYBER_REVERB`.

### 2. Crear el repositorio
Entra en https://github.com, pulsa **+** > **New repository**, pon un nombre (por ejemplo `cyber-reverb`),
elige Public o Private y pulsa **Create repository**.

### 3. Subir los archivos
1. En el repositorio vacío pulsa el enlace **uploading an existing file**.
2. Abre la carpeta `CYBER_REVERB`, selecciona **todo su contenido** (Ctrl+A) y arrástralo al navegador.
   Sube el contenido, no la carpeta: `CMakeLists.txt` debe quedar en la raíz del repositorio.
3. Pulsa **Commit changes**.

Comprueba que existe `.github/workflows/build-windows.yml`. Si no se subió: **Add file > Create new file**,
escribe como nombre `.github/workflows/build-windows.yml`, pega el contenido del archivo (ábrelo con el
Bloc de notas) y pulsa **Commit changes**.

### 4. Abrir Actions
Pestaña **Actions** del repositorio. Si GitHub pide habilitar los workflows, acéptalo.

### 5. Ejecutar la compilación
Arranca sola al subir los archivos. Para lanzarla a mano: **Compilar CYBER REVERB (Windows VST3)** >
**Run workflow** > **Run workflow**. La compilación puede tardar un buen rato.

### 6. Saber si ha terminado bien
- Círculo verde con marca: correcto. El paso *Verificar el VST3* muestra `OK: VST3 x64 generado`.
- Cruz roja: falló. Abre el trabajo, despliega el paso en rojo y copia las líneas que contengan `error`.

### 7. Descargar el Artifact
Entra en la ejecución correcta y, abajo, en **Artifacts**, descarga `CYBER_REVERB_VST3_Windows_x64`
(hay que haber iniciado sesión; caduca a los 30 días).

### 8. Extraer el VST3
**Extraer todo**. Obtendrás la carpeta `CYBER REVERB.vst3` (en Windows un VST3 es una carpeta: no la
desmontes), `instalar_plugin.bat` y este LEEME.

### 9. Instalar en Windows
Cierra REAPER. Clic derecho en `instalar_plugin.bat` > **Ejecutar como administrador**.
A mano: copia la carpeta `CYBER REVERB.vst3` completa a `C:\Program Files\Common Files\VST3\`.

### 10. Detectarlo en REAPER
1. Usa REAPER de 64 bits.
2. **Options > Preferences > Plug-ins > VST**.
3. Comprueba que las rutas incluyen `C:\Program Files\Common Files\VST3`.
4. Pulsa **Re-scan** (o *Clear cache/re-scan*).
5. En una pista, pulsa **FX** y busca **CYBER REVERB**.

## Compilar en tu PC (opcional)
Necesitas Windows 10/11, **Visual Studio 2022** (carga de trabajo *Desarrollo para el escritorio con C++*),
**CMake 3.22+** en el PATH e Internet la primera vez. Doble clic en `compilar_windows.bat`.
El resultado queda en `build\CyberReverb_artefacts\Release\VST3\`. Para instalarlo, copia esa carpeta
`CYBER REVERB.vst3` junto a `instalar_plugin.bat` y ejecútalo como administrador.
Usa una ruta corta (por ejemplo `C:\dev\CYBER_REVERB`) para evitar el límite de longitud de Windows.

## Uso
- **Knobs:** arrastra o usa la rueda. Doble clic devuelve el valor inicial. Ctrl al arrastrar: ajuste fino.
- **Preset:** flechas para navegar, clic en el nombre para ver la lista.
- **Disquete / carpeta:** guardar y cargar presets propios (`.crpreset`). Los guardados en
  `Documentos\CYBER REVERB\Presets` aparecen en la lista.
- **Tamaño de ventana:** arrastra la esquina inferior derecha.
- **En un envío (bus de efectos):** pon MIX al 100 %.

### Gate Reverb (batería años 80)
La señal de entrada abre la puerta cuando supera **THRESH**; la cola se mantiene durante **HOLD** después
del último golpe y se corta a lo largo de **RELEASE**. Si no se abre, baja THRESH. Para un corte más seco,
usa RELEASE entre 30 y 100 ms (presets *Retro Snare* o *Phil Collins Style*).

## Estructura
- `Source/ReverbEngine.*` motor: pre-delay, difusión, red de 8 retardos, filtros, gate y mezcla.
- `Source/PluginProcessor.*` parámetros, automatización y guardado del estado.
- `Source/PluginEditor.*`, `Source/UIComponents.*` interfaz.
- `Source/PresetManager.*` presets de fábrica (carpeta `Presets/`) y de usuario.
- `Assets/background.png` fondo creado a partir del diseño de referencia.

## Licencia de JUCE
JUCE se usa bajo AGPLv3 o licencia comercial. Si vas a distribuir el plugin sin publicar el código,
revisa las condiciones en https://juce.com.
