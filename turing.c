/* turing.c: la "cocina" de la FASE A, donde se guardan y se consultan las máquinas.
 * El parser (turing.y, el "mesero") le hace pedidos: guarda esto, ¿existe aquello?
 * En la FASE B, el intérprete también le pregunta cosas (estado inicial, qué regla usar). */

// Trae printf (imprimir) y snprintf (armar textos).
#include <stdio.h>
// Trae funciones para textos: strcmp (comparar) y strdup (hacer una copia).
#include <string.h>

// Trae nuestros tipos (Maquina, Subrutina, Transicion...) y los prototipos.
#include "turing.h"

/* ===== Los datos privados de la cocina =====
 * Todo es static: ningún otro archivo los toca directamente, solo a través de funciones.
 * - maquina: la "mesa", la máquina que se está armando (o ejecutando).
 * - maquinas[] y cantidad_maquinas: el "archivador" con las máquinas ya terminadas.
 * - errores_semanticos: la cuenta de errores de significado que main revisa.
 * - subrutina_actual y dentro_subrutina: indican si el parser está leyendo
 *   una subrutina en vez de una máquina (ver el "doble camino" más abajo). */
// La "mesa": la máquina que se está armando (Fase A) o ejecutando (Fase B).
static Maquina maquina;
// El "archivador": un arreglo donde se guardan las máquinas ya terminadas.
static Maquina maquinas[MAX_MAQUINAS];
// Cuántas máquinas hay guardadas en el archivador. Parte en 0.
static int cantidad_maquinas = 0;
// Cuántos errores semánticos se han encontrado. Parte en 0.
static int errores_semanticos = 0;
// Puntero a la subrutina que el parser está leyendo ahora; NULL si no está leyendo ninguna.
static Subrutina *subrutina_actual = NULL;
// Vale 1 mientras el parser está dentro de una subrutina, y 0 si no.
static int dentro_subrutina = 0;

/* ===== Contador de errores semánticos =====
 * Cada vez que algo no tiene sentido (estado no declarado, regla repetida...),
 * quien lo detecta imprime el error y llama a registrar_error().
 * Al terminar la Fase A, main pregunta total_errores(): si es mayor que 0, no ejecuta. */
// No recibe nada ni devuelve nada: solo cuenta un error.
void registrar_error(void) {
    // Suma 1 al contador de errores.
    errores_semanticos++;
// Fin de registrar_error.
}   
// Devuelve un número entero.
int total_errores(void) {
    // Devuelve cuántos errores se contaron.
    return errores_semanticos;
// Fin de total_errores.
}

/* ===== Guardar estados =====
 * El "doble camino": varias funciones de este archivo empiezan con
 * if (dentro_subrutina ...). Si el parser está leyendo una subrutina, el dato se
 * guarda en la subrutina; si no, en la mesa (la máquina). Así el parser usa las
 * mismas funciones para los dos casos. */
// Recibe el nombre del estado que hay que guardar.
void agregar_estado(char *nombre) {
    // ¿Estamos leyendo una subrutina? (&& = "y": las dos cosas tienen que cumplirse).
    if (dentro_subrutina && subrutina_actual != NULL) {
        // Si todavía cabe otro estado en la subrutina...
        if (subrutina_actual->cantidad_estados < MAX_ESTADOS) {
            // ...lo guarda en la primera casilla libre (la casilla número cantidad_estados).
            subrutina_actual->estados[subrutina_actual->cantidad_estados] = nombre;
            // Ahora hay un estado más.
            subrutina_actual->cantidad_estados++;

            // Avisa en pantalla que lo guardó (%s se reemplaza por el nombre).
            printf("Estado de subrutina guardado: %s\n", nombre);
        // Fin del if.
        }

        // Sale de la función: ya lo guardó en la subrutina, no hay que guardarlo en la máquina.
        return;
    // Fin del if (modo subrutina).
    }

    // Si no es subrutina, es la máquina. Si todavía cabe otro estado...
    if (maquina.cantidad_estados < MAX_ESTADOS) {
        // ...lo guarda en la primera casilla libre de la mesa.
        maquina.estados[maquina.cantidad_estados] = nombre;
        // Ahora hay un estado más.
        maquina.cantidad_estados++;

        // Avisa en pantalla que lo guardó.
        printf("Estado guardado: %s\n", nombre);
    // Fin del if.
    }
// Fin de agregar_estado.
}

/* ===== El archivador: de la mesa al archivador y de vuelta =====
 * terminar_maquina (Fase A, al cerrar la } de la máquina): guarda una copia de la mesa.
 * total_maquinas y cargar_maquina (Fase B, desde main): cuántas hay y poner una
 * de vuelta sobre la mesa para ejecutarla. */
