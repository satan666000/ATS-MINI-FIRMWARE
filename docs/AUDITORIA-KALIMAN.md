# Auditoría KALIMAN · ATS Mini v4

## Hallazgos y cambios

| Archivo | Hallazgo / decisión |
| --- | --- |
| `src/main.cpp` | Detener el temporizador no cancelaba una conversión ADC2 iniciada en otro núcleo. Ahora todas las entradas a Wi-Fi STA desactivan la sesión y esperan el cierre de la conversión. El mutex no abarca FFT, I2C ni red. Las transiciones mantienen MUTE durante la configuración SI4732; la sintonía también silencia hasta la confirmación. Se reutiliza el búfer del ajuste de texto; las cadenas compuestas aún pueden asignar memoria. |
| `InternetInfo.h` | La descarga estaba limitada en bytes, pero el documento JSON retenía campos ajenos. Clima, geolocalización, hora y escalas ahora usan filtros específicos; Kp y flujo se procesan por registro. Se comprobaron muestras oficiales SWPC del formato actual (listas de objetos, no matrices históricas). |
| `HfActivity.h` | El filtro anterior conservaba en heap una fila por spot recibido. Ahora se procesa un objeto a la vez y solo quedan los 12 reportes más recientes. Un error de formato o transporte no reemplaza la caché. |
| `AudioWaterfall.h` | La FFT supone 4 kHz nominales. Las notificaciones pueden agruparse y el cálculo consume tiempo entre cuadros; el pico no es una medida calibrada. No se modificó el DSP sin señales de prueba. |
| `CwDecoder.h` | Detección centrada en 1 kHz y bloques nominales de 6 ms; sensibilidad y velocidad efectiva necesitan señales conocidas. Sin cambios de umbral. |
| `Display.h` | El sprite RGB565 requiere 108 800 bytes, además de estructuras y alineación. La transferencia y los comandos I2C siguen siendo síncronos; la red no dibuja. No se cambian frecuencia de bus, retroiluminación ni variantes sin probar paneles reales. |
| `BandPlan.h` | Referencia de recepción, no verificación normativa regional. No se cambian tablas ni se conecta la recomendación al modo activo. |
| `Languages.h` | La sustitución de frases genera temporales; quedan cadenas y vistas por validar en cada idioma. Se conservan los catálogos. |
| `SSBPatch.h` | Binario intacto. La reutilización del parche y los tiempos efectivos requieren escucha y prueba de transiciones. |
| `KALIMAN-DASHBOARD.html` | Web Serial y mapas dependen de navegador y fuentes externas. El parser acumula líneas y descarta residuos largos; no se verificó la conexión en Windows. Sin cambios de protocolo ni diseño. |
| `KALIMAN-BRIDGE.py` | El puente limita sus historiales y escucha en loopback. FT8/CW dependen de WSJT-X y fldigi; sintaxis comprobada, integración no probada. |
| `CHANGELOG-*.md`, `RECEPTION-TOOLS*.md`, `USB-CONTROL.md` | Historial, guías y contrato USB conservados. No son unidades compiladas ni prueba de que cada función esté validada. |

No se detectó actualización GitHub en el firmware activo. Los archivos históricos subidos, incluido `Ota.cpp`, no forman parte de este build. No se modificaron el pinout, las opciones ni las dependencias.

## Red, concurrencia y validación

Los trabajadores entregan resultados por colas de una posición; el bucle posee estado de interfaz y caché. NTP lo inicia el stack con `configTime`; `clock-http` resuelve la zona, no implementa NTP. Los objetos HTTP/TLS se destruyen antes de publicar resultados y finalizar la tarea. HTTPS lleva User-Agent, redirecciones limitadas y un plazo de lectura del cuerpo. `setInsecure()` cifra pero no autentica al servidor: usar solo para datos públicos. Se conserva el uso de HTTP/1.0 para evitar depender de la decodificación chunked en el stream directo.

La compilación no mide máximos de pila, heap TLS ni latencia de muestreo. Para validar en banco: alternar Wi-Fi con CW y waterfall activos; repetir consultas con pérdida de red; medir mínimos de pila y heap libre en uso prolongado; comprobar chasquidos con auriculares al pasar FM→AM→LSB→USB y sintonizar; comparar frecuencia del pico con un tono conocido y probar ambas variantes de LCD. En Windows, conectar Chrome/Edge y comprobar mapa, serie, WSJT-X y fldigi.

## Revisión incremental

- `src/main.cpp`: una banda sin memoria inicia en su modo y paso base, sin heredar el BFO ni el modo de la anterior. FM y CB normalizan modo y BFO; las memorias ya guardadas conservan su formato. `BAND` por USB no resintoniza la misma banda ni fuerza una escritura inmediata en NVS. El retardo de cierre del squelch empieza de nuevo tras sintonizar.
- `Sync.h`: se descartan las primeras lecturas de calidad tras sintonizar o activar AFC. El indicador sigue siendo de calidad de señal y no afirma enganche. No se modificaron los parámetros DSP ni el binario del parche.
