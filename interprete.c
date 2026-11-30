/* interprete.c: el motor de la FASE B, el que hace "funcionar" la máquina.
 * Es dueño de la cinta y del cabezal: los prepara, los muestra y los cambia paso a paso.
 * Las reglas (estados, transiciones) no viven aquí: las consulta a turing.c. */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "turing.h"

/* ===== La cinta y el cabezal =====
 * Cada celda guarda un símbolo como texto (puede tener varios caracteres, como "ab").
 * La cinta es un arreglo dinámico de celdas: empieza con TAM_CINTA casilleros y
 * crece cuando el cabezal se sale por un borde (la "repisa" que se cambia por una
 * más grande). Todo es static: solo este archivo puede tocar la cinta. */
typedef char Celda[MAX_LARGO_SIMBOLO];

static Celda *cinta = NULL;
static int capacidad = 0;static int posicion_cabezal = 0;

/* ===== Preparar la cinta (lo llama main antes de ejecutar) =====
 * 1) pide memoria y llena todo con blancos "_";
 * 2) copia la entrada desde la celda 0, en uno de dos formatos:
 *    "0,1,ab" (separada por comas, para símbolos de varios caracteres) o
 *    "010" (un carácter por celda);
 * 3) deja el cabezal en la celda 0. */
void inicializar_cinta(const char *entrada) {
    /* Llenamos la cinta con blancos */
    capacidad = TAM_CINTA;
    cinta = realloc(cinta, capacidad * sizeof(Celda));
    for (int i = 0; i < capacidad; i++) {
        strcpy(cinta[i], "_");
    }

    int i = 0;

    /* Entrada con simbolos separados por comas */
    if (strchr(entrada, ',') != NULL) {
        const char *inicio = entrada;

        while (*inicio != '\0' && i < capacidad) {
            const char *fin = strchr(inicio, ',');
            size_t largo = fin ? (size_t)(fin - inicio) : strlen(inicio);

            if (largo == 0 || largo >= MAX_LARGO_SIMBOLO) {
                printf("ERROR: simbolo de cinta invalido.\n");
                return;
            }

            memcpy(cinta[i], inicio, largo);
            cinta[i][largo] = '\0';
            i++;

            if (fin == NULL) {
                break;
            }

            inicio = fin + 1;
        }

    } else {
        /* Entrada tradicional: un caracter por celda */
        while (entrada[i] != '\0' && i < capacidad) {
            cinta[i][0] = entrada[i];
            cinta[i][1] = '\0';
            i++;
        }
    }

    posicion_cabezal = 0;
}

/* ===== Funciones para mirar la cinta =====
 * ultima_celda_usada: busca desde el final hacia atrás la última celda que no es "_".
 * Sirve para no imprimir (ni revisar) los cientos de blancos que sobran a la derecha. */
int ultima_celda_usada(void) {
    for (int i = capacidad - 1; i >= 0; i--) {
        /* si la celda i NO es "_", devolver i */
        if (strcmp(cinta[i], "_") != 0) {
            return i;
        }
    }
    return -1;   /* llegó al principio sin encontrar nada: la cinta está vacía */
}

/* mostrar_cinta: la "foto" de la cinta en cada paso de la traza.
 * Marca con [ ] la celda donde está el cabezal; las demás van entre espacios. */
void mostrar_cinta() {
    int fin = ultima_celda_usada();
    /* si el cabezal está más a la derecha que fin, fin pasa a ser la posición del cabezal */
    if (posicion_cabezal > fin) {
        fin = posicion_cabezal;
    }
    for (int i = 0; i <= fin; i++) {
        if (i == posicion_cabezal) {
            printf("[%s]", cinta[i]);
        } else {
            printf(" %s ", cinta[i]);
        }
    }

    printf("\n");
}

/* mostrar_cinta_final: el resultado limpio al terminar (lo llama main),
 * por ejemplo "Cinta final: 101". */