// Guarda la máquina de la mesa en el archivador.
void terminar_maquina(void) {
    // Si todavía cabe otra máquina en el archivador...
    if (cantidad_maquinas < MAX_MAQUINAS) {
        // ...copia TODA la mesa en la primera casilla libre (el = copia el struct completo).
        maquinas[cantidad_maquinas] = maquina;
        /* poner la mesa (maquina) en la casilla libre del archivador */
        /* sumar 1 al contador del archivador */
        // Ahora hay una máquina más.
        cantidad_maquinas++;
    // Fin del if.
    }
// Fin de terminar_maquina.
}
// Devuelve un número entero.
int total_maquinas(void) {
    /* una línea: devolver el contador del archivador */
    // Devuelve cuántas máquinas hay en el archivador.
    return cantidad_maquinas;
// Fin de total_maquinas.
}
// Recibe i: el número de la máquina que hay que poner sobre la mesa.
void cargar_maquina(int i) {
    /* una línea: copiar la casilla i del archivador sobre la mesa */
    // Copia la máquina i del archivador sobre la mesa.
    maquina = maquinas[i];
// Fin de cargar_maquina.
}

/* ===== Preguntas para validar: ¿existe este estado? =====
 * El parser pregunta antes de usar un estado (en inicial, finales o transiciones).
 * Devuelve 1 si existe y 0 si no. También tiene el doble camino máquina/subrutina. */
// Recibe un nombre y devuelve 1 si ese estado existe, o 0 si no.
int existe_estado(char *nombre) {
    // ¿Estamos leyendo una subrutina?
    if (dentro_subrutina && subrutina_actual != NULL) {
        // Recorre los estados de la subrutina, uno por uno.
        for (int i = 0; i < subrutina_actual->cantidad_estados; i++) {
            // strcmp devuelve 0 si los dos textos son iguales: ¿este estado se llama igual?
            if (strcmp(subrutina_actual->estados[i], nombre) == 0) {
                // Sí: lo encontró, devuelve 1 y termina.
                return 1;
            // Fin del if.
            }
        // Fin del for.
        }

        // Recorrió todos y no lo encontró: devuelve 0.
        return 0;
    // Fin del if (modo subrutina).
    }

    // Si no es subrutina, recorre los estados de la máquina.
    for (int i = 0; i < maquina.cantidad_estados; i++) {
        // ¿Este estado se llama igual al que buscamos?
        if (strcmp(maquina.estados[i], nombre) == 0) {
            // Sí: devuelve 1.
            return 1;
        // Fin del if.
        }
    // Fin del for.
    }

    // No lo encontró: devuelve 0.
    return 0;
// Fin de existe_estado.
}

/* ===== El alfabeto =====
 * Solo la máquina tiene alfabeto (las subrutinas usan el de la máquina).
 * Los símbolos se guardan tal como vienen del .tm, con comillas: "'0'".
 * existe_simbolo lo usan el parser (validar transiciones) y el intérprete
 * (revisar que la entrada esté en el alfabeto). */
// Recibe un símbolo (con comillas, ej: '0') y lo guarda en el alfabeto.
void agregar_simbolo(char *simbolo) {
    // Si todavía cabe otro símbolo...
    if (maquina.cantidad_simbolos < MAX_SIMBOLOS) {
        // ...lo guarda en la primera casilla libre del alfabeto.
        maquina.simbolos[maquina.cantidad_simbolos] = simbolo;
        // Ahora hay un símbolo más.
        maquina.cantidad_simbolos++;

        // Avisa en pantalla que lo guardó.
        printf("Simbolo guardado: %s\n", simbolo);
    // Fin del if.
    }
// Fin de agregar_simbolo.
}

// Recibe un símbolo y devuelve 1 si está en el alfabeto, o 0 si no.
int existe_simbolo(char *simbolo) {
    // Recorre los símbolos del alfabeto, uno por uno.
    for (int i = 0; i < maquina.cantidad_simbolos; i++) {
        // ¿Este símbolo es igual al que buscamos?
        if (strcmp(maquina.simbolos[i], simbolo) == 0) {
            // Sí: devuelve 1.
            return 1;
        // Fin del if.
        }
    // Fin del for.
    }

    // No lo encontró: devuelve 0.
    return 0;
// Fin de existe_simbolo.
}

/* ===== Guardar una transición (una "regla") =====
 * Llena una ficha nueva con sus 5 datos: (estado, lee) -> (estado nuevo, escribe, mueve).
 * Doble camino: si se está leyendo una subrutina va a su tabla; si no, a la mesa.
 * En la mesa, la nota nace vacía (NULL); solo conectar() le pone una después.
 * No valida nada: el parser revisa todo ANTES de llamarla. */
