# Adventure Island Classic · Port en C++

Port jugable de la edición europea PAL de Adventure Island Classic para Windows y Linux, basado en recompilación estática de 6502 a C++17 y componentes de Nestopia. Requiere una copia propia de `Adventure Island Classic (Europe).nes` tanto para compilar como para jugar. La ROM y los archivos generados a partir de ella no se distribuyen en este repositorio.

## Versión Remastered

Se está preparando una versión **Remastered** con contenido extra. Está en preparación y todavía no tiene fecha de lanzamiento ni detalles anunciados.

## Requisitos y compilación en Linux

Necesitas C++17, GNU Make, Python 3 y SDL2 de desarrollo (`build-essential` y `libsdl2-dev` en Debian/Ubuntu). La ROM debe coincidir con el SHA-256 `540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11`.

```sh
export ROM_PATH="/ruta/Adventure Island Classic (Europe).nes"
make -j2
./build/AdventureIsland "$ROM_PATH"
```

Si no pasas la ruta, el programa la solicita en la terminal. En Windows abre un selector de archivos. Puedes pasar la ruta como argumento en ambos sistemas. La primera compilación genera localmente el código traducido desde la ROM, que también se valida al iniciar el juego.

## Windows x64

Con MinGW-w64 y el [SDK de SDL2 2.32.8 para MinGW](https://www.libsdl.org/release/SDL2-devel-2.32.8-mingw.tar.gz), desde una terminal compatible con Make:

```sh
export ROM_PATH="/ruta/Adventure Island Classic (Europe).nes"
make -j2 windows SDL_ROOT=/ruta/SDL2-2.32.8/x86_64-w64-mingw32 WIN_CXX=x86_64-w64-mingw32-g++-posix
```

Abre `win/AdventureIsland.exe` con `SDL2.dll` a su lado y selecciona la ROM. Las rutas del SDK deben estar libres de espacios.

## Controles

| Tecla | Acción |
|---|---|
| Flechas | Moverse |
| X o Espacio | Saltar |
| Z | Correr o atacar |
| Enter | Iniciar y pausar |
| Tab o Mayús derecha | Select |
| F11 | Pantalla completa |
| M | Silenciar |
| F2 | Reiniciar |
| Esc | Salir |

En la portada, espera a que termine el desplazamiento y pulsa Enter. Una pulsación anterior adelanta la presentación.

## Pruebas

Con `ROM_PATH` definido, ejecuta `make check-sdl`, `make check` o `make check-all`. Las pruebas comparan la memoria, los índices de vídeo y el audio con una ejecución de referencia basada en Nestopia. La validación anterior cubrió 62.900 cuadros en 44 escenarios, incluidos los comienzos de las 32 fases. No se ha certificado una partida completa ni la equivalencia con la salida analógica original. El [análisis técnico](ANALISIS.md) y [los resultados](tests/resultados.txt) detallan el alcance.

## Créditos

Se utilizan componentes de [Nestopia JG](https://github.com/libretro/nestopia/tree/f7f5868259ded630f4d6a6cb5837d11425b37864) bajo GPL-2.0 o posterior y SDL2 bajo su propia licencia. Véanse [COPYING](COPYING) y [SDL2-LICENSE.txt](SDL2-LICENSE.txt). Adventure Island y el contenido de la ROM pertenecen a sus respectivos titulares.
