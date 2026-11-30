/* main.c: el punto de partida del programa y el "director de orquesta".
 * No lee el .tm ni simula nada por su cuenta: le pide al parser que construya
 * las máquinas (Fase A) y después le pide al intérprete que las ejecute (Fase B). */

// Trae las funciones de entrada/salida de C, como printf (imprimir en pantalla).
#include <stdio.h>
// Trae nuestro "contrato": los tipos (Maquina, Transicion...) y las funciones de turing.c e interprete.c.
#include "turing.h"

/* yyparse() la genera Bison a partir de turing.y. Como no está en turing.h,
 * la anunciamos aquí para poder llamarla. */
// Anuncia yyparse: no recibe datos y devuelve un número entero (0 = todo bien).
int yyparse();

// main es donde empieza el programa. argc = cuántas palabras se escribieron al correrlo; argv = esas palabras.
int main(int argc, char *argv[]) {
    /* ===== FASE A: construir las máquinas a partir del archivo .tm =====
     * yyparse() lee todo el archivo de una vez: el lexer (turing.l) lo corta en
     * tokens y el parser (turing.y) va guardando estados, símbolos, transiciones
     * y subrutinas en turing.c. Al terminar, cada máquina quedó en el archivador.
     * Devuelve 0 si el archivo está bien escrito (sintaxis) y otro número si no. */
    // Llama al parser: lee todo el .tm y guarda las máquinas. Su respuesta (0 o no) queda en "resultado".
    int resultado = yyparse();

    /* Control de calidad entre la Fase A y la Fase B.
     * Bison solo detecta errores de forma; los de significado (un estado no
     * declarado, dos reglas para lo mismo, una subrutina que no existe...) los
     * cuenta registrar_error() en turing.c. Si hubo alguno, no se ejecuta nada. */
    // Pregunta cuántos errores semánticos hubo. Si hay más de 0...
    if ( total_errores() > 0 ) {
        // ...imprime un aviso con el total de errores (el %d se reemplaza por el número)...
        printf("Se encontraron errores semanticos. No se ejecuta la maquina. Total: %d\n", total_errores());
        // ...y termina el programa devolviendo 1 (significa "algo salió mal"). No se ejecuta nada más.
        return 1;
    // Fin del if.
    }

    /* ===== FASE B: ejecutar cada máquina =====
     * Solo se llega aquí si el archivo no tuvo errores de sintaxis (resultado == 0)
     * ni errores semánticos (el if de arriba). */
    // Solo si el parser respondió 0 (sin errores de sintaxis) se ejecutan las máquinas.
    if (resultado == 0) {
        /* La cinta de entrada llega como argumento al correr el programa
         * (por ejemplo: ./turing 010 < complemento.tm). Si no se da, se usa "000". */
        // Si se escribió una cinta al correr el programa (argc > 1), se usa argv[1]; si no, se usa "000".
        const char *entrada = (argc > 1) ? argv[1] : "000";

        /* Un archivo .tm puede traer varias máquinas: se ejecutan una por una,
         * cada una con la misma cinta de entrada. */
        // Repite para cada máquina: i parte en 0 y sube de 1 en 1 mientras sea menor que la cantidad de máquinas.
        for (int i = 0; i < total_maquinas(); i++) { /*cuantas maquinas hay?*/
            /* poner la máquina i sobre la mesa */
            /* (cargar_maquina la saca del archivador y la deja lista en turing.c,
             *  que es donde el intérprete la va a consultar) */
            // Pone sobre la mesa la máquina número i.
            cargar_maquina(i);
            // Imprime un título con el número de la máquina (i + 1, para que la primera sea la 1 y no la 0).
            printf("\n=== Maquina %d ===\n", i + 1);

            /* Preparar la cinta: blancos "_" y la entrada desde la celda 0,
             * con el cabezal al inicio (interprete.c). */
            // Llena la cinta con la entrada y deja el cabezal en la celda 0.
            inicializar_cinta(entrada);

            // Imprime el título "Cinta inicial:".
            printf("\nCinta inicial:\n");
            // Imprime la cinta tal como está antes de empezar.
            mostrar_cinta();

            /* La simulación completa: valida la entrada, repite paso a paso
             * (leer, buscar regla, escribir, mover) e imprime la traza hasta
             * ACEPTA, RECHAZA, DETENIDA o ENTRADA INVALIDA (interprete.c). */
            // Ejecuta la máquina paso a paso hasta que termina (imprime la traza y el resultado).
            ejecutar_maquina();

            /* Mostrar cómo quedó la cinta al terminar, sin corchetes ni espacios. */
            // Imprime la cinta final.
            mostrar_cinta_final();

        // Fin del for: vuelve arriba con la siguiente máquina.
        }
    // Fin del if (resultado == 0).
    }

    /* 0 si todo salió bien; otro número si el archivo tuvo errores de sintaxis.
     * (Así quien corre el programa, por ejemplo make, sabe si funcionó). */
    // Termina el programa devolviendo "resultado": 0 si todo salió bien.
    return resultado;
// Fin de main.
}