// Recibe los 5 datos de una regla:
void agregar_transicion(
    // 1) el estado de origen,
    char *estado_origen,
    // 2) el símbolo que lee,
    char *simbolo_leido,
    // 3) el estado de destino,
    char *estado_destino,
    // 4) el símbolo que escribe,
    char *simbolo_escrito,
    // 5) y el movimiento.
    TipoMovimiento movimiento
) {
    // ¿Estamos leyendo una subrutina?
    if (dentro_subrutina && subrutina_actual != NULL) {

        // Si todavía cabe otra transición en la subrutina...
        if (
            // (la cantidad que ya tiene...
            subrutina_actual->cantidad_transiciones
            // ...tiene que ser menor que el máximo)
            < MAX_TRANSICIONES_SUBRUTINA
        ) {
            // i = la primera casilla libre de la lista de transiciones.
            int i = subrutina_actual->cantidad_transiciones;

            // Llena la casilla i con el estado de origen,
            subrutina_actual->transiciones[i].estado_origen = estado_origen;
            // el símbolo que lee,
            subrutina_actual->transiciones[i].simbolo_leido = simbolo_leido;
            // el estado de destino,
            subrutina_actual->transiciones[i].estado_destino = estado_destino;
            // el símbolo que escribe,
            subrutina_actual->transiciones[i].simbolo_escrito = simbolo_escrito;
            // y el movimiento.
            subrutina_actual->transiciones[i].movimiento = movimiento;

            // Ahora hay una transición más.
            subrutina_actual->cantidad_transiciones++;

            // Avisa en pantalla qué regla guardó (cada %s y %d se reemplaza por un dato, en orden).
            printf(
                "Transicion de subrutina guardada: "
                "%s, %s -> %s, %s, movimiento=%d\n",
                estado_origen,
                simbolo_leido,
                estado_destino,
                simbolo_escrito,
                movimiento
            );
        // Fin del if.
        }

        // Sale de la función: ya la guardó en la subrutina.
        return;
    // Fin del if (modo subrutina).
    }


    // Si no es subrutina, es la máquina. Si todavía cabe otra transición...
    if (maquina.cantidad_transiciones < MAX_TRANSICIONES) {
        // ...llena la primera casilla libre con el estado de origen,
        maquina.transiciones[maquina.cantidad_transiciones].estado_origen = estado_origen;
        // el símbolo que lee,
        maquina.transiciones[maquina.cantidad_transiciones].simbolo_leido = simbolo_leido;
        // el estado de destino,
        maquina.transiciones[maquina.cantidad_transiciones].estado_destino = estado_destino;
        // el símbolo que escribe,
        maquina.transiciones[maquina.cantidad_transiciones].simbolo_escrito = simbolo_escrito;
        // el movimiento,
        maquina.transiciones[maquina.cantidad_transiciones].movimiento = movimiento;
        // y la nota vacía (NULL): las reglas normales no tienen nota.
        maquina.transiciones[maquina.cantidad_transiciones].nota = NULL; /* inicializar nota como NULL */

        // Avisa en pantalla qué regla guardó.
        printf(
            "Transicion guardada: %s, %s -> %s, %s, movimiento=%d\n",
            estado_origen,
            simbolo_leido,
            estado_destino,
            simbolo_escrito,
            movimiento
        );

        // Ahora hay una transición más.
        maquina.cantidad_transiciones++;
    // Fin del if.
    }
// Fin de agregar_transicion.
}

/* ===== ¿Ya hay una regla para (estado, símbolo)? =====
 * Es la guardia del determinismo: si ya existe, agregar otra daría dos caminos
 * para la misma situación. La usan el parser y conectar() antes de agregar. */
// Devuelve 1 si ya hay una regla para (estado, símbolo), o 0 si no.
int existe_transicion(char *estado, char *simbolo) {
    // ¿Estamos leyendo una subrutina?
    if (dentro_subrutina && subrutina_actual != NULL) {

        // Recorre las transiciones de la subrutina:
        for (
            // i parte en 0,
            int i = 0;
            // sigue mientras i sea menor que la cantidad de transiciones,
            i < subrutina_actual->cantidad_transiciones;
            // y sube de 1 en 1.
            i++
        ) {
            // Pregunta dos cosas a la vez:
            if (
                // ¿el estado de origen de esta regla...
                strcmp(
                    // (el de la casilla i)
                    subrutina_actual->transiciones[i].estado_origen,
                    // ...es igual al estado buscado?
                    estado
                ) == 0
                // Y (&&) además...
                &&
                // ¿el símbolo que lee esta regla...
                strcmp(
                    subrutina_actual->transiciones[i].simbolo_leido,
                    // ...es igual al símbolo buscado?
                    simbolo
                ) == 0
            ) {
                // Las dos cosas se cumplen: ya existe esa regla, devuelve 1.
                return 1;
            // Fin del if.
            }
        // Fin del for.
        }

        // No la encontró: devuelve 0.
        return 0;
    // Fin del if (modo subrutina).
    }

    // Si no es subrutina, recorre las transiciones de la máquina.
    for (int i = 0; i < maquina.cantidad_transiciones; i++) {
        // ¿Esta regla tiene el mismo estado de origen...
        if (
            strcmp(maquina.transiciones[i].estado_origen, estado) == 0 &&
            // ...Y el mismo símbolo leído?
            strcmp(maquina.transiciones[i].simbolo_leido, simbolo) == 0
        ) {
            // Sí: ya existe, devuelve 1.
            return 1;
        // Fin del if.
        }
    // Fin del for.
    }

    // No la encontró: devuelve 0.
    return 0;
// Fin de existe_transicion.
}

/* ===== Buscar la regla para (estado, símbolo) =====
 * Parecida a existe_transicion, pero en vez de responder sí/no devuelve la ficha
 * misma (un puntero a ella), o NULL si no hay.
 * La usa el intérprete en cada paso de la Fase B, y conectar() para pegar la nota. */