void mostrar_cinta_final(void) {
    int fin = ultima_celda_usada();

    printf("Cinta final: ");
    for (int i = 0; i <= fin; i++) {
            printf("%s", cinta[i]);
        /* imprimir la celda i, sin espacios ni corchetes */
    }
    printf("\n");
}

/* ===== Traducir entre la cinta y las reglas =====
 * En la cinta los símbolos se guardan sin comillas (0), pero en turing.c se
 * guardaron tal como venían del .tm, con comillas ('0'). Antes de buscar una regla
 * o revisar el alfabeto, convertir_simbolo le agrega las comillas para que coincidan. */
void convertir_simbolo(
    const char *simbolo,
    char resultado[MAX_LARGO_SIMBOLO + 2]
) {
    snprintf(
        resultado,
        MAX_LARGO_SIMBOLO + 2,
        "'%s'",
        simbolo
    );
}

/* ===== Cinta extensible =====
 * Cuando el cabezal se sale de la cinta, se pide una cinta con un casillero más.
 * A la derecha basta con agregar un "_" al final.
 * A la izquierda hay que correr todo un casillero a la derecha (memmove), poner "_"
 * en la celda 0 y sumarle 1 al cabezal, porque todas las celdas cambiaron de número. */
void agrandar_a_la_derecha(void) {
    capacidad++;
    cinta = realloc(cinta, capacidad * sizeof(Celda));
    strcpy(cinta[capacidad - 1], "_");
    /* 1. sumar 1 a capacidad */
    /* 2. pedir la repisa nueva: la misma línea de realloc que está en inicializar_cinta */
    /* 3. poner "_" en el último casillero */
}
void agrandar_a_la_izquierda(void) {
    capacidad++;
    cinta = realloc(cinta, capacidad * sizeof(Celda));
    memmove(cinta + 1, cinta, (capacidad - 1) * sizeof(Celda));
    strcpy(cinta[0], "_");
    posicion_cabezal++;

}

/* ===== Aplicar UNA regla a la cinta =====
 * Es la parte "física" de un paso: escribir, mover y, si hace falta, agrandar.
 * No decide qué regla usar (eso lo hace ejecutar_maquina); solo la aplica. */
void ejecutar_transicion(Transicion *t) {
    /* 1. Escribir el nuevo símbolo en la cinta */
    /* (la regla lo trae con comillas, '1'; se copia sin la primera ni la última,
     *  por eso el +1 y el -2) */
    size_t largo = strlen(t->simbolo_escrito);
    
    if (largo < 2 || largo - 2 >= MAX_LARGO_SIMBOLO) {
        printf("ERROR: simbolo escrito demasiado largo.\n");
    return;
}

memcpy(
    cinta[posicion_cabezal],
    t->simbolo_escrito + 1,
    largo - 2 
);

cinta[posicion_cabezal][largo - 2] = '\0';


    /* Mover el cabezal */
    if (t->movimiento == MOV_IZQ) {
        posicion_cabezal--;
    }
    else if (t->movimiento == MOV_DER) {
        posicion_cabezal++;
    }
    else if (t->movimiento == MOV_QUIETO) {
        /* No cambia la posición */
    }

    /* Si el cabezal se salió de la cinta, la cinta crece */
    if (posicion_cabezal < 0) {
        agrandar_a_la_izquierda();
    } else if (posicion_cabezal >= capacidad) {
        agrandar_a_la_derecha();
    }
}

/* nombre_movimiento: el movimiento se guarda como número (MOV_IZQ, MOV_DER...);
 * esto lo traduce a texto para que la traza diga "DER" y no "1". */
const char *nombre_movimiento(TipoMovimiento m) {
    if (m == MOV_IZQ) {
        return "IZQ";
    } else if (m == MOV_DER) {
        return "DER";
    } else {
        return "QUIETO";
    }
    
}

/* ===== Revisar la entrada antes de empezar =====
 * Cada símbolo de la entrada tiene que estar en el alfabeto de la máquina.
 * Si no, ejecutar_maquina ni siquiera parte: el resultado es ENTRADA INVALIDA. */
