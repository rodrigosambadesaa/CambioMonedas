# ProgVoraz

Proyecto de cambio de monedas escrito en C, originalmente creado en 2014 con NetBeans y actualizado para un flujo moderno orientado a GitHub.

## Idiomas / Languages

- Espanol: modo por defecto.
- English: disponible con `--lang en` o `PROGVORAZ_LANG=en`.

Documentacion en ingles:

- `README.en.md`
- `EJECUCION.en.md`

## Que hace

- Calcula cambio en modo de monedas infinitas.
- Calcula cambio en modo con stock limitado.
- Permite restricciones de cantidad de monedas en todos los modos principales: `N` (maximo), `=N` (exacto), `N-M` (rango).
- Persiste actualizaciones de stock en stock.txt.
- Registra y consulta historial de transacciones en historial.txt.
- Incluye GUI nativa en Windows y macOS (Swift/AppKit), y GUI portable en terminal para Linux.

## Modernizacion aplicada

- Build simplificado y portable mediante Makefile de una sola capa.
- CI automatizada en GitHub Actions para Linux, macOS y Windows.
- Pruebas unitarias de BigInt y del algoritmo de cambio.
- Limpieza de artefactos con .gitignore para evitar ruido en commits.
- Documentacion de uso y compilacion actualizada.
- Modularizacion de la gestion de moneda en un modulo dedicado.
- Validacion de consistencia por moneda (denominaciones estrictamente descendentes y cantidad de lineas de stock alineada).

## Nueva implementacion de gestion de moneda

La logica de acceso y persistencia de monedas/stock se separo de main.c para mejorar mantenibilidad y pruebas.

- moneda_gestion.h: interfaz publica de carga y persistencia.
- moneda_gestion.c: implementacion de lectura de bloques por moneda y actualizacion de stock.
- app_console.c / app_console.h: logica completa de la aplicacion de consola.
- main.c: punto de entrada minimo que delega en app_console_run().

Funciones expuestas por el modulo:

- cargar_denominaciones_moneda(nombreMoneda, &resultado)
- cargar_stock_moneda(nombreMoneda, &resultado)
- actualizar_stock_moneda(nombreMoneda, stock)

Las operaciones transaccionales de inventario adquieren el bloqueo de stock,
validan las cantidades y publican el nuevo archivo mediante reemplazo atomico.

## CLI de inventario

- `--summary EUR`: resumen exacto de denominaciones, piezas y valor en centimos.
- `--history [--tail N]`: ultimas 100 entradas por defecto; N entre 1 y 1000.
- `--snapshot-stock FILE`: copia atomica del stock sin sobrescribir archivos operativos.
- `--restore-stock FILE`: valida y restaura la copia bajo bloqueo.
- `--specific CURRENCY RECEIVED_CSV RETURNED_CSV`: comprueba que ambos importes coinciden.
  Las cantidades deben ser enteros no negativos en el orden de las denominaciones.
  Con `--specific-stock` se actualiza el inventario en una sola transaccion.

Las operaciones de lectura o validacion no modifican el stock. Un error devuelve 2.

## Requisitos

- GCC en PATH.
- Archivos monedas.txt y stock.txt en la raiz del proyecto.

Si usas Docker, no necesitas GCC ni toolchain C instalados localmente.

## Docker (sin dependencias locales de C)

Build de imagen:

```bash
docker compose build
```

Ejecutar modo consola:

```bash
docker compose run --rm progvoraz-console
```

Si cambiaste codigo y quieres forzar recompilacion de la imagen:

```bash
docker compose run --rm --build progvoraz-console
```

Ejecutar GUI portable (terminal):

```bash
docker compose run --rm progvoraz-gui-portable
```

Persistencia de datos con Docker Compose:

- `monedas.txt` y `stock.txt` de la raiz del proyecto se montan dentro del contenedor.
- `historial.txt` tambien se monta dentro del contenedor.
- Cualquier actualizacion de stock hecha desde consola o GUI portable se guarda en tu `stock.txt` local.
- Cualquier transaccion registrada desde consola o GUI se refleja en tu `historial.txt` local.

Ejecutar la suite Docker consolidada de calidad (smoke + memoria/recursos):

```bash
docker compose run --rm progvoraz-test
```

Si quieres aislar sólo una parte dentro de la imagen de test:

