/* turing.h: el "contrato" compartido por todo el proyecto.
 * Define cómo son los datos (movimiento, transición, subrutina, máquina) y anuncia
 * las funciones que turing.c e interprete.c ofrecen a los demás archivos (prototipos). */

/* Guardia de inclusión: si este archivo se incluye dos veces en el mismo .c,
 * la segunda vez se salta todo (si no, C reclamaría tipos definidos dos veces). */
// Si TURING_H todavía NO está definido, sigue leyendo; si ya lo estaba, salta todo hasta el #endif.
#ifndef TURING_H
// Define TURING_H, para que la próxima vez que alguien incluya este archivo se lo salte.
#define TURING_H

/* ===== Límites del sistema =====
 * Tamaños máximos de los arreglos (cuántos estados, símbolos, reglas... caben).
 * TAM_CINTA es solo el tamaño INICIAL: la cinta crece si hace falta.
 * MAX_LARGO_SIMBOLO: largo máximo de un símbolo de varios caracteres.
 * MAX_PASOS: el freno contra bucles infinitos (resultado DETENIDA). */
// Máximo de estados que puede tener una máquina o una subrutina.
#define MAX_ESTADOS 100
// Máximo de símbolos que puede tener el alfabeto.
#define MAX_SIMBOLOS 100
// Máximo de transiciones (reglas) que puede tener una máquina.
#define MAX_TRANSICIONES 100
// Cantidad de celdas con que PARTE la cinta (después puede crecer).
#define TAM_CINTA 100
// Largo máximo de un símbolo de la cinta (por ejemplo 'abc' tiene largo 3).
#define MAX_LARGO_SIMBOLO 50
// Máximo de estados finales.
#define MAX_FINALES 100
// Máximo de subrutinas que se pueden declarar en un archivo .tm.
#define MAX_SUBRUTINAS 20
// Máximo de transiciones dentro de una subrutina.
#define MAX_TRANSICIONES_SUBRUTINA 100
// Máximo de máquinas en un mismo archivo .tm.
#define MAX_MAQUINAS 10
// Máximo de pasos antes de detener la ejecución (para no quedar en un bucle infinito).
#define MAX_PASOS 10000

/* ===== TipoMovimiento =====
 * Hacia dónde se mueve el cabezal después de escribir. Un enum le pone nombre a
 * números: MOV_IZQ = 0, MOV_DER = 1, MOV_QUIETO = 2 (por eso la traza de
 * depuración dice "movimiento=1"). El parser lo llena y el intérprete lo usa. */
// Empieza un enum: una lista de nombres que en realidad valen 0, 1, 2...
typedef enum {
    // Moverse a la izquierda (vale 0).
    MOV_IZQ,
    // Moverse a la derecha (vale 1).
    MOV_DER,
    // Quedarse quieto (vale 2).
    MOV_QUIETO
// Le ponemos nombre al tipo nuevo: TipoMovimiento.
} TipoMovimiento;


/* ===== Transicion: una regla de la máquina =====
 * Se lee: "si estoy en estado_origen y leo simbolo_leido, escribo simbolo_escrito,
 * me muevo según movimiento y paso a estado_destino".
 * Los símbolos se guardan con comillas ("'0'"), tal como vienen del .tm.
 * nota: texto opcional para la traza ([entra a mover(3)] / [sale de mover]);
 * vale NULL en las reglas normales. Es un molde: los valores se llenan en
 * agregar_transicion, no aquí. */
// Empieza el molde de una transición (un struct junta varios datos en uno solo).
typedef struct {
    // Estado en el que tiene que estar la máquina para usar esta regla (ej: q0).
    char *estado_origen;
    // Símbolo que tiene que leer, guardado con comillas (ej: '0').
    char *simbolo_leido;
    // Estado al que pasa la máquina después (ej: q1).
    char *estado_destino;
    // Símbolo que escribe en la celda, con comillas (ej: '1').
    char *simbolo_escrito;
    // Hacia dónde mueve el cabezal: MOV_IZQ, MOV_DER o MOV_QUIETO.
    TipoMovimiento movimiento;
    // Texto opcional para la traza (ej: "entra a mover(3)"); vale NULL si la regla no tiene nota.
    char *nota; /* para guardar la nota de la transición */
// El molde se llama Transicion.
} Transicion;


