/* turing.y: el PARSER de la FASE A (el "mesero"). Bison lo convierte en yyparse().
 * Recibe los tokens que entrega Flex (turing.l), revisa que vengan en un orden válido
 * según la gramática, y en cada parte reconocida le hace pedidos a turing.c (la "cocina"). */

/* ===== Prólogo: código C que Bison copia tal cual al principio de turing.tab.c ===== */
%{
#include <stdio.h>
#include "turing.h"

/* Flex genera esta función */
int yylex();

/* Bison usa esta función para reportar errores sintácticos */
void yyerror(const char *s);
%}
/* Estos nombres son tokens.
   En la gramática funcionan como símbolos terminales.
   Son los símbolos que pueden llegar desde Flex. */

%token MAQUINA
%token ALFABETO
%token ESTADOS
%token INICIAL
%token FINALES
%token TRANSICIONES

%token IZQ
%token DER
%token QUIETO

%token SUBRUTINA
%token USA


%token LLAVE_IZQ
%token LLAVE_DER
%token DOS_PUNTOS
%token PUNTO_COMA
%token COMA
%token FLECHA
%token PARENTESIS_IZQ
%token PARENTESIS_DER

/* ===== Qué dato trae cada token =====
 * Algunos tokens traen un valor además de su tipo: un ID trae su nombre (texto),
 * un SIMBOLO trae el símbolo con comillas (texto), un NUMERO trae su valor (int).
 * Ese valor es el que después se lee con $1, $2, ... en las acciones.
 * "movimiento" no es un token sino una regla, y también entrega un número
 * (MOV_IZQ, MOV_DER o MOV_QUIETO). */
%union {
    char *texto;
    int numero;
}
%token <texto> ID
%token <texto> SIMBOLO
%token <numero> NUMERO
%type <numero> movimiento

/* ===== GRAMÁTICA (entre los dos %%) =====
 * Cada regla dice cómo se escribe una parte del lenguaje. El código entre { } es la
 * ACCIÓN: se ejecuta cuando Bison termina de reconocer esa parte, y ahí se hacen
 * los pedidos a turing.c. $1, $2, ... son las piezas de la regla, contadas de
 * izquierda a derecha. */
%%


/* Un programa está compuesto por una o más declaraciones.
   Cada declaración puede ser una máquina o una subrutina */
programa:
    declaracion
    |
    programa declaracion
;


/* Una declaración puede corresponder a una máquina o a una subrutina. */
declaracion:
    maquina
    |
    subrutina
;

/* ===== Una máquina completa =====
 * Las partes van en orden fijo: alfabeto, estados, inicial, finales, usos (opcional)
 * y transiciones. El orden importa: como las validaciones preguntan "¿existe?",
 * los estados y símbolos tienen que estar guardados antes de usarlos.
 * - Al leer "maquina Nombre {": iniciar_maquina limpia la mesa (acción a mitad de regla).
 * - Al leer la } final: terminar_maquina la guarda en el archivador. */
maquina:
    MAQUINA ID LLAVE_IZQ
    {
        iniciar_maquina($2);
    }
    alfabeto
    estados
    inicial
    finales
    usos_opcionales
    transiciones
    LLAVE_DER
    {
        terminar_maquina();
    }
;


/* Una subrutina puede definirse sin parámetros o con un parámetro identificado mediante un ID*/
/* Es como una máquina sin alfabeto (usa el de la máquina que la llame).
 * iniciar_subrutina activa el "modo subrutina" en turing.c: mientras dure, las mismas
 * reglas de estados, inicial, finales y transiciones guardan en la subrutina y no
 * en la máquina. terminar_subrutina vuelve al modo normal. */
subrutina:
    SUBRUTINA ID LLAVE_IZQ
    {
        iniciar_subrutina($2, NULL);
    }
    estados
    inicial
    finales
    transiciones
    LLAVE_DER
    {
        terminar_subrutina();
    }
    |
    SUBRUTINA ID PARENTESIS_IZQ ID PARENTESIS_DER
    LLAVE_IZQ
    {
        iniciar_subrutina($2, $4);
    }
    estados
    inicial
    finales
    transiciones
    LLAVE_DER
    {
        terminar_subrutina();
    }
;


/* ===== Forma VIEJA de usar subrutinas: "usa X();" / "usa X(n);" (pendiente de eliminar) =====
 * Busca la subrutina, revisa su alfabeto y llama a expandir_subrutina, que la pega
 * ANTES de la máquina (siempre corre al principio). La forma nueva, que permite
 * llamarla en medio, está más abajo en la regla "transicion". */