```bash
docker compose run --rm progvoraz-test smoke
docker compose run --rm progvoraz-test memory
```

En Windows PowerShell (host):

```powershell
docker compose build
docker compose run --rm progvoraz-test
```

En WSL (Ubuntu u otra distro):

```bash
docker compose build
docker compose run --rm progvoraz-test
```

Nota: la GUI Win32 (gui_window.c) y la GUI nativa de macOS (gui_macos.swift) son especificas de su sistema operativo y no se ejecutan dentro del contenedor Linux.

## Compilar y ejecutar

### Opcion 1: Make

```bash
make debug
make run
```

Para release:

```bash
make release
```

Pruebas:

```bash
make test
```

GUI (solo Windows):

```bash
make gui
make run-gui
```

En macOS esos comandos ejecutan GUI nativa Swift/AppKit.
En Linux esos comandos ejecutan GUI portable (panel administrador en terminal).

### Opcion 2: GCC directo

```bash
gcc -std=c2x -Wall -Wextra -Wpedantic -O2 main.c vector_dinamico.c moneda_gestion.c bigint.c algoritmo_cambio.c -o progvoraz
./progvoraz
```

En Windows:

```powershell
gcc -std=c2x -Wall -Wextra -Wpedantic -O2 main.c vector_dinamico.c moneda_gestion.c bigint.c algoritmo_cambio.c -o progvoraz.exe
.\progvoraz.exe
```

### Ejecucion en Linux

En Linux el ejecutable no usa extension `.exe`.

Compilacion:

```bash
gcc -std=c2x -Wall -Wextra -Wpedantic -O2 main.c vector_dinamico.c moneda_gestion.c bigint.c algoritmo_cambio.c -o progvoraz
```

Ejecucion:

```bash
./progvoraz
```

## Estructura relevante

- main.c: punto de entrada minimo de consola.
- app_console.c / app_console.h: logica principal y TUI en consola.
- gui_window.c: interfaz grafica de ventana (Windows).
- gui_macos.swift: interfaz grafica nativa para macOS (Swift/AppKit).
- gui_portable.c: interfaz GUI portable para Linux y otros Unix-like (panel administrador en terminal).
- bigint.c / bigint.h: enteros de precision arbitraria.
- moneda_gestion.c / moneda_gestion.h: carga y persistencia de monedas/stock.
- monedas.txt: denominaciones por moneda.
- stock.txt: stock por denominacion.
- historial.txt: log de transacciones y operaciones.
- tests/test_bigint_algoritmo.c: pruebas unitarias de aritmetica y cambio.
- .github/workflows/ci.yml: pipeline de compilacion y prueba rapida.

## Panel Administrador (GUI)

En la GUI (ventana nativa en Windows/macOS, portable en Linux):

1. Selecciona una moneda y pulsa `Cargar`.
2. En `Panel Administrador`, elige denominacion y cantidad.
3. Pulsa `Anadir` o `Quitar` para sumar/restar stock.
4. Los cambios se guardan en `stock.txt` inmediatamente.

## Nota sobre NetBeans

La configuracion legacy de NetBeans ya no es necesaria para compilar ni ejecutar el proyecto y se excluye del versionado con .gitignore.

## Licencia

Este proyecto se distribuye bajo licencia MIT.

Se permite el uso libre (incluyendo uso comercial, modificacion y redistribucion), manteniendo siempre la atribucion al codigo original mediante el aviso de copyright y licencia incluidos en `LICENSE`.

## Proyecto en Visual Studio Code

El repositorio ya incluye configuracion nativa de VS Code en `.vscode/`:

- `.vscode/tasks.json`: tareas de build y run para consola y GUI.
- `.vscode/launch.json`: perfiles de depuracion para consola y GUI.
- `.vscode/c_cpp_properties.json`: configuracion de IntelliSense para C23.
- `.vscode/extensions.json`: extensiones recomendadas.

Flujo sugerido en VS Code:

1. `Terminal > Run Build Task` para compilar (`build: consola` o `build: gui`).
2. `Run and Debug` para depurar (`Debug Consola (Windows)` o `Debug GUI (Windows)`).
3. `Terminal > Run Task` para ejecutar (`run: consola` o `run: gui`).

## Guia detallada

Consulta EJECUCION.md para ejemplos y flujo paso a paso.

Para referencia tecnica de todas las funciones implementadas en archivos C, consulta FUNCIONES_C.md.
