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
    if (existe_estado(nombre)) {
        printf("ERROR SEMANTICO: el estado '%s' esta declarado dos veces.\n", nombre);
        registrar_error();
        return;
    }
    if (dentro_subrutina && subrutina_actual != NULL) {
        if (subrutina_actual->cantidad_estados < MAX_ESTADOS) {
            subrutina_actual->estados[subrutina_actual->cantidad_estados] = nombre;
            subrutina_actual->cantidad_estados++;

        }

        return;
    }

    if (maquina.cantidad_estados < MAX_ESTADOS) {
        maquina.estados[maquina.cantidad_estados] = nombre;
        maquina.cantidad_estados++;
    } else {
        /* la maquina esta llena: avisar en vez de perder el estado en silencio */
        printf("ERROR SEMANTICO: la maquina supera el maximo de %d estados.\n", MAX_ESTADOS);
        registrar_error();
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
    if (existe_simbolo(simbolo)) {
        printf("ERROR SEMANTICO: el simbolo %s esta declarado dos veces.\n", simbolo);
        registrar_error();
        return;
    }
    if (maquina.cantidad_simbolos < MAX_SIMBOLOS) {
        maquina.simbolos[maquina.cantidad_simbolos] = simbolo;
        maquina.cantidad_simbolos++;

   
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

        maquina.cantidad_transiciones++;
    } else {
        /* la maquina esta llena: avisar en vez de perder la transicion en silencio */
        printf("ERROR SEMANTICO: la maquina supera el maximo de %d transiciones.\n", MAX_TRANSICIONES);
        registrar_error();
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
            if (t != NULL) {   /* si no se pudo guardar (maquina llena), no hay a quien pegarle la nota */
                t->nota = nota;
            }
        }
    }
}
void insertar_subrutina(Subrutina *s, int n, char *origen, char *destino) {
    int estados_antes = maquina.cantidad_estados;
    int transiciones_antes = maquina.cantidad_transiciones;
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
    /* insertar las llamadas que la subrutina tiene anotadas (recursion) */
    for (int r = 1; r <= n; r++) {
        for (int i = 0; i < s->cantidad_llamadas; i++) {
            Llamada *ll = &s->llamadas[i];
            Subrutina *otra = buscar_subrutina(ll->subrutina);

            if (validar_alfabeto_subrutina(otra)) {
                insertar_subrutina(otra,
                                   ll->veces,
                                   nombre_copia(origen, s->nombre, r, ll->origen),
                                   nombre_copia(origen, s->nombre, r, ll->destino));
            }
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
        printf("Subrutina %s(%d): %d estados y %d transiciones nuevas\n",
           s->nombre,
           n,
           maquina.cantidad_estados - estados_antes,
           maquina.cantidad_transiciones - transiciones_antes);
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
void mostrar_maquina(void) {
    printf("Nombre: %s\n", maquina.nombre);
    printf("Estado inicial: %s\n", maquina.estado_inicial);

    printf("Estados finales:");
    for (int i = 0; i < maquina.cantidad_finales; i++) {
        printf(" %s", maquina.finales[i]);
    }
    printf("\n");

    printf("Transiciones:\n");
    for (int i = 0; i < maquina.cantidad_transiciones; i++) {
        Transicion *t = &maquina.transiciones[i];
        printf("  (%s, %s) -> (%s, %s, %s)\n",
               t->estado_origen,
               t->simbolo_leido,
               t->estado_destino,
               t->simbolo_escrito,
               nombre_movimiento(t->movimiento));
    }
}
void registrar_llamada(char *origen, char *subrutina, int veces, char *destino) {
    /* una subrutina no puede llamarse a si misma: la recursion nunca terminaria */
    if (strcmp(subrutina, subrutina_actual->nombre) == 0) {
        printf("ERROR SEMANTICO: la subrutina '%s' no puede llamarse a si misma.\n", subrutina);
        registrar_error();
    } else if (subrutina_actual->cantidad_llamadas < MAX_LLAMADAS) {
        int i = subrutina_actual->cantidad_llamadas;

        subrutina_actual->llamadas[i].origen = origen;
        subrutina_actual->llamadas[i].subrutina = subrutina;
        subrutina_actual->llamadas[i].veces = veces;
        subrutina_actual->llamadas[i].destino = destino;

        subrutina_actual->cantidad_llamadas++;
    }
}

