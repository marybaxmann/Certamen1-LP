#include <stdio.h>
#include <string.h>
#include "turing.h"

char cinta[TAM_CINTA][MAX_LARGO_SIMBOLO];
int posicion_cabezal = 0;

void inicializar_cinta(const char *entrada) {
    /* Llenamos la cinta con blancos */
    for (int i = 0; i < TAM_CINTA; i++) {
        strcpy(cinta[i], "_");
    }

    int i = 0;

    /* Entrada con simbolos separados por comas */
    if (strchr(entrada, ',') != NULL) {
        const char *inicio = entrada;

        while (*inicio != '\0' && i < TAM_CINTA) {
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
        while (entrada[i] != '\0' && i < TAM_CINTA) {
            cinta[i][0] = entrada[i];
            cinta[i][1] = '\0';
            i++;
        }
    }

    posicion_cabezal = 0;
}

void mostrar_cinta() {
    for (int i = 0; i < 10; i++) {
        if (i == posicion_cabezal) {
            printf("[%s]", cinta[i]);
        } else {
            printf(" %s ", cinta[i]);
        }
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

    /* 2. Cambiar al estado destino */
    estado_actual = t->estado_destino;

    /* 3. Mover el cabezal */
    if (t->movimiento == MOV_IZQ) {
        posicion_cabezal--;
    }
    else if (t->movimiento == MOV_DER) {
        posicion_cabezal++;
    }
    else if (t->movimiento == MOV_QUIETO) {
        /* No cambia la posición */
    }
}
void ejecutar_maquina() {
    while (!es_estado_final(estado_actual)) {

        /* Evita leer fuera de los límites de la cinta */
        if (posicion_cabezal < 0 || posicion_cabezal >= TAM_CINTA) {
            printf("ERROR: el cabezal salio de los limites de la cinta.\n");
            return;
        }

        char simbolo_actual[MAX_LARGO_SIMBOLO + 2];

        convertir_simbolo(
            cinta[posicion_cabezal],
            simbolo_actual
        );

        Transicion *t =
            buscar_transicion(estado_actual, simbolo_actual);

        if (t == NULL) {
            printf(
                "Maquina detenida: no existe transicion para (%s, %s).\n",
                estado_actual,
                simbolo_actual
            );

            return;
        }

        printf(
            "\nAplicando: %s, %s -> %s, %s\n",
            t->estado_origen,
            t->simbolo_leido,
            t->estado_destino,
            t->simbolo_escrito
        );

        ejecutar_transicion(t);

        printf("Estado actual: %s\n", estado_actual);
        mostrar_cinta();
    }

    printf(
        "\nMaquina detenida en estado final: %s\n",
        estado_actual
    );
}