// Devuelve un PUNTERO a la regla para (estado, símbolo), o NULL si no hay.
Transicion *buscar_transicion(char *estado, char *simbolo) {
    // Recorre las transiciones de la máquina.
    for (int i = 0; i < maquina.cantidad_transiciones; i++) {
        // ¿Esta regla tiene el mismo estado de origen...
        if (
            strcmp(maquina.transiciones[i].estado_origen, estado) == 0 &&
            // ...Y el mismo símbolo leído?
            strcmp(maquina.transiciones[i].simbolo_leido, simbolo) == 0
        ) {
            // Sí: devuelve la dirección de esa regla (el & da "dónde está guardada").
            return &maquina.transiciones[i];
        // Fin del if.
        }
    // Fin del for.
    }

    // No hay ninguna regla para ese par: devuelve NULL.
    return NULL;
// Fin de buscar_transicion.
}




/* ===== Estados finales =====
 * agregar_estado_final (Fase A): con el doble camino máquina/subrutina.
 * es_estado_final (Fase B): el intérprete la pregunta en cada vuelta del while
 * para saber si la máquina ya terminó (ACEPTA). */
// Recibe el nombre de un estado y lo agrega a la lista de finales.
void agregar_estado_final(char *nombre) {
    // ¿Estamos leyendo una subrutina?
    if (dentro_subrutina && subrutina_actual != NULL) {
        // Si todavía cabe otro final en la subrutina...
        if (subrutina_actual->cantidad_finales < MAX_FINALES) {
            // ...lo guarda en la casilla...
            subrutina_actual->finales[
                // ...número cantidad_finales (la primera libre)...
                subrutina_actual->cantidad_finales
            // ...de la lista de finales.
            ] = nombre;

            // Ahora hay un final más.
            subrutina_actual->cantidad_finales++;

            // Avisa en pantalla que lo guardó.
            printf(
                "Estado final de subrutina guardado: %s\n",
                nombre
            );
        // Fin del if.
        }

        // Sale de la función: ya lo guardó en la subrutina.
        return;
    // Fin del if (modo subrutina).
    }

    // Si no es subrutina, es la máquina. Si todavía cabe otro final...
    if (maquina.cantidad_finales < MAX_FINALES) {
        // ...lo guarda en la primera casilla libre.
        maquina.finales[maquina.cantidad_finales] = nombre;
        // Ahora hay un final más.
        maquina.cantidad_finales++;
    // Fin del if.
    }
// Fin de agregar_estado_final.
}

// Devuelve 1 si el estado está en la lista de finales, o 0 si no.
int es_estado_final(char *nombre) {
    // Recorre los finales de la máquina.
    for (int i = 0; i < maquina.cantidad_finales; i++) {
        // ¿Este final se llama igual que el estado preguntado?
        if (strcmp(maquina.finales[i], nombre) == 0) {
            // Sí: es final, devuelve 1.
            return 1;
        // Fin del if.
        }
    // Fin del for.
    }

    // No está en la lista: devuelve 0.
    return 0;
// Fin de es_estado_final.
}

/* ===== Estado inicial =====
 * definir_estado_inicial (Fase A): lo guarda en la subrutina o en la máquina.
 * obtener_estado_inicial (Fase B): el intérprete lo pide para saber dónde partir. */
// Recibe el nombre del estado inicial.
void definir_estado_inicial(char *nombre) {
    // ¿Estamos leyendo una subrutina?
    if (dentro_subrutina && subrutina_actual != NULL) {
        // Sí: lo guarda como inicial de la subrutina.
        subrutina_actual->estado_inicial = nombre;
        /* guardar nombre en el estado_inicial de la subrutina */
    // No:
    } else {
        // lo guarda como inicial de la máquina.
        maquina.estado_inicial = nombre;
    // Fin del if/else.
    }
// Fin de definir_estado_inicial.
}
// Devuelve un texto (char *): el nombre del estado inicial.
char *obtener_estado_inicial(void) {
    /* una línea: devolver (return) el campo estado_inicial de maquina */
    // Devuelve el estado inicial de la máquina que está sobre la mesa.
    return maquina.estado_inicial;
// Fin de obtener_estado_inicial.
}

/* ===== Empezar una máquina nueva (Fase A) =====
 * El parser la llama al leer "maquina Nombre {": limpia la mesa (todo en 0 o NULL)
 * para que no queden restos de la máquina anterior, y anota el nombre. */
// Recibe el nombre de la máquina nueva.
void iniciar_maquina(char *nombre) {
    // Crea una máquina vacía: {0} pone todo en 0 o NULL.
    Maquina vacia = {0};
    // La copia sobre la mesa: así se borra lo que hubiera de la máquina anterior.
    maquina = vacia;
    /* guardar "nombre" en el campo nombre de maquina */
    // Anota el nombre de la máquina nueva.
    maquina.nombre = nombre;
// Fin de iniciar_maquina.
}

/* ===================== SUBRUTINAS =====================
 * Una subrutina se guarda aparte, en su propia tabla, mientras el parser la lee.
 * No se ejecuta sola: cuando una máquina la llama (q1 -> mover(3) -> q2;),
 * insertar_subrutina pega copias de ella dentro de la máquina. */
