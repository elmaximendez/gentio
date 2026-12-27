# Gentío

Una voz entra, sale una multitud. Efecto de voz (VST3 y AU) con 2 a 60 clones, cada uno con su nota, garganta, atraso, vibrato, color y lugar.

## Uso

Va en la pista de la voz: una sola voz, seca (sin reverb ni delay antes). Los presets están en el botón del centro; **Guardar** agrega los tuyos. En los modos Terceras, Acorde, Acorde abierto y Segunda voz abajo hay que elegir tonalidad, o tocar **Usar … detectada en la voz** después de unos segundos de canto.

El plugin atrasa 100 ms y se lo informa al DAW, que lo compensa. Sirve para mezclar, no para monitorear mientras se graba.

## Licencia de uso

Sin activar, Gentío funciona como demo: cada 45 segundos el coro se calla 5 y queda la voz sola. Se activa desde el pie de la ventana con la clave que entrega Gumroad; se conecta una sola vez y después anda sin internet. Una clave vale para 3 equipos (`source/Licencia.h`), y cada activación suma un uso en Gumroad. Para liberarle un equipo a alguien, se le baja ese contador desde la venta en Gumroad.

El código del producto que está en `Licencia.h` es público, no un secreto. Ninguna credencial de Gumroad va en este repositorio. Con `productoGumroad` vacío, el plugin funciona completo.

## Código

- `source/Datos.h`: controles, modos de notas y presets. Única fuente para el plugin y la página.
- `source/Motor.h`: todo el procesamiento, sin dependencias.
- `source/Procesador.*`, `source/Editor.*`: el plugin (JUCE 9.0.7).
- `source/Licencia.*`, `source/PanelLicencia.*`: activación y su pantalla.
- `web/`: la página de prueba. Usa el mismo motor, compilado a WebAssembly.
- `tests/Pruebas.cpp`: afinación, latencia, nivel y CPU de cada preset. `tests/Banco.cpp`: el plugin completo sin DAW, con capturas. `tests/Licencias.cpp`: activación con un Gumroad simulado.

## Compilar

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

GitHub Actions compila Mac, Windows y Linux en cada push. Los binarios no están firmados: en Mac puede hacer falta `xattr -dr com.apple.quarantine Gentio.vst3`.

La página se regenera así:

```bash
./build/Pruebas json > web/datos.js
pip install ziglang
python3 -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -std=c++20 -O3 -msimd128 -fno-exceptions -Wl,--strip-all web/puente.cpp -o web/motor.wasm
(echo -n "const MOTOR_WASM = '"; base64 -w0 web/motor.wasm; echo "';") > web/motor.js
```

## Licencias

JUCE se usa bajo AGPLv3 o licencia comercial; para vender Gentío con código cerrado hace falta la comercial. La letra Space Grotesk es OFL (`recursos/SpaceGrotesk-OFL.txt`).
