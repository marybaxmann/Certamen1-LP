/* main.c: el punto de partida del programa y el "director de orquesta".
 * No lee el .tm ni simula nada por su cuenta: le pide al parser que construya
 * las máquinas (Fase A) y después le pide al intérprete que las ejecute (Fase B). */

#include <stdio.h>
#include "turing.h"

/* yyparse() la genera Bison a partir de turing.y. Como no está en turing.h,
 * la anunciamos aquí para poder llamarla. */
int yyparse();

int main(int argc, char *argv[]) {
    /* ===== FASE A: construir las máquinas a partir del archivo .tm =====
     * yyparse() lee todo el archivo de una vez: el lexer (turing.l) lo corta en
     * tokens y el parser (turing.y) va guardando estados, símbolos, transiciones
     * y subrutinas en turing.c. Al terminar, cada máquina quedó en el archivador.
     * Devuelve 0 si el archivo está bien escrito (sintaxis) y otro número si no. */
    int resultado = yyparse();

    /* Control de calidad entre la Fase A y la Fase B.
     * Bison solo detecta errores de forma; los de significado (un estado no
     * declarado, dos reglas para lo mismo, una subrutina que no existe...) los
     * cuenta registrar_error() en turing.c. Si hubo alguno, no se ejecuta nada. */
    if ( total_errores() > 0 ) {
        printf("Se encontraron errores semanticos. No se ejecuta la maquina. Total: %d\n", total_errores());
        return 1;
    }

    /* ===== FASE B: ejecutar cada máquina =====
     * Solo se llega aquí si el archivo no tuvo errores de sintaxis (resultado == 0)
     * ni errores semánticos (el if de arriba). */
    if (resultado == 0) {
        /* La cinta de entrada llega como argumento al correr el programa
         * (por ejemplo: ./turing 010 < complemento.tm). Si no se da, se usa "000". */
        const char *entrada = (argc > 1) ? argv[1] : "000";

        /* Un archivo .tm puede traer varias máquinas: se ejecutan una por una,
         * cada una con la misma cinta de entrada. */
        for (int i = 0; i < total_maquinas(); i++) { /*cuantas maquinas hay?*/
            /* poner la máquina i sobre la mesa */
            /* (cargar_maquina la saca del archivador y la deja lista en turing.c,
             *  que es donde el intérprete la va a consultar) */
            cargar_maquina(i);
            printf("\n=== Maquina %d ===\n", i + 1);

            /* Preparar la cinta: blancos "_" y la entrada desde la celda 0,
             * con el cabezal al inicio (interprete.c). */
            inicializar_cinta(entrada);

            printf("\nCinta inicial:\n");
            mostrar_cinta();

            /* La simulación completa: valida la entrada, repite paso a paso
             * (leer, buscar regla, escribir, mover) e imprime la traza hasta
             * ACEPTA, RECHAZA, DETENIDA o ENTRADA INVALIDA (interprete.c). */
            ejecutar_maquina();

            /* Mostrar cómo quedó la cinta al terminar, sin corchetes ni espacios. */
            mostrar_cinta_final();

        }
    }

    /* 0 si todo salió bien; otro número si el archivo tuvo errores de sintaxis.
     * (Así quien corre el programa, por ejemplo make, sabe si funcionó). */
    return resultado;
}
