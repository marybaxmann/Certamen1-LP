/* turing.c: la "cocina" de la FASE A, donde se guardan y se consultan las máquinas.
 * El parser (turing.y, el "mesero") le hace pedidos: guarda esto, ¿existe aquello?
 * En la FASE B, el intérprete también le pregunta cosas (estado inicial, qué regla usar). */

#include <stdio.h>
#include <string.h>

#include "turing.h"

/* ===== Los datos privados de la cocina =====
 * Todo es static: ningún otro archivo los toca directamente, solo a través de funciones.
 * - maquina: la "mesa", la máquina que se está armando (o ejecutando).
 * - maquinas[] y cantidad_maquinas: el "archivador" con las máquinas ya terminadas.
 * - errores_semanticos: la cuenta de errores de significado que main revisa.
 * - subrutina_actual y dentro_subrutina: indican si el parser está leyendo
 *   una subrutina en vez de una máquina (ver el "doble camino" más abajo). */
static Maquina maquina;
static Maquina maquinas[MAX_MAQUINAS];
static int cantidad_maquinas = 0;
static int errores_semanticos = 0;
static Subrutina *subrutina_actual = NULL;
static int dentro_subrutina = 0;

/* ===== Contador de errores semánticos =====
 * Cada vez que algo no tiene sentido (estado no declarado, regla repetida...),
 * quien lo detecta imprime el error y llama a registrar_error().
 * Al terminar la Fase A, main pregunta total_errores(): si es mayor que 0, no ejecuta. */
void registrar_error(void) {
    errores_semanticos++;
}   
int total_errores(void) {
    return errores_semanticos;
}

/* ===== Guardar estados =====
 * El "doble camino": varias funciones de este archivo empiezan con
 * if (dentro_subrutina ...). Si el parser está leyendo una subrutina, el dato se
 * guarda en la subrutina; si no, en la mesa (la máquina). Así el parser usa las
 * mismas funciones para los dos casos. */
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

/* ===== El archivador: de la mesa al archivador y de vuelta =====
 * terminar_maquina (Fase A, al cerrar la } de la máquina): guarda una copia de la mesa.
 * total_maquinas y cargar_maquina (Fase B, desde main): cuántas hay y poner una
 * de vuelta sobre la mesa para ejecutarla. */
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

/* ===== Preguntas para validar: ¿existe este estado? =====
 * El parser pregunta antes de usar un estado (en inicial, finales o transiciones).
 * Devuelve 1 si existe y 0 si no. También tiene el doble camino máquina/subrutina. */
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

/* ===== El alfabeto =====
 * Solo la máquina tiene alfabeto (las subrutinas usan el de la máquina).
 * Los símbolos se guardan tal como vienen del .tm, con comillas: "'0'".
 * existe_simbolo lo usan el parser (validar transiciones) y el intérprete
 * (revisar que la entrada esté en el alfabeto). */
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

/* ===== Guardar una transición (una "regla") =====
 * Llena una ficha nueva con sus 5 datos: (estado, lee) -> (estado nuevo, escribe, mueve).
 * Doble camino: si se está leyendo una subrutina va a su tabla; si no, a la mesa.
 * En la mesa, la nota nace vacía (NULL); solo conectar() le pone una después.
 * No valida nada: el parser revisa todo ANTES de llamarla. */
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

/* ===== ¿Ya hay una regla para (estado, símbolo)? =====
 * Es la guardia del determinismo: si ya existe, agregar otra daría dos caminos
 * para la misma situación. La usan el parser y conectar() antes de agregar. */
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

/* ===== Buscar la regla para (estado, símbolo) =====
 * Parecida a existe_transicion, pero en vez de responder sí/no devuelve la ficha
 * misma (un puntero a ella), o NULL si no hay.
 * La usa el intérprete en cada paso de la Fase B, y conectar() para pegar la nota. */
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