// La tabla donde se guardan todas las subrutinas declaradas.
static Subrutina tabla_subrutinas[MAX_SUBRUTINAS];
// Cuántas subrutinas hay en la tabla. Parte en 0.
static int cantidad_subrutinas = 0;


/* agregar_subrutina: reserva una fila vacía en la tabla con el nombre y el parámetro.
 * buscar_subrutina: la encuentra por su nombre (o NULL si no existe); la usa el
 * parser cuando una transición llama a una subrutina. */
// Recibe el nombre y el parámetro de una subrutina nueva.
void agregar_subrutina(char *nombre, char *parametro) {
    // Si todavía cabe otra subrutina en la tabla...
    if (cantidad_subrutinas < MAX_SUBRUTINAS) {
        // ...anota su nombre en la primera fila libre,
        tabla_subrutinas[cantidad_subrutinas].nombre = nombre;
        // y su parámetro.
        tabla_subrutinas[cantidad_subrutinas].parametro = parametro;

        // Parte sin estados,
        tabla_subrutinas[cantidad_subrutinas].cantidad_estados = 0;
        // sin estado inicial (NULL),
        tabla_subrutinas[cantidad_subrutinas].estado_inicial = NULL;
        // sin finales,
        tabla_subrutinas[cantidad_subrutinas].cantidad_finales = 0;
        // y sin transiciones.
        tabla_subrutinas[cantidad_subrutinas].cantidad_transiciones = 0;

        // Avisa en pantalla que la guardó.
        printf("Subrutina guardada: %s\n", nombre);

        // Ahora hay una subrutina más.
        cantidad_subrutinas++;
    // Fin del if.
    }
// Fin de agregar_subrutina.
}
// Busca una subrutina por su nombre; devuelve un puntero a ella, o NULL si no está.
Subrutina *buscar_subrutina(char *nombre) {
    // Recorre la tabla de subrutinas.
    for (int i = 0; i < cantidad_subrutinas; i++) {
        // ¿Esta subrutina se llama igual que la buscada?
        if (strcmp(tabla_subrutinas[i].nombre, nombre) == 0) {
            // Sí: devuelve su dirección.
            return &tabla_subrutinas[i];
        // Fin del if.
        }
    // Fin del for.
    }

    // No la encontró: devuelve NULL.
    return NULL;
// Fin de buscar_subrutina.
}
/* ===== Ayudante 1: el nombre de un estado copiado =====
 * Arma un nombre único como "q1_mover2_s0": llamada desde q1, subrutina mover,
 * copia 2, estado s0. Así dos llamadas a la misma subrutina no chocan.
 * strdup hace una copia que sobrevive, porque texto muere al salir de la función. */
// Recibe 4 datos y devuelve un texto nuevo (char *).
char *nombre_copia(char *origen, char *subrutina, int copia, char *estado) {
    // Espacio temporal para armar el nombre (hasta 200 letras).
    char texto[200];
    // Arma el nombre con el molde "origen_subrutinaCOPIA_estado", ej: q1_mover2_s0.
    snprintf(texto, sizeof(texto), "%s_%s%d_%s", origen, subrutina, copia, estado);
    // Devuelve una COPIA del texto: "texto" se borra al salir de la función, la copia no.
    return strdup(texto);
// Fin de nombre_copia.
}
/* ===== Ayudante 2: el "salto" de un estado a otro =====
 * Crea una transición por cada símbolo del alfabeto que escribe lo mismo que lee
 * y no mueve el cabezal: la cinta queda igual y solo cambia el estado.
 * Si "desde" ya tenía una regla para algún símbolo, es ERROR SEMANTICO (habría
 * dos caminos). La nota, si viene, se pega en cada transición creada. */
// Recibe el estado desde donde se salta, el estado hacia donde se salta y una nota (o NULL).
void conectar(char *desde, char *hacia, char *nota) {
    // Recorre todos los símbolos del alfabeto: una regla por cada uno.
    for (int i = 0; i < maquina.cantidad_simbolos; i++) {
        // simbolo = el símbolo número i del alfabeto.
        char *simbolo = maquina.simbolos[i];

        // ¿"desde" ya tiene una regla para este símbolo?
        if (existe_transicion(desde, simbolo)) {
            // Sí: imprime el error...
            printf(
                "ERROR SEMANTICO: no se puede conectar (%s, %s) "
                "porque ya existe una transicion.\n",
                desde,
                simbolo
            // ...y lo cuenta.
            ); registrar_error(); 
                // Sale de la función sin conectar los demás símbolos.
                return;
                // No había regla:
                }else {
            // crea la regla del salto:
            agregar_transicion(
                // desde el estado "desde" (copia del nombre),
                strdup(desde),
                // leyendo este símbolo,
                simbolo,
                // hacia el estado "hacia" (copia del nombre),
                strdup(hacia),
                // escribiendo el MISMO símbolo (la cinta no cambia),
                simbolo,
                // y sin mover el cabezal.
                MOV_QUIETO
            );
            // Busca la regla que acaba de crear y la llama t...
            Transicion *t = buscar_transicion(desde, simbolo);
            // ...y le pega la nota (si la nota es NULL, queda sin nota).
            t->nota = nota;
        // Fin del if/else.
        }
    // Fin del for.
    }
// Fin de conectar.
}
/* ===== Pegar una subrutina dentro de la máquina =====
 * La llama el parser al leer "origen -> s(n) -> destino;". Pega n copias de la
 * subrutina s, en 5 partes: estados de cada copia, sus transiciones, unir cada
 * copia con la siguiente, entrar desde origen y salir hacia destino.
 * Al terminar, la subrutina ya es parte de la máquina: el intérprete solo ve
 * estados y transiciones normales, más las notas [entra a ...] y [sale de ...]. */
