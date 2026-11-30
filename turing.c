#include <stdio.h>
#include <string.h>

#include "turing.h"
static Maquina maquina;
static Maquina maquinas[MAX_MAQUINAS];
static int cantidad_maquinas = 0;
static int errores_semanticos = 0;
static Subrutina *subrutina_actual = NULL;
static int dentro_subrutina = 0;

void registrar_error(void) {
    errores_semanticos++;
}   
int total_errores(void) {
    return errores_semanticos;
}

void agregar_estado(char *nombre) {
    if (dentro_subrutina && subrutina_actual != NULL) {
        if (subrutina_actual->cantidad_estados < MAX_ESTADOS) {
            subrutina_actual->estados[subrutina_actual->cantidad_estados] = nombre;
            subrutina_actual->cantidad_estados++;

            printf("Estado de subrutina guardado: %s\n", nombre);
        }

        return;
    }

    if (maquina.cantidad_estados < MAX_ESTADOS) {
        maquina.estados[maquina.cantidad_estados] = nombre;
        maquina.cantidad_estados++;

        printf("Estado guardado: %s\n", nombre);
    }
}
void terminar_maquina(void) {
    if (cantidad_maquinas < MAX_MAQUINAS) {
        maquinas[cantidad_maquinas] = maquina;
        /* poner la mesa (maquina) en la casilla libre del archivador */
        /* sumar 1 al contador del archivador */
        cantidad_maquinas++;
    }
}
int total_maquinas(void) {
    /* una línea: devolver el contador del archivador */
    return cantidad_maquinas;
}
void cargar_maquina(int i) {
    /* una línea: copiar la casilla i del archivador sobre la mesa */
    maquina = maquinas[i];
}

int existe_estado(char *nombre) {
    if (dentro_subrutina && subrutina_actual != NULL) {
        for (int i = 0; i < subrutina_actual->cantidad_estados; i++) {
            if (strcmp(subrutina_actual->estados[i], nombre) == 0) {
                return 1;
            }
        }

        return 0;
    }

    for (int i = 0; i < maquina.cantidad_estados; i++) {
        if (strcmp(maquina.estados[i], nombre) == 0) {
            return 1;
        }
    }

    return 0;
}

void agregar_simbolo(char *simbolo) {
    if (maquina.cantidad_simbolos < MAX_SIMBOLOS) {
        maquina.simbolos[maquina.cantidad_simbolos] = simbolo;
        maquina.cantidad_simbolos++;

        printf("Simbolo guardado: %s\n", simbolo);
    }
}

int existe_simbolo(char *simbolo) {
    for (int i = 0; i < maquina.cantidad_simbolos; i++) {
        if (strcmp(maquina.simbolos[i], simbolo) == 0) {
            return 1;
        }
    }

    return 0;
}

void agregar_transicion(
    char *estado_origen,
    char *simbolo_leido,
    char *estado_destino,
    char *simbolo_escrito,
    TipoMovimiento movimiento
) {
    if (dentro_subrutina && subrutina_actual != NULL) {

        if (
            subrutina_actual->cantidad_transiciones
            < MAX_TRANSICIONES_SUBRUTINA
        ) {
            int i = subrutina_actual->cantidad_transiciones;

            subrutina_actual->transiciones[i].estado_origen = estado_origen;
            subrutina_actual->transiciones[i].simbolo_leido = simbolo_leido;
            subrutina_actual->transiciones[i].estado_destino = estado_destino;
            subrutina_actual->transiciones[i].simbolo_escrito = simbolo_escrito;
            subrutina_actual->transiciones[i].movimiento = movimiento;

            subrutina_actual->cantidad_transiciones++;

            printf(
                "Transicion de subrutina guardada: "
                "%s, %s -> %s, %s, movimiento=%d\n",
                estado_origen,
                simbolo_leido,
                estado_destino,
                simbolo_escrito,
                movimiento
            );
        }

        return;
    }


    if (maquina.cantidad_transiciones < MAX_TRANSICIONES) {
        maquina.transiciones[maquina.cantidad_transiciones].estado_origen = estado_origen;
        maquina.transiciones[maquina.cantidad_transiciones].simbolo_leido = simbolo_leido;
        maquina.transiciones[maquina.cantidad_transiciones].estado_destino = estado_destino;
        maquina.transiciones[maquina.cantidad_transiciones].simbolo_escrito = simbolo_escrito;
        maquina.transiciones[maquina.cantidad_transiciones].movimiento = movimiento;
        maquina.transiciones[maquina.cantidad_transiciones].nota = NULL; /* inicializar nota como NULL */

        printf(
            "Transicion guardada: %s, %s -> %s, %s, movimiento=%d\n",
            estado_origen,
            simbolo_leido,
            estado_destino,
            simbolo_escrito,
            movimiento
        );

        maquina.cantidad_transiciones++;
    }
}
int existe_transicion(char *estado, char *simbolo) {
    if (dentro_subrutina && subrutina_actual != NULL) {

        for (
            int i = 0;
            i < subrutina_actual->cantidad_transiciones;
            i++
        ) {
            if (
                strcmp(
                    subrutina_actual->transiciones[i].estado_origen,
                    estado
                ) == 0
                &&
                strcmp(
                    subrutina_actual->transiciones[i].simbolo_leido,
                    simbolo
                ) == 0
            ) {
                return 1;
            }
        }

        return 0;
    }

    for (int i = 0; i < maquina.cantidad_transiciones; i++) {
        if (
            strcmp(maquina.transiciones[i].estado_origen, estado) == 0 &&
            strcmp(maquina.transiciones[i].simbolo_leido, simbolo) == 0
        ) {
            return 1;
        }
    }

    return 0;
}

