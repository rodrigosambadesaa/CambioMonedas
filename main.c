#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>
#include "app_console.h"
#include "batch_cli.h"
#include "json_io.h"
#include "moneda_gestion.h"
#include "server_http.h"
#include "exchange_api.h"
#include "algoritmo_cambio.h"
#include "change_preview.h"
#include "gui_launcher.h"
#include "inventory_cli.h"
#include "progvoraz_locale.h"

// Explicación del propósito de cada variable de este archivo, función por función:
// Función 1: map_currency_key
//     - input: cadena de entrada que representa un código ISO o nombre corto de moneda.
//     - tmp: buffer estático para almacenar la clave mapeada de la moneda.
// Función 2: print_help
//     - prog: nombre del programa para mostrar en la ayuda.
// Función 3: print_version
//     - f: puntero a archivo para leer la versión desde VERSIONES.md.
//     - linea: buffer para almacenar la línea leída del archivo de versión.
// Función 4: file_exists

#ifndef _WIN32
extern int setenv(const char *name, const char *value, int overwrite);
#endif

static void print_help(const char *prog)
{
    printf("%s: %s [options]\n", progvoraz_tr("Uso", "Usage"), prog);
    printf("%s:\n", progvoraz_tr("Opciones", "Options"));
    printf("  --lang <es|en>    %s\n",
           progvoraz_tr("Selecciona idioma de interfaz.", "Select interface language."));
    printf("  --input <ruta>    %s\n", progvoraz_tr("Procesar archivo CSV en modo batch.",
                                                    "Process a CSV file in batch mode."));
    printf("  --output <ruta>   %s\n", progvoraz_tr("Archivo de salida CSV (por defecto stdout).",
                                                    "CSV output file (stdout by default)."));
    printf("  --log <ruta>      %s\n", progvoraz_tr("Archivo de log para modo batch/stream.",
                                                    "Log file for batch/stream mode."));
    printf("  --gui             %s\n", progvoraz_tr("Lanzar interfaz GUI (progvoraz_gui).",
                                                    "Launch the GUI application (progvoraz_gui)."));
    printf("  --docker          %s\n",
           progvoraz_tr(
               "Modo no interactivo legacy (lee CSV desde stdin y escribe CSV a stdout).",
               "Legacy non-interactive mode (reads CSV from stdin and writes CSV to stdout)."));
    printf("  --stream          %s\n",
           progvoraz_tr("Alias nativo de --docker para stdin/stdout CSV.",
                        "Native alias for --docker using CSV stdin/stdout."));
    printf("  --json            %s\n",
           progvoraz_tr("Habilitar salida/flags JSON (variable de entorno).",
                        "Enable JSON output/flags (environment variable)."));
    printf("  --config <ruta>   %s\n",
           progvoraz_tr("Archivo de configuracion alternativo.", "Alternate configuration file."));
    printf("  --export-stock-json <ruta>  %s\n",
           progvoraz_tr("Exportar stock actual a JSON.", "Export current stock to JSON."));
    printf("  --export-report <ruta>      %s\n",
           progvoraz_tr("Exportar reporte global de inventario.",
                        "Export the global inventory report."));
    printf("  --server          %s\n",
           progvoraz_tr("Iniciar servidor HTTP local.", "Start the local HTTP server."));
    printf("  --port <n>        %s\n", progvoraz_tr("Puerto para --server (por defecto 8080).",
                                                    "Port for --server (default 8080)."));
    printf("  --snapshot-stock FILE --restore-stock FILE\n");
    printf("  --specific CURRENCY RECEIVED_CSV RETURNED_CSV [--specific-stock]\n");
    printf("  --history [--tail N] --summary CURRENCY\n");
    printf("  --preview-change CURRENCY AMOUNT limited|unlimited MIN MAX|unbounded\n");
    printf("  --convert <origen> <destino> <monto_centimos>\n");
    printf("                    %s\n",
           progvoraz_tr("Convierte y descompone un monto en la moneda destino.",
                        "Convert and decompose an amount into the target currency."));
    printf("  --convert-stock   %s\n",
           progvoraz_tr("Usa stock real al calcular el cambio de --convert.",
                        "Use real stock when calculating --convert."));
    printf("  --version         %s\n",
           progvoraz_tr("Muestra la version y sale.", "Show the version and exit."));
    printf("  --help            %s\n",
           progvoraz_tr("Muestra esta ayuda.", "Show this help message."));
}

