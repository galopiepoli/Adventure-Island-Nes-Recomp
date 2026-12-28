# Adventure Island Classic (Europe) · Análisis del cartucho

El port utiliza **recompilación estática de 6502 a C++17**. El código se traduce localmente desde la ROM aportada por el usuario durante la compilación. Al iniciar, el programa carga los datos y gráficos desde esa misma ROM. Mantiene el modelo de registros, pila, memoria y ciclos de la NES. La organización del código sigue las direcciones del programa original y conserva incluso las instrucciones que se solapan. El resultado es de bajo nivel y se puede estudiar junto con el listado.

## Identificación

| Propiedad | Resultado |
|---|---|
| Archivo | `Adventure Island Classic (Europe).nes`, 65.552 bytes |
| SHA-256 del archivo | `540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11` |
| CRC32 de PRG y CHR sin cabecera | `86867830` |
| Cabecera iNES | `4E 45 53 1A 02 04 31 00 00 00 33 00 00 00 00 00` |
| PRG | 32 KiB fijos, archivo `0x0010–0x800F`, CPU `$8000–$FFFF` |
| CHR | 32 KiB, archivo `0x8010–0x1000F`, cuatro bancos de 8 KiB |
| Placa | Mapper 3, NES-CNROM, mirroring vertical, sin entrenador |
| Región | NES-PAL, confirmada por CRC32 y SHA-1 en la base de datos de Nestopia |
| Vectores | NMI `$B706`, reinicio `$8000`, IRQ/BRK `$B754` |