/* ===== Estados finales =====
 * agregar_estado_final (Fase A): con el doble camino máquina/subrutina.
 * es_estado_final (Fase B): el intérprete la pregunta en cada vuelta del while
 * para saber si la máquina ya terminó (ACEPTA). */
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

/* ===== Estado inicial =====
 * definir_estado_inicial (Fase A): lo guarda en la subrutina o en la máquina.
 * obtener_estado_inicial (Fase B): el intérprete lo pide para saber dónde partir. */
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

/* ===== Empezar una máquina nueva (Fase A) =====
 * El parser la llama al leer "maquina Nombre {": limpia la mesa (todo en 0 o NULL)
 * para que no queden restos de la máquina anterior, y anota el nombre. */
void iniciar_maquina(char *nombre) {
    Maquina vacia = {0};
    maquina = vacia;
    /* guardar "nombre" en el campo nombre de maquina */
    maquina.nombre = nombre;
}

/* ===================== SUBRUTINAS =====================
 * Una subrutina se guarda aparte, en su propia tabla, mientras el parser la lee.
 * No se ejecuta sola: cuando una máquina la llama (q1 -> mover(3) -> q2;),
 * insertar_subrutina pega copias de ella dentro de la máquina. */
static Subrutina tabla_subrutinas[MAX_SUBRUTINAS];
static int cantidad_subrutinas = 0;


/* agregar_subrutina: reserva una fila vacía en la tabla con el nombre y el parámetro.
 * buscar_subrutina: la encuentra por su nombre (o NULL si no existe); la usa el
 * parser cuando una transición llama a una subrutina. */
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
/* ===== Ayudante 1: el nombre de un estado copiado =====
 * Arma un nombre único como "q1_mover2_s0": llamada desde q1, subrutina mover,
 * copia 2, estado s0. Así dos llamadas a la misma subrutina no chocan.
 * strdup hace una copia que sobrevive, porque texto muere al salir de la función. */
char *nombre_copia(char *origen, char *subrutina, int copia, char *estado) {
    char texto[200];
    snprintf(texto, sizeof(texto), "%s_%s%d_%s", origen, subrutina, copia, estado);
    return strdup(texto);
}
/* ===== Ayudante 2: el "salto" de un estado a otro =====
 * Crea una transición por cada símbolo del alfabeto que escribe lo mismo que lee
 * y no mueve el cabezal: la cinta queda igual y solo cambia el estado.
 * Si "desde" ya tenía una regla para algún símbolo, es ERROR SEMANTICO (habría
 * dos caminos). La nota, si viene, se pega en cada transición creada. */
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
/* ===== Pegar una subrutina dentro de la máquina =====
 * La llama el parser al leer "origen -> s(n) -> destino;". Pega n copias de la
 * subrutina s, en 5 partes: estados de cada copia, sus transiciones, unir cada
 * copia con la siguiente, entrar desde origen y salir hacia destino.
 * Al terminar, la subrutina ya es parte de la máquina: el intérprete solo ve
 * estados y transiciones normales, más las notas [entra a ...] y [sale de ...]. */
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

/* ===== ¿La subrutina usa símbolos que la máquina conoce? =====
 * Revisa que cada símbolo que lee o escribe la subrutina esté en el alfabeto de la
 * máquina. Hoy la llama la regla vieja "usa X(n);" de turing.y. */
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

/* ===== El "modo subrutina" del parser =====
 * iniciar_subrutina: al leer "subrutina X {", crea su fila y activa el modo
 * subrutina; desde ahí, el doble camino de agregar_* guarda en la subrutina.
 * terminar_subrutina: al cerrar su }, vuelve al modo máquina.
 * estamos_en_subrutina: el parser pregunta en qué modo está. */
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

/* ===== Mecanismo VIEJO de subrutinas (pendiente de eliminar) =====
 * Lo usa la regla vieja "usa X(n);". Pega las copias ANTES de la máquina y cambia
 * su estado inicial a la primera copia, así que la subrutina siempre corre al
 * principio y no se puede llamar en medio. Lo reemplaza insertar_subrutina. */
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