static void print_version(void)
{
    FILE *f = fopen("VERSIONES.md", "r");
    if (f)
    {
        char linea[256];
        if (fgets(linea, sizeof(linea), f))
        {
            /* Imprime la primera linea util como version */
            printf("%s", linea);
        }
        else
        {
            printf("%s\n",
                   progvoraz_tr("ProgVoraz (version desconocida)", "ProgVoraz (unknown version)"));
        }
        fclose(f);
    }
    else
    {
        printf("%s\n",
               progvoraz_tr("ProgVoraz (version desconocida)", "ProgVoraz (unknown version)"));
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--preview-change") == 0)
        return run_change_preview(argc, argv);
    const char *input = NULL;
    const char *output = NULL;
    const char *logpath = NULL;
    const char *configpath = NULL;
    int gui_flag = 0;
    int docker_flag = 0;
    int json_flag = 0;

    const char *export_stock_json_path = NULL;
    const char *export_report_path = NULL;

    int server_flag = 0;
    const char *server_port = NULL;
    const char *lang_code = NULL;
    int convert_flag = 0;
    const char *convert_from = NULL;
    const char *convert_to = NULL;
    const char *convert_amount = NULL; /* in cents */
    int convert_use_stock = 0;
    const char *summary = NULL, *snapshot = NULL, *restore = NULL;
    const char *specific = NULL, *incoming = NULL, *outgoing = NULL;
    const char *tail = NULL;
    int history = 0, specific_stock = 0;

    progvoraz_locale_init_from_env();
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc)
        {
            lang_code = argv[++i];
            progvoraz_locale_set_from_code(lang_code);
        }
        else if (strcmp(argv[i], "--summary") == 0 ||
                 strcmp(argv[i], "--snapshot-stock") == 0 ||
                 strcmp(argv[i], "--restore-stock") == 0 || strcmp(argv[i], "--tail") == 0)
        {
            const char *flag = argv[i];
            if (i + 1 >= argc || !argv[i + 1][0] || strncmp(argv[i + 1], "--", 2) == 0)
                return cli_error("Falta argumento de inventario");
            const char *value = argv[++i];
            if (strcmp(flag, "--summary") == 0)
                summary = value;
            else if (strcmp(flag, "--snapshot-stock") == 0)
                snapshot = value;
            else if (strcmp(flag, "--restore-stock") == 0)
                restore = value;
            else
                tail = value;
        }
        else if (strcmp(argv[i], "--history") == 0)
            history = 1;
        else if (strcmp(argv[i], "--specific-stock") == 0)
            specific_stock = 1;
        else if (strcmp(argv[i], "--specific") == 0)
        {
            if (i + 3 >= argc)
                return cli_error("Se requiere moneda y dos listas de cantidades");
            specific = argv[++i];
            incoming = argv[++i];
            outgoing = argv[++i];
        }
        else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc)
            input = argv[++i];
        else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc)
            output = argv[++i];
        else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc)
            logpath = argv[++i];
        else if (strcmp(argv[i], "--config") == 0 && i + 1 < argc)
            configpath = argv[++i];
        else if (strcmp(argv[i], "--gui") == 0 || strcmp(argv[i], "gui") == 0)
            gui_flag = 1;
        else if (strcmp(argv[i], "--docker") == 0 || strcmp(argv[i], "--stream") == 0)
            docker_flag = 1;
        else if (strcmp(argv[i], "--json") == 0)
            json_flag = 1;
        else if (strcmp(argv[i], "--export-stock-json") == 0 && i + 1 < argc)
            export_stock_json_path = argv[++i];
        else if (strcmp(argv[i], "--export-report") == 0 && i + 1 < argc)
            export_report_path = argv[++i];
        else if (strcmp(argv[i], "--server") == 0)
            server_flag = 1;
        else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc)
            server_port = argv[++i];
        else if (strcmp(argv[i], "--convert") == 0 && i + 3 < argc)
        {
            convert_flag = 1;
            convert_from = argv[++i];
            convert_to = argv[++i];
            convert_amount = argv[++i];
        }
        else if (strcmp(argv[i], "--convert") == 0)
        {
            fprintf(stderr, "--convert requiere moneda origen, destino e importe.\n");
            return 2;
        }
        else if (strcmp(argv[i], "--convert-stock") == 0)
        {
            convert_use_stock = 1;
        }
        else if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0)
        {
            print_version();
            return 0;
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            print_help(argv[0]);
            return 0;
        }
    }

    /* Exportar variables de entorno para que otros componentes las lean si es necesario. */
#ifdef _WIN32
    if (json_flag)
        _putenv_s("PROGVORAZ_JSON", "1");
    if (configpath)
        _putenv_s("PROGVORAZ_CONFIG", configpath);
    if (lang_code != NULL)
        _putenv_s("PROGVORAZ_LANG", progvoraz_lang_code());
#else
    if (json_flag)
        setenv("PROGVORAZ_JSON", "1", 1);
    if (configpath)
        setenv("PROGVORAZ_CONFIG", configpath, 1);
    if (lang_code != NULL)
        setenv("PROGVORAZ_LANG", progvoraz_lang_code(), 1);
