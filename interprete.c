#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "turing.h"
typedef char Celda[MAX_LARGO_SIMBOLO];

static Celda *cinta = NULL;
static int capacidad = 0;static int posicion_cabezal = 0;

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
int ultima_celda_usada(void) {
    for (int i = capacidad - 1; i >= 0; i--) {
        /* si la celda i NO es "_", devolver i */
        if (strcmp(cinta[i], "_") != 0) {
            return i;
        }
    }
    return -1;   /* llegó al principio sin encontrar nada: la cinta está vacía */
}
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
void mostrar_cinta_final(void) {
    int fin = ultima_celda_usada();

    printf("Cinta final: ");
    for (int i = 0; i <= fin; i++) {
            printf("%s", cinta[i]);
        /* imprimir la celda i, sin espacios ni corchetes */
    }
    printf("\n");
}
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

void ejecutar_transicion(Transicion *t) {
    /* 1. Escribir el nuevo símbolo en la cinta */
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
const char *nombre_movimiento(TipoMovimiento m) {
    if (m == MOV_IZQ) {
        return "IZQ";
    } else if (m == MOV_DER) {
        return "DER";
    } else {
        return "QUIETO";
    }
    
}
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

void ejecutar_maquina() {
char *estado = obtener_estado_inicial();
int pasos = 0;
    if (!cinta_valida()) {
        printf("Resultado: ENTRADA INVALIDA\n");
        return;
    }
    while (!es_estado_final(estado)) {
        if (pasos >= MAX_PASOS) {
            printf("ERROR: se alcanzó el límite de pasos (%d). Posible bucle infinito.\n", MAX_PASOS);
            printf("Resultado: DETENIDA\n");
            return;
            
        }

        char simbolo_actual[MAX_LARGO_SIMBOLO + 2];

        convertir_simbolo(
            cinta[posicion_cabezal],
            simbolo_actual
        );

        Transicion *t =
            buscar_transicion(estado, simbolo_actual);

        if (t == NULL) {
            printf(
                "Maquina detenida: no existe transicion para (%s, %s).\n",
                estado,
                simbolo_actual
            );
            printf("Resultado: RECHAZA\n");

            return;
        }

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

        ejecutar_transicion(t);
        estado = t->estado_destino;
        pasos++;


        printf("Estado actual: %s   Cabezal: celda %d\n", estado, posicion_cabezal);
        mostrar_cinta();
    }

    printf(
        "\nMaquina detenida en estado final: %s\n",
        estado
    );
    printf("Resultado: ACEPTA\n");
}