/* Invocación de una subrutina sin parámetros.
   Ejemplo:
   usa mover();
*/
uso_subrutina:
    USA ID PARENTESIS_IZQ PARENTESIS_DER PUNTO_COMA
    {
        Subrutina *s = buscar_subrutina($2);

        if (s == NULL) {
            printf(
                "ERROR SEMANTICO: la subrutina '%s' no fue declarada.\n",
                $2
            ); registrar_error(); 
        } else {
            printf("Subrutina encontrada para uso: %s\n", $2);

            if (validar_alfabeto_subrutina(s)) {
                expandir_subrutina(s,1);
            }
        }
    }
    |
    USA ID PARENTESIS_IZQ NUMERO PARENTESIS_DER PUNTO_COMA
     {
        Subrutina *s = buscar_subrutina($2);

        if (s == NULL) {
            printf(
                "ERROR SEMANTICO: la subrutina '%s' no fue declarada.\n",
                $2
            ); registrar_error(); 
        } else {
            printf(
                "Subrutina encontrada para uso: %s(%d)\n",
                $2,
                $4
            );

            if (validar_alfabeto_subrutina(s)) {
                expandir_subrutina(s, $4);
            }
        }
     }
;


/* Una lista contiene una o más invocaciones de subrutinas. */
lista_usos:
    uso_subrutina
    |
    lista_usos uso_subrutina
;

/* Una máquina puede no utilizar subrutinas,
   o puede contener una lista de invocaciones.
   %empty esta producción también puede no consumir ningún token. */
usos_opcionales:
    %empty
    |
    lista_usos
;

/* ===== Alfabeto =====
 * Cada símbolo se guarda con agregar_simbolo (en lista_simbolos, más abajo).
 * Al cerrar la }, se revisa que esté el blanco '_': la cinta lo necesita para las
 * celdas vacías. */
alfabeto:
    ALFABETO LLAVE_IZQ lista_simbolos LLAVE_DER
 {
        if (!existe_simbolo("'_'")) {
            printf("ERROR SEMANTICO: el alfabeto debe incluir el simbolo blanco '_'.\n");
            registrar_error();
        }
    }
; /* Un alfabeto tiene la palabra reservada alfabeto, luego {, una lista de símbolos y }.*/

/* Una lista puede contener un solo símbolo o una lista seguida de coma y otro símbolo. */
lista_simbolos:
    SIMBOLO
    {
        agregar_simbolo($1);
    }
    |
    lista_simbolos COMA SIMBOLO
    {
        agregar_simbolo($3);
    }
;

/* ===== Estados =====
 * Aquí los estados se DECLARAN: cada ID se guarda con agregar_estado, sin validar.
 * Las listas son recursivas (lista COMA ID), así aceptan 1, 2 o los que sean. */
estados:
    ESTADOS LLAVE_IZQ lista_estados_declarados  LLAVE_DER
;
lista_estados_declarados:
    ID
    {
        agregar_estado($1);
    }
    |
    lista_estados_declarados COMA ID
    {
        agregar_estado($3);
    }
;

/* ===== Lista de estados FINALES (la usa la regla "finales", más abajo) =====
 * A diferencia de la declaración, aquí sí se valida: cada estado final tiene que
 * haber sido declarado antes. Si no, ERROR SEMANTICO y se cuenta el error. */
lista_estados:
    ID
    {
        if (existe_estado($1)) {
            agregar_estado_final($1);
            printf("Estado final valido: %s\n", $1);
        } else {
            printf(
                "ERROR SEMANTICO: el estado final '%s' no fue declarado.\n",
                $1
            ); registrar_error(); 
        }
    }
    |
    lista_estados COMA ID
    {
        if (existe_estado($3)) {
            agregar_estado_final($3);
            printf("Estado final valido: %s\n", $3);
        } else {
            printf(
                "ERROR SEMANTICO: el estado final '%s' no fue declarado.\n",
                $3
            ); registrar_error(); 
        }
    }
;

/* ===== Estado inicial =====
 * Valida que el estado exista y lo guarda con definir_estado_inicial
 * (turing.c decide si va a la máquina o a la subrutina). Las dos ramas del if
 * solo cambian el mensaje que se imprime. */
