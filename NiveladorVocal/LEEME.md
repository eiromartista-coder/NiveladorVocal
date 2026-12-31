# Nivelador Vocal RMS (VST3)

## Compilar (Windows + FL Studio)
Necesitas Visual Studio 2022 con "Desarrollo para el escritorio con C++" y JUCE 8.

**Opción A, Projucer:** abre `NiveladorVocal.jucer`, revisa las rutas de módulos
(Global Paths), pulsa "Save and Open in IDE" y compila en **Release x64** la
solución (o el proyecto VST3).

**Opción B, CMake** (en esta carpeta):

    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

## Instalar
Copia la carpeta `Nivelador Vocal.vst3` a `C:\Program Files\Common Files\VST3\`.
En FL Studio: Options > Manage plugins > Find installed plugins.

## Uso
- Ponlo primero en la cadena de la voz (después de quitar ruido, antes del compresor).
- Con "Referencia = 1a vocal" activado, la primera vocal fija el objetivo y la
  perilla RMS Objetivo queda desactivada. Para fijar -15 tú, desactívalo.
- "Nueva referencia" vuelve a tomar la siguiente vocal como referencia.
  La referencia se guarda con tu proyecto.
- Velocidad 1x = Attack 10 ms / Release 200 ms.
- Sensibilidad: súbela si se salta vocales, bájala si reacciona a ruidos o respiraciones.

## Aguja
Verde = objetivo. Roja = RMS real de la última vocal ya corregida. Deben coincidir;
si no, la vocal necesitaba más de ±18 dB.

## Límites
- Latencia de 300 ms (FL la compensa). No sirve para monitorear en vivo al grabar.
- Cada vocal se mide en sus primeros 100 ms: si una nota larga crece o cae después,
  eso se conserva.
- En canto muy ligado, la rampa entre vocales se acorta y puede notarse más;
  dos vocales sin ninguna caída de volumen cuentan como una.
- Es "detección de voz sonora", no reconoce fonemas: una "m" o "n" larga puede contar.
- Si una vocal subida recorta, baja el nivel después del plugin.

## Prueba del motor (sin JUCE)
    g++ -std=c++17 -O2 Test/test_leveler.cpp -o prueba && ./prueba