#endif

    if ((tail && !history) || (specific_stock && !specific))
        return cli_error("Opcion de inventario sin operacion");
    if (restore)
        return restaurar_snapshot_stock(restore) ? 0 : cli_error("Snapshot no valido");
    if (snapshot)
        return crear_snapshot_stock(snapshot) ? 0 : cli_error("No se pudo crear snapshot");
    if (history)
        return cli_history(tail);
    if (summary)
        return cli_summary(summary);
    if (specific)
        return cli_specific(specific, incoming, outgoing, specific_stock);

    /* Operaciones no interactivas adicionales: exportar stock JSON o reporte. */
    if (export_stock_json_path)
    {
        if (!destino_exportacion_seguro(export_stock_json_path))
        {
            fprintf(stderr, "Destino de exportacion reservado para archivos operativos.\n");
            return 2;
        }
        if (export_stock_json(export_stock_json_path))
        {
            printf("Stock exportado a %s\n", export_stock_json_path);
            return 0;
        }
        fprintf(stderr, "%s %s\n",
                progvoraz_tr("No se pudo exportar stock a", "Could not export stock to"),
                export_stock_json_path);
        return 2;
    }

    if (export_report_path)
    {
        if (exportar_reporte_global(export_report_path))
        {
            printf("Reporte global exportado a %s\n", export_report_path);
            return 0;
        }
        fprintf(stderr, "%s %s\n",
                progvoraz_tr("No se pudo exportar reporte a", "Could not export report to"),
                export_report_path);
        return 2;
    }

    /* Modo servidor HTTP (bloqueante) */
    if (server_flag)
    {
        int rc = run_http_server(server_port ? server_port : "8080");
        if (rc != 0)
        {
            fprintf(stderr,
                    progvoraz_tr("No se pudo iniciar el servidor HTTP (rc=%d).\n",
                                 "Could not start the HTTP server (rc=%d).\n"),
                    rc);
            return 2;
        }
        return 0;
    }

    /* Modo convert CLI no interactivo */
    if (convert_flag)
    {
        char tasa[128] = {0};
        BigInt montoDestino = {0};
        if (!convert_amount || !*convert_amount ||
            strspn(convert_amount, "0123456789") != strlen(convert_amount))
        {
            fprintf(stderr, "Importe en centimos no valido.\n");
            return 2;
        }
        if (!fetch_exchange_rate_decimal(convert_from, convert_to, tasa, sizeof(tasa)))
        {
            fprintf(stderr, "No se pudo obtener una tasa decimal valida para %s->%s\n",
                    convert_from, convert_to);
            return 2;
        }
        if (!convert_cents_decimal(convert_amount, tasa, &montoDestino))
        {
            fprintf(stderr, "No se pudo convertir el importe decimal usando BigInt.\n");
            return 2;
        }

        BigIntArray monedas = {0};
        BigIntArray stock = {0};
        BigIntArray solucion = {0};
        const char *to_key = progvoraz_map_currency_key(convert_to);
        if (to_key == NULL || !validar_consistencia_moneda(to_key) ||
            !cargar_denominaciones_moneda(to_key, &monedas))
        {
            fprintf(stderr,
                    progvoraz_tr("Moneda destino no encontrada o inconsistente: %s\n",
                                 "Target currency not found or inconsistent: %s\n"),
                    convert_to);
            bigint_free(&montoDestino);
            return 2;
        }

        if (convert_use_stock)
        {
            if (!cargar_stock_moneda(to_key, &stock))
            {
                fprintf(stderr,
                        progvoraz_tr("No se encontro stock para moneda destino: %s\n",
                                     "No stock found for target currency: %s\n"),
                        convert_to);
                bigint_array_free(&monedas);
                bigint_free(&montoDestino);
                return 2;
            }
        }

        int rc;
        if (convert_use_stock)
            rc = calcular_cambio_optimo_stock(&montoDestino, &monedas, &stock, &solucion);
        else
            rc = calcular_cambio_optimo(&montoDestino, &monedas, &solucion);

        if (rc)
        {
            app_console_imprimir_resultado(&monedas, &solucion, convert_use_stock ? &stock : NULL,
                                           convert_use_stock ? 1 : 0);
            printf(progvoraz_tr("Convert CLI %s->%s | Origen=%s c | Destino=%s c | Tasa=%s\n",
                                "Convert CLI %s->%s | Source=%s c | Target=%s c | Rate=%s\n"),
                   convert_from, convert_to, convert_amount, montoDestino.digits, tasa);
        }
        else
        {
            fprintf(stderr, "%s\n",
                    progvoraz_tr("No se pudo calcular descomposicion en moneda destino.",
                                 "Could not calculate the decomposition in the target currency."));
        }

        bigint_array_free(&monedas);
        bigint_array_free(&stock);
        bigint_array_free(&solucion);
        bigint_free(&montoDestino);
        return rc ? 0 : 2;
    }

    /* Modo GUI: lanzar ejecutable gráfico si disponible. */
    if (gui_flag)
    {
        int launched = progvoraz_launch_gui_nonblocking();

        if (!launched)
            fprintf(stderr, "%s\n",
                    progvoraz_tr("No se encontro ejecutable GUI (progvoraz_gui).",
                                 "GUI executable not found (progvoraz_gui)."));

        return launched ? 0 : 2;
    }

    /* Modo Docker/streaming: leer stdin y escribir stdout. */
    if (docker_flag)
    {
        if (!batch_process_stream(logpath))
            return 2;
        return 0;
    }

    /* Modo batch por archivo (existente comportamiento). */
    if (input != NULL)
    {
        if (!batch_process_file(input, output, logpath))
            return 2;
        return 0;
    }

    /* Por defecto, modo consola interactivo. */
    return app_console_run();
}