Transicion *buscar_transicion(char *estado, char *simbolo) {
    for (int i = 0; i < maquina.cantidad_transiciones; i++) {
        if (
            strcmp(maquina.transiciones[i].estado_origen, estado) == 0 &&
            strcmp(maquina.transiciones[i].simbolo_leido, simbolo) == 0
        ) {
            return &maquina.transiciones[i];
        }
    }

    return NULL;
}




void agregar_estado_final(char *nombre) {
    if (dentro_subrutina && subrutina_actual != NULL) {
        if (subrutina_actual->cantidad_finales < MAX_FINALES) {
            subrutina_actual->finales[
                subrutina_actual->cantidad_finales
            ] = nombre;

            subrutina_actual->cantidad_finales++;

            printf(
                "Estado final de subrutina guardado: %s\n",
                nombre
            );
        }

        return;
    }

    if (maquina.cantidad_finales < MAX_FINALES) {
        maquina.finales[maquina.cantidad_finales] = nombre;
        maquina.cantidad_finales++;
    }
}

int es_estado_final(char *nombre) {
    for (int i = 0; i < maquina.cantidad_finales; i++) {
        if (strcmp(maquina.finales[i], nombre) == 0) {
            return 1;
        }
    }

    return 0;
}
void definir_estado_inicial(char *nombre) {
    if (dentro_subrutina && subrutina_actual != NULL) {
        subrutina_actual->estado_inicial = nombre;
        /* guardar nombre en el estado_inicial de la subrutina */
    } else {
        maquina.estado_inicial = nombre;
    }
}
char *obtener_estado_inicial(void) {
    /* una línea: devolver (return) el campo estado_inicial de maquina */
    return maquina.estado_inicial;
}
void iniciar_maquina(char *nombre) {
    Maquina vacia = {0};
    maquina = vacia;
    /* guardar "nombre" en el campo nombre de maquina */
    maquina.nombre = nombre;
}

static Subrutina tabla_subrutinas[MAX_SUBRUTINAS];
static int cantidad_subrutinas = 0;