/* Representación de una subrutina */
/* ===== Subrutina: un pedazo de máquina reutilizable =====
 * Tiene estados, inicial, finales y transiciones, pero NO alfabeto propio
 * (usa el de la máquina que la llama) y no se ejecuta sola: insertar_subrutina
 * pega copias de ella dentro de una máquina. Cada arreglo va con su contador
 * (cantidad_...), que dice cuántas casillas están ocupadas. */


// Empieza el molde de una subrutina.
typedef struct {
    // Nombre de la subrutina (ej: mover).
    char *nombre;
    // Nombre de su parámetro (ej: n), o NULL si no tiene parámetro.
    char *parametro;

    // Lista con los nombres de los estados de la subrutina.
    char *estados[MAX_ESTADOS];
    // Cuántos estados hay guardados en esa lista.
    int cantidad_estados;

    // Nombre del estado inicial de la subrutina.
    char *estado_inicial;

    // Lista con los estados finales de la subrutina.
    char *finales[MAX_FINALES];
    // Cuántos finales hay guardados.
    int cantidad_finales;

    // Lista con las transiciones (reglas) de la subrutina.
    Transicion transiciones[MAX_TRANSICIONES_SUBRUTINA];
    // Cuántas transiciones hay guardadas.
    int cantidad_transiciones;
// El molde se llama Subrutina.
} Subrutina;

/* ===== Maquina: todo lo que define una máquina de Turing =====
 * Nombre, alfabeto (simbolos), estados, transiciones, estado inicial y finales.
 * En turing.c hay una "mesa" (la máquina que se arma o se ejecuta) y un
 * "archivador" (las máquinas terminadas), ambos de este tipo.
 * Lo que NO está aquí es la cinta ni el estado actual de la ejecución: eso es
 * de interprete.c, porque cambia en cada paso. */
// Empieza el molde de una máquina.
typedef struct {
    // Nombre de la máquina (ej: Complemento).
    char *nombre;
    // El alfabeto: lista de símbolos permitidos, guardados con comillas.
    char *simbolos[MAX_SIMBOLOS];
    // Cuántos símbolos tiene el alfabeto.
    int cantidad_simbolos;

    // Lista con los nombres de los estados.
    char *estados[MAX_ESTADOS];
    // Cuántos estados hay.
    int cantidad_estados;
    // Lista con las transiciones (reglas) de la máquina.
    Transicion transiciones[MAX_TRANSICIONES];
    // Cuántas transiciones hay.
    int cantidad_transiciones;

    // Nombre del estado en el que parte la ejecución.
    char *estado_inicial;

    // Lista de estados finales: si la máquina llega a uno, ACEPTA.
    char *finales[MAX_FINALES];
    // Cuántos estados finales hay.
    int cantidad_finales;
// El molde se llama Maquina.
} Maquina;

/* =====================================================================
 * PROTOTIPOS: las funciones que otros archivos pueden llamar.
 * Aquí solo se ANUNCIAN (terminan en ;); se escriben en turing.c o interprete.c.
 * Así turing.y, main.c e interprete.c pueden usarlas sin tocar los datos
 * privados (static) directamente.
 * ===================================================================== */

/* Contador de errores semánticos (turing.c).
 * Quien detecta un error llama a registrar_error; main pregunta total_errores
 * al terminar la Fase A para decidir si ejecuta. */
// Suma 1 al contador de errores semánticos. No recibe nada ni devuelve nada (void).
void registrar_error(void);
// Devuelve cuántos errores semánticos hubo (un número entero, int).
int total_errores(void);

/* Guardar y consultar las partes de la máquina (turing.c, Fase A).
 * Patrón: agregar_X guarda; existe_X responde 1 (sí) o 0 (no) y sirve para validar. */
// Guarda un estado nuevo con ese nombre.
void agregar_estado(char *nombre);
// Devuelve 1 si existe un estado con ese nombre, y 0 si no.
int existe_estado(char *nombre);

// Guarda un símbolo nuevo en el alfabeto.
void agregar_simbolo(char *simbolo);
// Devuelve 1 si el símbolo está en el alfabeto, y 0 si no.
int existe_simbolo(char *simbolo);

// Guarda una transición nueva. Recibe sus 5 datos:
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
);
/* existe_transicion: la guardia del determinismo (¿ya hay regla para este par?).
 * buscar_transicion: devuelve la regla misma (o NULL); la usa el intérprete en
 * cada paso de la Fase B. */