// Recibe: la subrutina s, cuántas copias (n), el estado de origen y el de destino.
void insertar_subrutina(Subrutina *s, int n, char *origen, char *destino) {
    /* crear los estados de cada copia */
    // (a) Para cada copia r, de la 1 a la n...
    for (int r = 1; r <= n; r++) {
        // ...y para cada estado i de la subrutina...
        for (int i = 0; i < s->cantidad_estados; i++) {
            // ...crea el estado renombrado (ej: q1_mover1_s0).
            agregar_estado( nombre_copia(origen, s->nombre, r, s->estados[i]) );
        // Fin del for de estados.
        }
    // Fin del for de copias.
    }
        /* copiar las transiciones de cada copia */
    // (b) Para cada copia r...
    for (int r = 1; r <= n; r++) {
        // ...y para cada transición i de la subrutina...
        for (int i = 0; i < s->cantidad_transiciones; i++) {
            // t = la regla número i de la subrutina (un atajo para escribir menos).
            Transicion *t = &s->transiciones[i];

            // Crea la regla en la máquina, con los estados renombrados:
            agregar_transicion(
                // origen renombrado,
                nombre_copia(origen, s->nombre, r, t->estado_origen), 
                // el mismo símbolo leído,
                t->simbolo_leido,
                // destino renombrado,
                nombre_copia(origen, s->nombre, r, t->estado_destino),
                // el mismo símbolo escrito,
                t->simbolo_escrito,
                // y el mismo movimiento.
                t->movimiento
            );
        // Fin del for de transiciones.
        }
    // Fin del for de copias.
    }
    /* unir el final de cada copia con el inicio de la siguiente */
    // (c) Para cada copia r, MENOS la última (por eso r < n)...
    for (int r = 1; r < n; r++) {
        // ...y para cada estado final de la subrutina...
        for (int i = 0; i < s->cantidad_finales; i++) {
            // ...salta desde el final de la copia r...
            conectar( nombre_copia(origen, s->nombre, r, s->finales[i]),
                      // ...hasta el inicio de la copia r + 1, sin nota.
                      nombre_copia(origen, s->nombre, r + 1, s->estado_inicial), NULL );
        // Fin del for de finales.
        }
    // Fin del for de copias.
    }

    /* entrar: desde el origen al inicio de la copia 1 */
    // (d) Espacio para armar el texto de la nota de entrada.
    char entrada[100];                                                          
 // Arma la nota, ej: "entra a mover(3)".
 snprintf(entrada, sizeof(entrada), "entra a %s(%d)", s->nombre, n);           
    // Salta desde el origen hasta el inicio de la copia 1, con la nota de entrada.
    conectar( origen, nombre_copia(origen, s->nombre, 1, s->estado_inicial), strdup(entrada) );  

    /* salir: desde cada final de la última copia al destino */
    // (e) Espacio para armar el texto de la nota de salida.
    char salida[100];                                                           
    // Arma la nota, ej: "sale de mover".
    snprintf(salida, sizeof(salida), "sale de %s", s->nombre);                      
    // Para cada estado final de la subrutina...
    for (int i = 0; i < s->cantidad_finales; i++) {
        // ...salta desde ese final en la ÚLTIMA copia (la n)...
        conectar( nombre_copia(origen, s->nombre, n, s->finales[i]),
                  // ...hasta el destino...
                  destino,
                  // ...con la nota de salida.
                  strdup(salida)                             
                );
    // Fin del for.
    }
// Fin de insertar_subrutina.
}

/* ===== ¿La subrutina usa símbolos que la máquina conoce? =====
 * Revisa que cada símbolo que lee o escribe la subrutina esté en el alfabeto de la
 * máquina. Hoy la llama la regla vieja "usa X(n);" de turing.y. */
// Devuelve 1 si todos los símbolos de la subrutina están en el alfabeto, o 0 si no.
int validar_alfabeto_subrutina(Subrutina *s) {
    // Parte suponiendo que está todo bien (1).
    int valida = 1;

    // Recorre las transiciones de la subrutina.
    for (int i = 0; i < s->cantidad_transiciones; i++) {
        // t = la regla número i (atajo).
        Transicion *t = &s->transiciones[i];

        // Si el símbolo que lee NO está en el alfabeto...
        if (!existe_simbolo(t->simbolo_leido)) {
            // ...imprime el error...
            printf(
                "ERROR SEMANTICO: la subrutina '%s' usa el simbolo leido %s, "
                "que no pertenece al alfabeto de la maquina.\n",
                s->nombre,
                t->simbolo_leido
            // ...y lo cuenta.
            ); registrar_error(); 

            // Anota que hubo un problema (pero sigue revisando, para mostrar todos los errores).
            valida = 0;
        // Fin del if.
        }

        // Si el símbolo que escribe NO está en el alfabeto...
        if (!existe_simbolo(t->simbolo_escrito)) {
            // ...imprime el error...
            printf(
                "ERROR SEMANTICO: la subrutina '%s' usa el simbolo escrito %s, "
                "que no pertenece al alfabeto de la maquina.\n",
                s->nombre,
                t->simbolo_escrito
            // ...y lo cuenta.
            ); registrar_error(); 

            // Anota que hubo un problema.
            valida = 0;
        // Fin del if.
        }
    // Fin del for.
    }

    // Devuelve 1 si no hubo problemas, o 0 si hubo alguno.
    return valida;
// Fin de validar_alfabeto_subrutina.
}