inicial:
    INICIAL DOS_PUNTOS ID PUNTO_COMA
    {
        if (existe_estado($3)) {

            if (estamos_en_subrutina()) {
                definir_estado_inicial($3);

                printf(
                    "Estado inicial de subrutina valido: %s\n",
                    $3
                );
            } else {
                definir_estado_inicial($3);

                printf("Estado inicial valido: %s\n", $3);
            }

        } else {
            printf(
                "ERROR SEMANTICO: el estado inicial '%s' no fue declarado.\n",
                $3
            ); registrar_error(); 
        }
    }
;

/* ===== Finales, transiciones y su lista =====
 * Solo describen la forma; el trabajo lo hacen lista_estados (arriba) y
 * transicion (abajo). Una lista de transiciones tiene una o más. */
finales:
    FINALES DOS_PUNTOS LLAVE_IZQ lista_estados LLAVE_DER PUNTO_COMA
;

transiciones:
    TRANSICIONES LLAVE_IZQ lista_transiciones LLAVE_DER
;

lista_transiciones:
    transicion
    |
    lista_transiciones transicion
;

/* ===== Una transición: el corazón de la gramática =====
 * Tiene DOS formas (separadas por el |):
 *
 * Forma 1, una regla normal:   q0, '0' -> q1, '1', DER;
 *   $1=q0  $3='0'  $5=q1  $7='1'  $9=DER
 *   Antes de guardar se revisan 5 cosas: que existan los dos estados, que los dos
 *   símbolos estén en el alfabeto (solo en máquinas: las subrutinas no tienen
 *   alfabeto propio) y que no haya ya una regla para (estado, símbolo).
 *   Cada problema imprime su error y lo cuenta; "valida" recuerda si hubo alguno,
 *   y solo si todo está bien se llama a agregar_transicion. */
transicion:
    ID COMA SIMBOLO FLECHA ID COMA SIMBOLO COMA movimiento PUNTO_COMA
    {
        int valida = 1;

        if (!existe_estado($1)) {
            printf(
                "ERROR SEMANTICO: el estado origen '%s' no fue declarado.\n",
                $1
            ); registrar_error(); 
            valida = 0;
        }

        if (!existe_estado($5)) {
            printf(
                "ERROR SEMANTICO: el estado destino '%s' no fue declarado.\n",
                $5
            ); registrar_error(); 
            valida = 0;
        }

        if (!estamos_en_subrutina()) {
            if (!existe_simbolo($3)) {
                printf(
                    "ERROR SEMANTICO: el simbolo leido %s no pertenece al alfabeto.\n",
                    $3
                ); registrar_error(); 
                valida = 0;
            }

            if (!existe_simbolo($7)) {
                printf(
                    "ERROR SEMANTICO: el simbolo escrito %s no pertenece al alfabeto.\n",
                    $7
                ); registrar_error(); 
                valida = 0;
            }
        }

        if (existe_transicion($1, $3)) {
            printf(
                "ERROR SEMANTICO: ya existe una transicion para (%s, %s).\n",
                $1,
                $3
            ); registrar_error(); 
            valida = 0;
        }

        if (valida) {
            agregar_transicion($1, $3, $5, $7, $9);
        }
    }
    |
    /* Forma 2, llamar a una subrutina:   q1 -> mover(3) -> q2;
     *   $1=q1 (origen)  $3=mover  $5=3 (cuántas veces)  $8=q2 (destino)
     *   Busca la subrutina por su nombre; si no existe es ERROR SEMANTICO.
     *   Si existe, insertar_subrutina pega las copias entre q1 y q2. */
    ID FLECHA ID PARENTESIS_IZQ NUMERO PARENTESIS_DER FLECHA ID PUNTO_COMA
    {
        Subrutina *s = buscar_subrutina($3);

        if (s == NULL) {
            printf("ERROR SEMANTICO: la subrutina '%s' no fue declarada.\n", $3);
            registrar_error();
        } else {
            insertar_subrutina(s, $5, $1, $8);
        }
    }
;


/* ===== Movimiento =====
 * Convierte la palabra IZQ / DER / QUIETO en su número. $$ es el valor que esta
 * regla le entrega a quien la usa: en transicion llega como $9. */
movimiento:
    IZQ
    {
        $$ = MOV_IZQ;
    }
    |
    DER
    {
        $$ = MOV_DER;
    }
    |
    QUIETO
    {
        $$ = MOV_QUIETO;
    }
;




%%

/* ===== Epílogo: código C que Bison copia al final ===== */
/* Bison llama a esta función cuando encuentra un error sintáctico. */
/* (Después de esto yyparse devuelve un número distinto de 0, y main no ejecuta nada). */
void yyerror(const char *s) {
    fprintf(stderr, "Error sintactico: %s\n", s);
}