int cinta_valida(void) {
    int fin = ultima_celda_usada();

    for (int i = 0; i <= fin; i++) {
        char simbolo[MAX_LARGO_SIMBOLO + 2];
        convertir_simbolo(cinta[i], simbolo);
        if (!existe_simbolo(simbolo)) {
            printf("ERROR: el simbolo '%s' de la entrada no pertenece al alfabeto.\n", cinta[i]);
            return 0;
        }
    }
    return 1;   /* revisó todas las celdas y estaban bien */
}

/* ===== EL CORAZÓN DE LA FASE B: la simulación completa =====
 * Lo llama main una vez por máquina. Parte en el estado inicial y repite
 * "leer → buscar regla → aplicarla" hasta que la máquina termina.
 * Hay 4 finales posibles: ENTRADA INVALIDA, DETENIDA, RECHAZA o ACEPTA. */
void ejecutar_maquina() {
/* Variables locales de esta ejecución: en qué estado va la máquina y cuántos pasos lleva.
 * El estado inicial se lo pide a turing.c, que es quien guardó la máquina. */
char *estado = obtener_estado_inicial();
int pasos = 0;
    /* Final 1: la entrada trae símbolos fuera del alfabeto → no se ejecuta. */
    if (!cinta_valida()) {
        printf("Resultado: ENTRADA INVALIDA\n");
        return;
    }
    /* El ciclo principal: cada vuelta es un paso de la máquina.
     * Se repite mientras NO esté en un estado final. */
    while (!es_estado_final(estado)) {
        /* Final 2: freno de seguridad. Una máquina de Turing puede no detenerse
         * nunca; si pasa MAX_PASOS (10.000), la paramos → DETENIDA. */
        if (pasos >= MAX_PASOS) {
            printf("ERROR: se alcanzó el límite de pasos (%d). Posible bucle infinito.\n", MAX_PASOS);
            printf("Resultado: DETENIDA\n");
            return;
            
        }

        /* LEER: qué símbolo hay bajo el cabezal (con comillas, para que coincida
         * con como se guardaron las reglas). */
        char simbolo_actual[MAX_LARGO_SIMBOLO + 2];

        convertir_simbolo(
            cinta[posicion_cabezal],
            simbolo_actual
        );

        /* BUSCAR: le pregunta a turing.c qué regla hay para (estado, símbolo).
         * Como la máquina es determinista, hay una sola o ninguna. */
        Transicion *t =
            buscar_transicion(estado, simbolo_actual);

        /* Final 3: no hay regla para esta situación → la máquina se queda sin
         * camino → RECHAZA. */
        if (t == NULL) {
            printf(
                "Maquina detenida: no existe transicion para (%s, %s).\n",
                estado,
                simbolo_actual
            );
            printf("Resultado: RECHAZA\n");

            return;
        }

        /* TRAZA: imprimir qué regla se va a usar en este paso. Si la regla tiene
         * una nota (las que creó insertar_subrutina al entrar o salir de una
         * subrutina), se agrega al lado: [entra a mover(3)] / [sale de mover]. */
        printf(
            "\nPaso %d: %s, %s -> %s, %s, %s",
            pasos + 1,
            t->estado_origen,
            t->simbolo_leido,
            t->estado_destino,
            t->simbolo_escrito,
            nombre_movimiento(t->movimiento)
        );
        if (t->nota != NULL) {          
            printf("   [%s]", t->nota);
        }
        printf("\n");

        /* APLICAR: escribir y mover en la cinta, y avanzar al estado nuevo. */
        ejecutar_transicion(t);
        estado = t->estado_destino;
        pasos++;


        /* Mostrar cómo quedó todo después del paso. */
        printf("Estado actual: %s   Cabezal: celda %d\n", estado, posicion_cabezal);
        mostrar_cinta();
    }

    /* Final 4: se salió del while porque el estado es final → ACEPTA.
     * (Después, main imprime la cinta final). */
    printf(
        "\nMaquina detenida en estado final: %s\n",
        estado
    );
    printf("Resultado: ACEPTA\n");
}