void agregar_subrutina(char *nombre, char *parametro) {
    if (cantidad_subrutinas < MAX_SUBRUTINAS) {
        tabla_subrutinas[cantidad_subrutinas].nombre = nombre;
        tabla_subrutinas[cantidad_subrutinas].parametro = parametro;

        tabla_subrutinas[cantidad_subrutinas].cantidad_estados = 0;
        tabla_subrutinas[cantidad_subrutinas].estado_inicial = NULL;
        tabla_subrutinas[cantidad_subrutinas].cantidad_finales = 0;
        tabla_subrutinas[cantidad_subrutinas].cantidad_transiciones = 0;

        printf("Subrutina guardada: %s\n", nombre);

        cantidad_subrutinas++;
    }
}
Subrutina *buscar_subrutina(char *nombre) {
    for (int i = 0; i < cantidad_subrutinas; i++) {
        if (strcmp(tabla_subrutinas[i].nombre, nombre) == 0) {
            return &tabla_subrutinas[i];
        }
    }

    return NULL;
}
char *nombre_copia(char *origen, char *subrutina, int copia, char *estado) {
    char texto[200];
    snprintf(texto, sizeof(texto), "%s_%s%d_%s", origen, subrutina, copia, estado);
    return strdup(texto);
}
void conectar(char *desde, char *hacia, char *nota) {
    for (int i = 0; i < maquina.cantidad_simbolos; i++) {
        char *simbolo = maquina.simbolos[i];

        if (existe_transicion(desde, simbolo)) {
            printf(
                "ERROR SEMANTICO: no se puede conectar (%s, %s) "
                "porque ya existe una transicion.\n",
                desde,
                simbolo
            ); registrar_error(); 
                return;
                }else {
            agregar_transicion(
                strdup(desde),
                simbolo,
                strdup(hacia),
                simbolo,
                MOV_QUIETO
            );
            Transicion *t = buscar_transicion(desde, simbolo);
            t->nota = nota;
        }
    }
}
void insertar_subrutina(Subrutina *s, int n, char *origen, char *destino) {
    /* crear los estados de cada copia */
    for (int r = 1; r <= n; r++) {
        for (int i = 0; i < s->cantidad_estados; i++) {
            agregar_estado( nombre_copia(origen, s->nombre, r, s->estados[i]) );
        }
    }
        /* copiar las transiciones de cada copia */
    for (int r = 1; r <= n; r++) {
        for (int i = 0; i < s->cantidad_transiciones; i++) {
            Transicion *t = &s->transiciones[i];

            agregar_transicion(
                nombre_copia(origen, s->nombre, r, t->estado_origen), 
                t->simbolo_leido,
                nombre_copia(origen, s->nombre, r, t->estado_destino),
                t->simbolo_escrito,
                t->movimiento
            );
        }
    }
    /* unir el final de cada copia con el inicio de la siguiente */
    for (int r = 1; r < n; r++) {
        for (int i = 0; i < s->cantidad_finales; i++) {
            conectar( nombre_copia(origen, s->nombre, r, s->finales[i]),
                      nombre_copia(origen, s->nombre, r + 1, s->estado_inicial), NULL );
        }
    }

    /* entrar: desde el origen al inicio de la copia 1 */
    char entrada[100];                                                          
 snprintf(entrada, sizeof(entrada), "entra a %s(%d)", s->nombre, n);           
    conectar( origen, nombre_copia(origen, s->nombre, 1, s->estado_inicial), strdup(entrada) );  

    /* salir: desde cada final de la última copia al destino */
    char salida[100];                                                           
    snprintf(salida, sizeof(salida), "sale de %s", s->nombre);                      
    for (int i = 0; i < s->cantidad_finales; i++) {
        conectar( nombre_copia(origen, s->nombre, n, s->finales[i]),
                  destino,
                  strdup(salida)                             
                );
    }
}

int validar_alfabeto_subrutina(Subrutina *s) {
    int valida = 1;

    for (int i = 0; i < s->cantidad_transiciones; i++) {
        Transicion *t = &s->transiciones[i];

        if (!existe_simbolo(t->simbolo_leido)) {
            printf(
                "ERROR SEMANTICO: la subrutina '%s' usa el simbolo leido %s, "
                "que no pertenece al alfabeto de la maquina.\n",
                s->nombre,
                t->simbolo_leido
            ); registrar_error(); 

            valida = 0;
        }

        if (!existe_simbolo(t->simbolo_escrito)) {
            printf(
                "ERROR SEMANTICO: la subrutina '%s' usa el simbolo escrito %s, "
                "que no pertenece al alfabeto de la maquina.\n",
                s->nombre,
                t->simbolo_escrito
            ); registrar_error(); 

            valida = 0;
        }
    }

    return valida;
}

void iniciar_subrutina(char *nombre, char *parametro) {
    agregar_subrutina(nombre, parametro);
    subrutina_actual = buscar_subrutina(nombre);
    dentro_subrutina = 1;
}

void terminar_subrutina(void) {
    dentro_subrutina = 0;
    subrutina_actual = NULL;
}
int estamos_en_subrutina(void) {
    return dentro_subrutina;
}

