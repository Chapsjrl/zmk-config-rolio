# Vista508

Vista508 es una pantalla monocromática SPI de bajo consumo y alta frecuencia de
refresco, pensada como reemplazo de los OLED I2C usados normalmente en shields
ZMK.

La configuración de este repositorio usa una pantalla de 144 × 168 píxeles
conectada al controlador nice!nano mediante:

| Señal | Pin |
|---|---:|
| SCK | P0.20 |
| MOSI | P0.17 |
| CS | P0.06 |

También se puede usar con otros controladores compatibles, siempre que se
definan una etiqueta `&nice_view_spi`, MOSI, SCK y CS.

## Configuración incluida

El shield habilita:

- Pantalla ZMK y reporte de batería.
- Widget personalizado de Vista508.
- Memoria LVGL de 32 KiB.
- Profundidad de color monocromática de 1 bit.
- Historial de WPM con diez muestras, una por segundo.

La gráfica limita visualmente los valores superiores a 100 WPM, pero el valor
numérico mostrado no se corta. El shield evita crear un objeto LVGL por cada
segmento de la gráfica.

La configuración de pines y el nodo de pantalla están en
[`vista508.overlay`](vista508.overlay). Las opciones Kconfig están repartidas
entre [`vista508.conf`](vista508.conf) y
[`Kconfig.defconfig`](Kconfig.defconfig).

## Desactivar el widget personalizado

Para usar el widget integrado de ZMK, añade lo siguiente a la configuración
`.conf` de tu lado izquierdo:

```ini
CONFIG_ZMK_DISPLAY_STATUS_SCREEN_BUILT_IN=y
CONFIG_ZMK_LV_FONT_DEFAULT_SMALL_MONTSERRAT_20=y
CONFIG_LV_FONT_DEFAULT_MONTSERRAT_20=y
CONFIG_ZMK_WIDGET_BATTERY_STATUS_SHOW_PERCENTAGE=y
CONFIG_ZMK_WIDGET_WPM_STATUS=y
```

La mitad izquierda puede volver a mostrar el OLED tradicional mediante
`CONFIG_SSD1306=y`; ten en cuenta que no se puede habilitar al mismo tiempo que
Vista508 en esta configuración.

# Attribution

Partes importantes del código de este directorio proceden del código original
`nice!view` de ZMK.

El código original está disponible en
<https://github.com/zmkfirmware/zmk/tree/main/app/boards/shields/nice_view>.

Este repositorio debe conservar la licencia MIT original.