/* ===== El "modo subrutina" del parser =====
 * iniciar_subrutina: al leer "subrutina X {", crea su fila y activa el modo
 * subrutina; desde ahí, el doble camino de agregar_* guarda en la subrutina.
 * terminar_subrutina: al cerrar su }, vuelve al modo máquina.
 * estamos_en_subrutina: el parser pregunta en qué modo está. */
// Recibe el nombre y el parámetro de la subrutina que empieza.
void iniciar_subrutina(char *nombre, char *parametro) {
    // La guarda en la tabla.
    agregar_subrutina(nombre, parametro);
    // Anota cuál es la subrutina que se está leyendo.
    subrutina_actual = buscar_subrutina(nombre);
    // Activa el modo subrutina: desde ahora, agregar_* guarda en ella.
    dentro_subrutina = 1;
// Fin de iniciar_subrutina.
}

// Termina el modo subrutina.
void terminar_subrutina(void) {
    // Desactiva el modo subrutina.
    dentro_subrutina = 0;
    // Ya no hay subrutina actual.
    subrutina_actual = NULL;
// Fin de terminar_subrutina.
}
// Devuelve 1 si estamos en modo subrutina, o 0 si no.
int estamos_en_subrutina(void) {
    // Devuelve el valor de dentro_subrutina.
    return dentro_subrutina;
// Fin de estamos_en_subrutina.
}

/* ===== Mecanismo VIEJO de subrutinas (pendiente de eliminar) =====
 * Lo usa la regla vieja "usa X(n);". Pega las copias ANTES de la máquina y cambia
 * su estado inicial a la primera copia, así que la subrutina siempre corre al
 * principio y no se puede llamar en medio. Lo reemplaza insertar_subrutina. */