// Devuelve 1 si ya hay una regla para (estado, símbolo), y 0 si no.
int existe_transicion(char *estado, char *simbolo);
// Devuelve un puntero a la regla para (estado, símbolo), o NULL si no hay ninguna.
Transicion *buscar_transicion(char *estado, char *simbolo);

/* Estado inicial y finales: definir/agregar en la Fase A (parser);
 * obtener/es_estado_final en la Fase B (intérprete). */
// Guarda cuál es el estado inicial.
void definir_estado_inicial(char *nombre);
// Devuelve el nombre del estado inicial (es un texto, por eso char *).
char *obtener_estado_inicial(void);
// Agrega un estado a la lista de finales.
void agregar_estado_final(char *nombre);
// Devuelve 1 si el estado es final, y 0 si no.
int es_estado_final(char *nombre);
/* Ciclo de vida de una máquina: iniciar (limpiar la mesa) y terminar (guardarla
 * en el archivador) en la Fase A; total_maquinas y cargar_maquina las usa main
 * en la Fase B para ejecutarlas una por una. */
// Limpia la mesa y empieza una máquina nueva con ese nombre.
void iniciar_maquina(char *nombre);
// Guarda una copia de la máquina de la mesa en el archivador.
void terminar_maquina(void);
// Devuelve cuántas máquinas hay en el archivador.
int total_maquinas(void);
// Pone sobre la mesa la máquina número i del archivador.
void cargar_maquina(int i);

/* El intérprete (interprete.c, Fase B): preparar y mostrar la cinta, traducir
 * símbolos (agregarles comillas), aplicar una regla y ejecutar la máquina completa. */
// Prepara la cinta con la entrada (const: la función promete no modificar ese texto).
void inicializar_cinta(const char *entrada);
// Imprime la cinta, marcando con [ ] la celda del cabezal.
void mostrar_cinta();
// Imprime la cinta final, sin corchetes ni espacios.
void mostrar_cinta_final(void);
// Copia un símbolo agregándole comillas: 0 se convierte en '0'.
void convertir_simbolo(const char *simbolo,
    // resultado: el arreglo donde queda el símbolo con comillas (+2 porque las comillas ocupan 2 lugares).
    char resultado[MAX_LARGO_SIMBOLO + 2]);
// Aplica una transición: escribe, mueve el cabezal y agranda la cinta si hace falta.
void ejecutar_transicion(Transicion *t);
// Ejecuta la máquina completa, paso a paso, hasta que termina.
void ejecutar_maquina();
/* Subrutinas (turing.c, Fase A): guardarlas y buscarlas por nombre, el "modo
 * subrutina" del parser (iniciar/terminar/estamos_en), y insertar_subrutina, que
 * pega n copias entre un estado de origen y uno de destino (q1 -> mover(3) -> q2;). */
// Guarda una subrutina nueva con su nombre y su parámetro.
void agregar_subrutina(char *nombre, char *parametro);
// Busca una subrutina por su nombre; devuelve un puntero a ella, o NULL si no existe.
Subrutina *buscar_subrutina(char *nombre);
// Crea la subrutina y activa el "modo subrutina" del parser.
void iniciar_subrutina(char *nombre, char *parametro);
// Sale del modo subrutina (vuelve al modo máquina).
void terminar_subrutina(void);
// Devuelve 1 si el parser está leyendo una subrutina, y 0 si no.
int estamos_en_subrutina(void);
// Pega n copias de la subrutina s entre el estado origen y el estado destino.
void insertar_subrutina(Subrutina *s, int n, char *origen, char *destino);

/* Usadas por la forma VIEJA "usa X(n);" (pendiente de eliminar):
 * revisar el alfabeto de la subrutina y pegarla antes de la máquina. */
// Devuelve 1 si todos los símbolos de la subrutina están en el alfabeto, y 0 si no.
int validar_alfabeto_subrutina(Subrutina *s);
// Mecanismo viejo: pega la subrutina antes de la máquina; devuelve 1 si salió bien y 0 si no.
int expandir_subrutina(Subrutina *s, int repeticiones);

/* Fin de la guardia de inclusión (el #ifndef del principio). */
// Aquí termina lo que empezó en el #ifndef TURING_H.
#endif
