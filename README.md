# Configuración ZMK de Rolio

Configuración de firmware ZMK para un teclado dividido Sofle construido con
nice!nano v2.0. Incluye una pantalla Vista508 en la mitad izquierda y un
trackpad Azoteq TPS43/TPS65 en la mitad derecha.

![Mapa de teclas](./keymap.svg)

## Componentes

- **Teclado:** Sofle split con fuente de configuración
  `config/boards/shields/sofle`.
- **Controlador:** nice!nano v2.0.
- **Pantalla:** Vista508 de 144 × 168 píxeles, conectada por SPI.
- **Trackpad:** Azoteq TPS43/TPS65, conectado por I2C a la mitad derecha.
- **Firmware:** ZMK, compilado con GitHub Actions.

El artefacto generado para cada mitad contiene el firmware `.uf2` correspondiente.
El nombre del teclado configurado es `Sofle_RGB`.

## Mapa de teclas

El mapa activo se encuentra en [`config/sofle.keymap`](config/sofle.keymap).

| Capa | Código | Uso |
|---|---:|---|
| Principal | `0` | QWERTY |
| Workman | `1` | Diseño alternativo |
| Números y símbolos | `2` | Funciones, símbolos y puntuación |
| Navegación | `3` | Teclas de flecha y teclado numérico |
| Ajustes | `4` | Bluetooth, salida USB/BLE, ZMK Studio y apagado |

En la fila de pulgares:

- Las teclas de la derecha mantienen temporalmente activas las capas 2, 3 y 4.
- `&tog 1` cambia entre QWERTY y Workman.
- `&studio_unlock` permite iniciar ZMK Studio desde la capa de ajustes.
- El tap-dance de Mayús puede activar Mayús con un toque o Bloq Mayús con dos.

La imagen de arriba y [`keymap.svg`](keymap.svg) se generan automáticamente
después de modificar el mapa o la configuración de dibujo.

## Vista508

La mitad izquierda combina el shield Vista508 con el Sofle. La pantalla muestra
estado de batería, conexión y actividad de escritura mediante un widget LVGL
personalizado.

La configuración SPI y el controlador están en
[`config/boards/shields/vista508`](config/boards/shields/vista508). Consulta su
[documentación específica](config/boards/shields/vista508/README.md) para conocer
el cableado y cómo desactivar el widget personalizado.

## Trackpad

La mitad derecha habilita el controlador Azoteq TPS43/TPS65 y envía los eventos
de puntero al controlador central mediante ZMK split input.

La configuración incluye:

- Clic izquierdo y derecho.
- Pulsación con dos dedos y pulsación prolongada.
- Desplazamiento vertical.
- Sensibilidad ajustable.
- Envío de entrada desde la mitad periférica.

## Compilar el firmware

Cada cambio enviado a GitHub ejecuta el workflow reutilizable de ZMK definido en
[`.github/workflows/build.yml`](.github/workflows/build.yml). Los archivos
compilados están disponibles como artefactos de la ejecución de Actions:

- `nice_sofle_left_vista508`
- `nice_sofle_right_touchpad`
- `settings_reset`

También puedes iniciar una compilación manual desde la pestaña **Actions** con
**Run workflow**.

### Compilación local

ZMK recomienda trabajar mediante el entorno de West. Desde una copia local del
repositorio, prepara primero un workspace de ZMK y después enlaza esta carpeta
como configuración de usuario.

Las revisiones externas utilizadas por esta configuración están fijadas en
[`config/west.yml`](config/west.yml):

- ZMK.
- `zmk-nice-oled`.
- `zmk_driver_azoteq`.

Consulta la documentación oficial de ZMK para tu sistema operativo y el flujo
de compilación de user configuration.

## Instalar el firmware

1. Conecta la mitad con un cable USB.
2. Abre el volumen o unidad USB que presenta el controlador después de entrar
   en modo de arranque.
3. Copia el `.uf2` correspondiente a esa mitad en el volumen.
4. Repite el procedimiento con la otra mitad.

Si necesitas borrar los emparejamientos, usa el firmware `settings_reset` en
ambos controladores. Este firmware borra los vínculos Bluetooth con el host y
entre las mitades.

Usa un artefacto `settings_reset` generado después de añadir
[`config/settings_reset.conf`](config/settings_reset.conf). Los artefactos
anteriores se compilaron sin backend NVS y no sirven para borrar esos ajustes.

Después, vuelve a flashear el firmware normal correspondiente en cada mitad.
Enciende ambas mitades cerca una de la otra, primero la central y luego la
periférica. Cuando se reconecten entre sí, elimina/olvida el teclado en Windows
o macOS y emparéjalo de nuevo. Si las mitades no se enlazan, reinícialas casi
al mismo tiempo.

No dejes `settings_reset` instalado: es un firmware temporal y debe reemplazarse
por el firmware normal en ambas mitades.

## Editar la configuración

Modifica los archivos siguientes según la parte que quieras cambiar:

- [`config/sofle.keymap`](config/sofle.keymap): capas y comportamiento de teclas.
- [`config/sofle_left.conf`](config/sofle_left.conf): opciones de la mitad central.
- [`config/sofle_right.conf`](config/sofle_right.conf): opciones del trackpad.
- [`config/settings_reset.conf`](config/settings_reset.conf): almacenamiento
  persistente requerido por el firmware de restablecimiento.
- [`config/boards/shields/sofle`](config/boards/shields/sofle): DTS, pines y
  configuración del Sofle.
- [`build.yaml`](build.yaml): matriz de placas y shields de compilación.
- [`keymap_drawer.config.yaml`](keymap_drawer.config.yaml): nombres mostrados y
  estilo del diagrama.

## Actualizar el diagrama del teclado

El workflow
[Draw Keymap](.github/workflows/draw-keymap.yml) genera
`keymap.yaml` y `keymap.svg` al modificar el keymap o su configuración.

Para generar el diagrama localmente:

```sh
pip install keymap-drawer
keymap -c keymap_drawer.config.yaml parse -z config/sofle.keymap > keymap.yaml
keymap -c keymap_drawer.config.yaml draw \
  --dts-layout config/boards/shields/sofle/sofle-layouts.dtsi \
  keymap.yaml > keymap.svg
```