// (VIEJA) Recibe la subrutina y cuántas veces repetirla.
int expandir_subrutina(Subrutina *s, int repeticiones) {
    // Si se pidieron 0 repeticiones o menos...
    if (repeticiones <= 0) {
        // ...imprime el error...
        printf(
            "ERROR SEMANTICO: la cantidad de repeticiones debe ser mayor que 0.\n"
        // ...y lo cuenta.
        ); registrar_error(); 
        // Termina devolviendo 0 (falló).
        return 0;
    // Fin del if.
    }

    // Guarda cuál era el estado inicial de la máquina, para volver a él al final.
    char *inicio_maquina = maquina.estado_inicial;

    // Para cada repetición r, de la 1 a la que se pidió...
    for (int r = 1; r <= repeticiones; r++) {

        // Avisa en pantalla qué repetición está armando.
        printf(
            "Expansion %d de la subrutina %s:\n",
            r,
            s->nombre
        );

        /* 1. Crear los estados de esta copia */
        // 1) Para cada estado de la subrutina...
        for (int i = 0; i < s->cantidad_estados; i++) {
            // Espacio para armar el nombre nuevo.
            char nombre_nuevo[200];

            // Arma el nombre con el molde "subrutina_r_estado", ej: mover_1_s0.
            snprintf(
                nombre_nuevo,
                sizeof(nombre_nuevo),
                "%s_%d_%s",
                s->nombre,
                r,
                s->estados[i]
            );

            // Hace una copia que sobreviva a la función.
            char *estado_generado = strdup(nombre_nuevo);

            // Guarda el estado nuevo en la máquina.
            agregar_estado(estado_generado);

            // Avisa en pantalla qué estado generó.
            printf(
                "  Estado generado: %s\n",
                estado_generado
            );
        // Fin del for de estados.
        }

        /* 2. Copiar las transiciones usando los nuevos nombres */
        // 2) Para cada transición de la subrutina...
        for (int i = 0; i < s->cantidad_transiciones; i++) {
            // original = la regla número i de la subrutina (atajo).
            Transicion *original = &s->transiciones[i];

            // Espacio para el nombre nuevo del origen.
            char origen_nuevo[200];
            // Espacio para el nombre nuevo del destino.
            char destino_nuevo[200];

            // Arma el nombre nuevo del origen.
            snprintf(
                origen_nuevo,
                sizeof(origen_nuevo),
                "%s_%d_%s",
                s->nombre,
                r,
                original->estado_origen
            );

            // Arma el nombre nuevo del destino.
            snprintf(
                destino_nuevo,
                sizeof(destino_nuevo),
                "%s_%d_%s",
                s->nombre,
                r,
                original->estado_destino
            );

            // Copia del origen que sobrevive.
            char *origen = strdup(origen_nuevo);
            // Copia del destino que sobrevive.
            char *destino = strdup(destino_nuevo);

            // Si todavía no hay regla para (origen nuevo, símbolo)...
            if (!existe_transicion(origen, original->simbolo_leido)) {
                // ...crea la regla con los estados renombrados.
                agregar_transicion(
                    origen,
                    original->simbolo_leido,
                    destino,
                    original->simbolo_escrito,
                    original->movimiento
                );
            // Si ya había:
            } else {
                // imprime el error de colisión...
                printf(
                    "ERROR SEMANTICO: colision al expandir (%s, %s).\n",
                    origen,
                    original->simbolo_leido
                // ...lo cuenta...
                ); registrar_error(); 
                // ...y termina devolviendo 0.
                return 0;
            // Fin del if/else.
            }
        // Fin del for de transiciones.
        }
    // Fin del for de repeticiones.
    }

    /* 3. Conectar una copia con la siguiente */
    // 3) Para cada repetición menos la última...
    for (int r = 1; r < repeticiones; r++) {

        // ...y para cada final de la subrutina...
        for (int f = 0; f < s->cantidad_finales; f++) {

            // Espacio para el nombre del final de esta copia.
            char final_actual[200];
            // Espacio para el nombre del inicio de la copia siguiente.
            char inicial_siguiente[200];

            // Arma el nombre del final de la copia r.
            snprintf(
                final_actual,
                sizeof(final_actual),
                "%s_%d_%s",
                s->nombre,
                r,
                s->finales[f]
            );

            // Arma el nombre del inicio de la copia r + 1.
            snprintf(
                inicial_siguiente,
                sizeof(inicial_siguiente),
                "%s_%d_%s",
                s->nombre,
                r + 1,
                s->estado_inicial
            );

            // Para cada símbolo del alfabeto...
            for (int j = 0; j < maquina.cantidad_simbolos; j++) {

                // simbolo = el símbolo número j.
                char *simbolo = maquina.simbolos[j];

                // Si ya hay regla para (final, símbolo)...
                if (existe_transicion(final_actual, simbolo)) {
                    // ...imprime el error...
                    printf(
                        "ERROR SEMANTICO: no se puede conectar (%s, %s) "
                        "porque ya existe una transicion.\n",
                        final_actual,
                        simbolo
                    // ...lo cuenta...
                    ); registrar_error(); 

                    // ...y termina devolviendo 0.
                    return 0;
                // Fin del if.
                }

                // Crea el salto: del final de la copia r al inicio de la siguiente, sin cambiar la cinta.
                agregar_transicion(
                    strdup(final_actual),
                    simbolo,
                    strdup(inicial_siguiente),
                    simbolo,
                    MOV_QUIETO
                );
            // Fin del for de símbolos.
            }
        // Fin del for de finales.
        }
    // Fin del for de repeticiones.
    }

    /* 4. Conectar la ultima copia con el inicio original de la maquina */
    // 4) Para cada final de la subrutina...
    for (int f = 0; f < s->cantidad_finales; f++) {

        // Espacio para el nombre del final de la última copia.
        char ultimo_final[200];

        // Arma ese nombre.
        snprintf(
            ultimo_final,
            sizeof(ultimo_final),
            "%s_%d_%s",
            s->nombre,
            repeticiones,
            s->finales[f]
        );

        // Para cada símbolo del alfabeto...
        for (int j = 0; j < maquina.cantidad_simbolos; j++) {

            // simbolo = el símbolo número j.
            char *simbolo = maquina.simbolos[j];

            // Si ya hay regla para (último final, símbolo)...
            if (existe_transicion(ultimo_final, simbolo)) {
                // ...imprime el error...
                printf(
                    "ERROR SEMANTICO: no se puede conectar (%s, %s) "
                    "con la maquina porque ya existe una transicion.\n",
                    ultimo_final,
                    simbolo
                // ...lo cuenta...
                ); registrar_error(); 

                // ...y termina devolviendo 0.
                return 0;
            // Fin del if.
            }

            // Crea el salto: del final de la última copia al estado inicial ORIGINAL de la máquina.
            agregar_transicion(
                strdup(ultimo_final),
                simbolo,
                inicio_maquina,
                simbolo,
                MOV_QUIETO
            );
        // Fin del for de símbolos.
        }
    // Fin del for de finales.
    }

    /* 5. Hacer que la ejecucion comience en la primera copia */
    // 5) Espacio para el nombre del inicio de la primera copia.
    char primer_inicio[200];

    // Arma ese nombre, ej: mover_1_s0.
    snprintf(
        primer_inicio,
        sizeof(primer_inicio),
        "%s_1_%s",
        s->nombre,
        s->estado_inicial
    );

    // Cambia el estado inicial de la máquina: ahora parte en la primera copia.
    maquina.estado_inicial = strdup(primer_inicio);

    // Avisa en pantalla el nuevo estado inicial.
    printf(
        "Nuevo estado inicial por composicion: %s\n",
        maquina.estado_inicial
    );

    // Devuelve 1: salió bien.
    return 1;
// Fin de expandir_subrutina.
}