int expandir_subrutina(Subrutina *s, int repeticiones) {
    if (repeticiones <= 0) {
        printf(
            "ERROR SEMANTICO: la cantidad de repeticiones debe ser mayor que 0.\n"
        ); registrar_error(); 
        return 0;
    }

    char *inicio_maquina = maquina.estado_inicial;

    for (int r = 1; r <= repeticiones; r++) {

        printf(
            "Expansion %d de la subrutina %s:\n",
            r,
            s->nombre
        );

        /* 1. Crear los estados de esta copia */
        for (int i = 0; i < s->cantidad_estados; i++) {
            char nombre_nuevo[200];

            snprintf(
                nombre_nuevo,
                sizeof(nombre_nuevo),
                "%s_%d_%s",
                s->nombre,
                r,
                s->estados[i]
            );

            char *estado_generado = strdup(nombre_nuevo);

            agregar_estado(estado_generado);

            printf(
                "  Estado generado: %s\n",
                estado_generado
            );
        }

        /* 2. Copiar las transiciones usando los nuevos nombres */
        for (int i = 0; i < s->cantidad_transiciones; i++) {
            Transicion *original = &s->transiciones[i];

            char origen_nuevo[200];
            char destino_nuevo[200];

            snprintf(
                origen_nuevo,
                sizeof(origen_nuevo),
                "%s_%d_%s",
                s->nombre,
                r,
                original->estado_origen
            );

            snprintf(
                destino_nuevo,
                sizeof(destino_nuevo),
                "%s_%d_%s",
                s->nombre,
                r,
                original->estado_destino
            );

            char *origen = strdup(origen_nuevo);
            char *destino = strdup(destino_nuevo);

            if (!existe_transicion(origen, original->simbolo_leido)) {
                agregar_transicion(
                    origen,
                    original->simbolo_leido,
                    destino,
                    original->simbolo_escrito,
                    original->movimiento
                );
            } else {
                printf(
                    "ERROR SEMANTICO: colision al expandir (%s, %s).\n",
                    origen,
                    original->simbolo_leido
                ); registrar_error(); 
                return 0;
            }
        }
    }

    /* 3. Conectar una copia con la siguiente */
    for (int r = 1; r < repeticiones; r++) {

        for (int f = 0; f < s->cantidad_finales; f++) {

            char final_actual[200];
            char inicial_siguiente[200];

            snprintf(
                final_actual,
                sizeof(final_actual),
                "%s_%d_%s",
                s->nombre,
                r,
                s->finales[f]
            );

            snprintf(
                inicial_siguiente,
                sizeof(inicial_siguiente),
                "%s_%d_%s",
                s->nombre,
                r + 1,
                s->estado_inicial
            );

            for (int j = 0; j < maquina.cantidad_simbolos; j++) {

                char *simbolo = maquina.simbolos[j];

                if (existe_transicion(final_actual, simbolo)) {
                    printf(
                        "ERROR SEMANTICO: no se puede conectar (%s, %s) "
                        "porque ya existe una transicion.\n",
                        final_actual,
                        simbolo
                    ); registrar_error(); 

                    return 0;
                }

                agregar_transicion(
                    strdup(final_actual),
                    simbolo,
                    strdup(inicial_siguiente),
                    simbolo,
                    MOV_QUIETO
                );
            }
        }
    }

    /* 4. Conectar la ultima copia con el inicio original de la maquina */
    for (int f = 0; f < s->cantidad_finales; f++) {

        char ultimo_final[200];

        snprintf(
            ultimo_final,
            sizeof(ultimo_final),
            "%s_%d_%s",
            s->nombre,
            repeticiones,
            s->finales[f]
        );

        for (int j = 0; j < maquina.cantidad_simbolos; j++) {

            char *simbolo = maquina.simbolos[j];

            if (existe_transicion(ultimo_final, simbolo)) {
                printf(
                    "ERROR SEMANTICO: no se puede conectar (%s, %s) "
                    "con la maquina porque ya existe una transicion.\n",
                    ultimo_final,
                    simbolo
                ); registrar_error(); 

                return 0;
            }

            agregar_transicion(
                strdup(ultimo_final),
                simbolo,
                inicio_maquina,
                simbolo,
                MOV_QUIETO
            );
        }
    }

    /* 5. Hacer que la ejecucion comience en la primera copia */
    char primer_inicio[200];

    snprintf(
        primer_inicio,
        sizeof(primer_inicio),
        "%s_1_%s",
        s->nombre,
        s->estado_inicial
    );

    maquina.estado_inicial = strdup(primer_inicio);

    printf(
        "Nuevo estado inicial por composicion: %s\n",
        maquina.estado_inicial
    );

    return 1;
}