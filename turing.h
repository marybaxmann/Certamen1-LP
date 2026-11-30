#ifndef TURING_H
#define TURING_H

#define MAX_ESTADOS 100
#define MAX_SIMBOLOS 100
#define MAX_TRANSICIONES 100
#define TAM_CINTA 100
#define MAX_LARGO_SIMBOLO 50
#define MAX_FINALES 100
#define MAX_SUBRUTINAS 20
#define MAX_TRANSICIONES_SUBRUTINA 100
#define MAX_MAQUINAS 10

typedef enum {
    MOV_IZQ,
    MOV_DER,
    MOV_QUIETO
} TipoMovimiento;


typedef struct {
    char *estado_origen;
    char *simbolo_leido;
    char *estado_destino;
    char *simbolo_escrito;
    TipoMovimiento movimiento;
} Transicion;


/* Representación de una subrutina */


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



extern char cinta[TAM_CINTA][MAX_LARGO_SIMBOLO  ];
extern int posicion_cabezal;

extern Subrutina tabla_subrutinas[MAX_SUBRUTINAS];
extern int cantidad_subrutinas;

extern Subrutina *subrutina_actual;
extern int dentro_subrutina;
void registrar_error(void);
int total_errores(void);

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
int existe_transicion(char *estado, char *simbolo);
Transicion *buscar_transicion(char *estado, char *simbolo);

void definir_estado_inicial(char *nombre);
char *obtener_estado_inicial(void);
void agregar_estado_final(char *nombre);
int es_estado_final(char *nombre);
void iniciar_maquina(char *nombre);
void terminar_maquina(void);
int total_maquinas(void);
void cargar_maquina(int i);

void inicializar_cinta(const char *entrada);
void mostrar_cinta();
void convertir_simbolo(const char *simbolo,
    char resultado[MAX_LARGO_SIMBOLO + 2]);
void ejecutar_transicion(Transicion *t);
void ejecutar_maquina();
void agregar_subrutina(char *nombre, char *parametro);
Subrutina *buscar_subrutina(char *nombre);

int validar_alfabeto_subrutina(Subrutina *s);
int expandir_subrutina(Subrutina *s, int repeticiones);

#endif