El byte de región de la cabecera antigua resulta ambiguo. La entrada de [NstDatabase.xml](https://github.com/libretro/nestopia/blob/f7f5868259ded630f4d6a6cb5837d11425b37864/NstDatabase.xml) identifica el contenido de 65.536 bytes como PAL. La huella SHA-1 de esos bytes es `6A8747A4A6F9F0FA35E66ED12F8AD8027911B302`.

## Estructura del programa

| Dirección | Función observada |
|---|---|
| `$8000` | Deshabilita la imagen, espera dos intervalos verticales consultando `$2002`, inicializa la pila y limpia regiones de RAM. |
| `$ADD3–$AE98` | Prepara la portada y desplaza la imagen. La primera pulsación de Start durante el desplazamiento lo adelanta. Otra pulsación con la portada ya fija inicia la partida. |
| `$80D7–$810D` | Bucle principal. Espera al nuevo cuadro, llama a las rutinas de juego, examina los indicadores de transición y procesa la pausa. |
| `$811C`, `$815B–$816D` | Descuenta vidas en `$3F`. El avance aumenta la ronda en `$38` y, tras cuatro rondas, el área en `$37`. |
| `$81E3` | Detecta Start con la máscara `$10` de `$0F`. Espera una nueva pulsación para reanudar. |
| `$8DC9`, `$92AB`, `$92B4` | Selecciona rutinas mediante tablas de direcciones y retornos construidos en la pila. |
| `$B706–$B754` | Interrupción vertical. Copia sprites desde `$0700` por DMA a través de `$4014`, actualiza los registros de vídeo y llama a las rutinas de audio. |
| `$B755` | Coordina el cuadro con el indicador `$0B` y llama a la lectura del mando. |
| `$B810–$B81F` | Selecciona el banco gráfico. Lee el valor de `$B865+X` y lo escribe en la misma dirección para evitar un conflicto en el bus. |
| `$BB13–$BB6C` | Calcula `área × 4 + ronda` con índices desde cero, guarda el resultado en `$51` y toma el punto de control de `$39`. |
| `$C301` | Dibuja grupos de sprites. Dos tablas separan bytes bajos y altos de las direcciones de retorno. |
| `$C506–$C52B` | Envía el pulso en `$4016`, lee ocho bits por mando y los reúne en `$08` y `$09`. |
| `$C681`, `$C8BE` | Actualizan efectos y secuencias musicales. Los canales se sintetizan con el modelo de APU. |

## Del binario al C++

1. [El traductor](tools/translate.py) valida el archivo, separa PRG y CHR y sigue el flujo desde los tres vectores. Resuelve llamadas, saltos y ramas, además de las tablas indirectas identificadas en el análisis. Las entradas usadas con `RTS` guardan el destino menos uno.
2. Se localizaron **6.887 direcciones de instrucción** que cubren 14.397 bytes distintos. Hay 542 llamadas `JSR` a 218 destinos distintos. El [listado](generated/listing.txt) registra dirección, bytes, operación, modo de direccionamiento y operando o destino.
3. `generated/Island.cpp` agrupa las instrucciones por páginas de 256 bytes. El código compilado llama a operaciones concretas con operandos constantes. Los bloques contiguos avanzan directamente hasta una rama, un límite temporal o un cambio de página. Una dirección desconocida genera un error con el PC. El intérprete de opcodes queda reservado a la compilación de referencia.
4. [Timing.inc](src/Timing.inc) conserva los ciclos de acceso, los saltos de página, la pila y el momento de muestreo de interrupciones. [Game.cpp](src/Game.cpp) conecta la memoria, CNROM, la PPU, la APU y el mando. El PRG íntegro sigue disponible para lecturas de datos, vectores y tablas.
5. [Play.cpp](src/Play.cpp) presenta la imagen de 256 × 240 píxeles con escala entera, procesa el teclado y entrega sonido mono de 16 bits a 48 kHz. Usa el reloj PAL de 312 líneas y 341 puntos por línea, aproximadamente 50,00698 cuadros por segundo.

### Dos casos que importan para la fidelidad

En `$8316`, los bytes `CD A9 00` significan `CMP $00A9`. Una rama a `$8317` reutiliza los últimos dos bytes como `LDA #$00`. La traducción debe pasar directamente de `$8316` a `$8319` cuando toma el primer camino. Ejecutar las dos entradas en orden modifica el acumulador y los ciclos. La prueba diferencial permitió detectar y corregir este caso.

En `$C045` aparece `CF A9 00`, una instrucción no oficial `DCP $00A9`. La traducción conserva el decremento y la comparación. Hay otra entrada válida desde `$C046`.

## Verificación y alcance

[El comparador](tests/verify.py) ejecuta el C++ generado y una compilación de referencia que interpreta el PRG original con el núcleo 6502 de Nestopia. Ambos usan los mismos componentes de vídeo, audio, placa y mando. Por cuadro compara el contador de programa, el saldo de ciclos, la longitud de audio, 2.048 bytes de RAM, 61.440 índices de color de 16 bits y las muestras PCM completas. El archivo [resultados.txt](tests/resultados.txt) contiene el resultado por escenario.

| Escenarios | Ejecución | Cuadros |
|---|---|---:|
| 00 | Portada y demostración sin entrada | 5.200 |
| 01 | Start, derecha, carrera, ataques y saltos | 5.100 |
| 02 | Start y derecha | 2.400 |
| 03 | Partida con pausa y reanudación | 1.800 |
| 10–41 | Inicio de las 32 fases, 1.150 cuadros por prueba | 36.800 |
| 42–49 | Cuarto punto de control de la cuarta ronda de cada área, 1.450 por prueba | 11.600 |
| **Total** | **44 escenarios** | **62.900** |

Para seleccionar fases, el banco de pruebas escribe en `$37`, `$38` y, cuando corresponde, `$39` durante la presentación de la ronda. En el cuadro 520 comprueba que el índice en `$51` coincide con la selección. Este procedimiento solo está en `tests/Compare.cpp`. La aplicación normal empieza en la portada.

La equivalencia observada está limitada a los recorridos probados y al modelo de hardware compartido. Quedan sin certificar una partida íntegra con todos los secretos y finales, la salida analógica de una consola PAL y la latencia real de cada equipo. La conversión RGB usa la paleta Original Hardware de FirebrandX y una aproximación para el énfasis de color. La comparación de vídeo se hace antes de convertir a RGB. La prueba del ejecutable utilizó SDL con controladores virtuales en Linux y con Wine para Windows x64.

## Procedencia

- El juego, los gráficos y el audio proceden del archivo suministrado. Sus derechos corresponden a sus titulares. Las licencias de las herramientas no otorgan derechos sobre el contenido del cartucho.
- Se usaron componentes de [Nestopia JG, versión libretro](https://github.com/libretro/nestopia/tree/f7f5868259ded630f4d6a6cb5837d11425b37864), GPL-2.0 o posterior. © 2003–2008 Martin Freij, 2008–2018 colaboradores de Nestopia UE y 2020–2026 Rupert Carmichael. Se adaptaron `NstCpu.cpp` y `NstCpu.hpp` para la ejecución estática y la referencia. El código auxiliar propio se ofrece bajo la misma licencia. Véase [COPYING](COPYING).
- [SDL2](https://www.libsdl.org/) proporciona la ventana, el sonido y los eventos. El paquete de Windows incluye SDL2.dll 2.32.8. Véase [SDL2-LICENSE.txt](SDL2-LICENSE.txt).
