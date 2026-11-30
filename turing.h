/* turing.h: el "contrato" compartido por todo el proyecto.
 * Define cómo son los datos (movimiento, transición, subrutina, máquina) y anuncia
 * las funciones que turing.c e interprete.c ofrecen a los demás archivos (prototipos). */

/* Guardia de inclusión: si este archivo se incluye dos veces en el mismo .c,
 * la segunda vez se salta todo (si no, C reclamaría tipos definidos dos veces). */
#ifndef TURING_H
#define TURING_H

/* ===== Límites del sistema =====
 * Tamaños máximos de los arreglos (cuántos estados, símbolos, reglas... caben).
 * TAM_CINTA es solo el tamaño INICIAL: la cinta crece si hace falta.
 * MAX_LARGO_SIMBOLO: largo máximo de un símbolo de varios caracteres.
 * MAX_PASOS: el freno contra bucles infinitos (resultado DETENIDA). */
#define MAX_ESTADOS 100
#define MAX_SIMBOLOS 100
#define MAX_TRANSICIONES 100
#define TAM_CINTA 100
#define MAX_LARGO_SIMBOLO 50
#define MAX_FINALES 100
#define MAX_SUBRUTINAS 20
#define MAX_TRANSICIONES_SUBRUTINA 100
#define MAX_MAQUINAS 10
#define MAX_PASOS 10000

/* ===== TipoMovimiento =====
 * Hacia dónde se mueve el cabezal después de escribir. Un enum le pone nombre a
 * números: MOV_IZQ = 0, MOV_DER = 1, MOV_QUIETO = 2 (por eso la traza de
 * depuración dice "movimiento=1"). El parser lo llena y el intérprete lo usa. */
typedef enum {
    MOV_IZQ,
    MOV_DER,
    MOV_QUIETO
} TipoMovimiento;


/* ===== Transicion: una regla de la máquina =====
 * Se lee: "si estoy en estado_origen y leo simbolo_leido, escribo simbolo_escrito,
 * me muevo según movimiento y paso a estado_destino".
 * Los símbolos se guardan con comillas ("'0'"), tal como vienen del .tm.
 * nota: texto opcional para la traza ([entra a mover(3)] / [sale de mover]);
 * vale NULL en las reglas normales. Es un molde: los valores se llenan en
 * agregar_transicion, no aquí. */
typedef struct {
    char *estado_origen;
    char *simbolo_leido;
    char *estado_destino;
    char *simbolo_escrito;
    TipoMovimiento movimiento;
    char *nota; /* para guardar la nota de la transición */
} Transicion;


/* Representación de una subrutina */
/* ===== Subrutina: un pedazo de máquina reutilizable =====
 * Tiene estados, inicial, finales y transiciones, pero NO alfabeto propio
 * (usa el de la máquina que la llama) y no se ejecuta sola: insertar_subrutina
 * pega copias de ella dentro de una máquina. Cada arreglo va con su contador
 * (cantidad_...), que dice cuántas casillas están ocupadas. */


typedef struct {
    char *nombre;
    char *parametro;

    char *estados[MAX_ESTADOS];
    int cantidad_estados;

    char *estado_inicial;

    char *finales[MAX_FINALES];
    int cantidad_finales;

    Transicion transiciones[MAX_TRANSICIONES_SUBRUTINA];
    int cantidad_transiciones;
} Subrutina;

/* ===== Maquina: todo lo que define una máquina de Turing =====
 * Nombre, alfabeto (simbolos), estados, transiciones, estado inicial y finales.
 * En turing.c hay una "mesa" (la máquina que se arma o se ejecuta) y un
 * "archivador" (las máquinas terminadas), ambos de este tipo.
 * Lo que NO está aquí es la cinta ni el estado actual de la ejecución: eso es
 * de interprete.c, porque cambia en cada paso. */
typedef struct {
    char *nombre;
    char *simbolos[MAX_SIMBOLOS];
    int cantidad_simbolos;

    char *estados[MAX_ESTADOS];
    int cantidad_estados;
    Transicion transiciones[MAX_TRANSICIONES];
    int cantidad_transiciones;

    char *estado_inicial;

    char *finales[MAX_FINALES];
    int cantidad_finales;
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
void registrar_error(void);
int total_errores(void);

/* Guardar y consultar las partes de la máquina (turing.c, Fase A).
 * Patrón: agregar_X guarda; existe_X responde 1 (sí) o 0 (no) y sirve para validar. */
void agregar_estado(char *nombre);
int existe_estado(char *nombre);

void agregar_simbolo(char *simbolo);
int existe_simbolo(char *simbolo);

void agregar_transicion(
    char *estado_origen,
    char *simbolo_leido,
    char *estado_destino,
    char *simbolo_escrito,
    TipoMovimiento movimiento
);
/* existe_transicion: la guardia del determinismo (¿ya hay regla para este par?).
 * buscar_transicion: devuelve la regla misma (o NULL); la usa el intérprete en
 * cada paso de la Fase B. */
int existe_transicion(char *estado, char *simbolo);
Transicion *buscar_transicion(char *estado, char *simbolo);

/* Estado inicial y finales: definir/agregar en la Fase A (parser);
 * obtener/es_estado_final en la Fase B (intérprete). */
void definir_estado_inicial(char *nombre);
char *obtener_estado_inicial(void);
void agregar_estado_final(char *nombre);
int es_estado_final(char *nombre);
/* Ciclo de vida de una máquina: iniciar (limpiar la mesa) y terminar (guardarla
 * en el archivador) en la Fase A; total_maquinas y cargar_maquina las usa main
 * en la Fase B para ejecutarlas una por una. */
void iniciar_maquina(char *nombre);
void terminar_maquina(void);
int total_maquinas(void);
void cargar_maquina(int i);

/* El intérprete (interprete.c, Fase B): preparar y mostrar la cinta, traducir
 * símbolos (agregarles comillas), aplicar una regla y ejecutar la máquina completa. */
void inicializar_cinta(const char *entrada);
void mostrar_cinta();
void mostrar_cinta_final(void);
void convertir_simbolo(const char *simbolo,
    char resultado[MAX_LARGO_SIMBOLO + 2]);
void ejecutar_transicion(Transicion *t);
void ejecutar_maquina();
/* Subrutinas (turing.c, Fase A): guardarlas y buscarlas por nombre, el "modo
 * subrutina" del parser (iniciar/terminar/estamos_en), y insertar_subrutina, que
 * pega n copias entre un estado de origen y uno de destino (q1 -> mover(3) -> q2;). */
void agregar_subrutina(char *nombre, char *parametro);
Subrutina *buscar_subrutina(char *nombre);
void iniciar_subrutina(char *nombre, char *parametro);
void terminar_subrutina(void);
int estamos_en_subrutina(void);
void insertar_subrutina(Subrutina *s, int n, char *origen, char *destino);

/* Usadas por la forma VIEJA "usa X(n);" (pendiente de eliminar):
 * revisar el alfabeto de la subrutina y pegarla antes de la máquina. */
int validar_alfabeto_subrutina(Subrutina *s);
int expandir_subrutina(Subrutina *s, int repeticiones);

/* Fin de la guardia de inclusión (el #ifndef del principio). */
#endif
