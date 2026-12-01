#include <stdio.h>
#include "turing.h"

int yyparse();

int main(int argc, char *argv[]) {
    int resultado = yyparse();
    if ( total_errores() > 0 ) {
        /* el contador junta errores lexicos (caracter raro) y semanticos, por eso no dice solo "semanticos" */
        printf("Se encontraron errores (lexicos o semanticos). No se ejecuta la maquina. Total: %d\n", total_errores());
        return 1;
    }
    if (resultado == 0) {
        const char *entrada = (argc > 1) ? argv[1] : "000";

        for (int i = 0; i < total_maquinas(); i++) { /*cuantas maquinas hay?*/
            /* poner la máquina i sobre la mesa */
            cargar_maquina(i);
            printf("\n=== Maquina %d ===\n", i + 1);
            mostrar_maquina();

            inicializar_cinta(entrada);

            printf("\nCinta inicial:\n");
            mostrar_cinta();

            ejecutar_maquina();
            mostrar_cinta_final();

        }
    }

    return resultado;
}