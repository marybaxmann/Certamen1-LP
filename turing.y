/* turing.y: el PARSER de la FASE A (el "mesero"). Bison lo convierte en yyparse().
 * Recibe los tokens que entrega Flex (turing.l), revisa que vengan en un orden válido
 * según la gramática, y en cada parte reconocida le hace pedidos a turing.c (la "cocina"). */

/* ===== Prólogo: código C que Bison copia tal cual al principio de turing.tab.c ===== */
%{
// Trae printf (imprimir).
#include <stdio.h>
// Trae nuestros tipos y las funciones de turing.c (la "cocina").
#include "turing.h"

/* Flex genera esta función */
// Anuncia yylex: la función que genera Flex y que entrega el siguiente token.
int yylex();

/* Bison usa esta función para reportar errores sintácticos */
// Anuncia yyerror: la función que se llama cuando hay un error de sintaxis (está al final del archivo).
void yyerror(const char *s);
%}
/* Estos nombres son tokens.
   En la gramática funcionan como símbolos terminales.
   Son los símbolos que pueden llegar desde Flex. */

// Token de la palabra "maquina".
%token MAQUINA
// Token de la palabra "alfabeto".
%token ALFABETO
// Token de la palabra "estados".
%token ESTADOS
// Token de la palabra "inicial".
%token INICIAL
// Token de la palabra "finales".
%token FINALES
// Token de la palabra "transiciones".
%token TRANSICIONES

// Token de la palabra IZQ (mover a la izquierda).
%token IZQ
// Token de la palabra DER (mover a la derecha).
%token DER
// Token de la palabra QUIETO (no mover).
%token QUIETO

// Token de la palabra "subrutina".
%token SUBRUTINA
// Token de la palabra "usa" (forma vieja de llamar subrutinas).
%token USA


// Token del signo {
%token LLAVE_IZQ
// Token del signo }
%token LLAVE_DER
// Token del signo :
%token DOS_PUNTOS
// Token del signo ;
%token PUNTO_COMA
// Token del signo ,
%token COMA
// Token del signo ->
%token FLECHA
// Token del signo (
%token PARENTESIS_IZQ
// Token del signo )
%token PARENTESIS_DER

/* ===== Qué dato trae cada token =====
 * Algunos tokens traen un valor además de su tipo: un ID trae su nombre (texto),
 * un SIMBOLO trae el símbolo con comillas (texto), un NUMERO trae su valor (int).
 * Ese valor es el que después se lee con $1, $2, ... en las acciones.
 * "movimiento" no es un token sino una regla, y también entrega un número
 * (MOV_IZQ, MOV_DER o MOV_QUIETO). */
// Los valores que pueden traer los tokens: o un texto, o un número.
%union {
    // texto: para nombres y símbolos.
    char *texto;
    // numero: para números y movimientos.
    int numero;
// Fin de la union.
}
// Un ID (nombre de estado, máquina o subrutina) trae un texto.
%token <texto> ID
// Un SIMBOLO (ej: '0') trae un texto.
%token <texto> SIMBOLO
// Un NUMERO (ej: 3) trae un número entero.
%token <numero> NUMERO
// La regla "movimiento" entrega un número (MOV_IZQ, MOV_DER o MOV_QUIETO).
%type <numero> movimiento

/* ===== GRAMÁTICA (entre los dos %%) =====
 * Cada regla dice cómo se escribe una parte del lenguaje. El código entre { } es la
 * ACCIÓN: se ejecuta cuando Bison termina de reconocer esa parte, y ahí se hacen
 * los pedidos a turing.c. $1, $2, ... son las piezas de la regla, contadas de
 * izquierda a derecha. */
%%


/* Un programa está compuesto por una o más declaraciones.
   Cada declaración puede ser una máquina o una subrutina */
// Regla "programa": el archivo completo.
programa:
    // Puede ser una sola declaración...
    declaracion
    // ...o (la barra | significa "o")...
    |
    // ...un programa seguido de otra declaración. Así acepta 1, 2 o las que sean (es recursiva).
    programa declaracion
// El ; marca el fin de la regla.
;


/* Una declaración puede corresponder a una máquina o a una subrutina. */
// Regla "declaracion": una pieza del archivo.
declaracion:
    // Puede ser una máquina...
    maquina
    // ...o...
    |
    // ...una subrutina.
    subrutina
// Fin de la regla.
;

/* ===== Una máquina completa =====
 * Las partes van en orden fijo: alfabeto, estados, inicial, finales, usos (opcional)
 * y transiciones. El orden importa: como las validaciones preguntan "¿existe?",
 * los estados y símbolos tienen que estar guardados antes de usarlos.
 * - Al leer "maquina Nombre {": iniciar_maquina limpia la mesa (acción a mitad de regla).
 * - Al leer la } final: terminar_maquina la guarda en el archivador. */
// Regla "maquina": cómo se escribe una máquina completa.
maquina:
    // Primero la palabra maquina, su nombre (ID) y una llave {.
    MAQUINA ID LLAVE_IZQ
    // Apenas se leen esas tres piezas, se ejecuta esta acción:
    {
        // limpia la mesa y anota el nombre ($2 = el ID, que es la pieza número 2).
        iniciar_maquina($2);
    // Fin de la acción.
    }
    // Después viene el alfabeto,
    alfabeto
    // los estados,
    estados
    // el estado inicial,
    inicial
    // los finales,
    finales
    // los usos de subrutinas (pueden no estar),
    usos_opcionales
    // las transiciones,
    transiciones
    // y la llave } de cierre.
    LLAVE_DER
    // Al terminar de leer la máquina completa, se ejecuta esta acción:
    {
        // guarda la máquina en el archivador.
        terminar_maquina();
    // Fin de la acción.
    }
// Fin de la regla maquina.
;


/* Una subrutina puede definirse sin parámetros o con un parámetro identificado mediante un ID*/
/* Es como una máquina sin alfabeto (usa el de la máquina que la llame).
 * iniciar_subrutina activa el "modo subrutina" en turing.c: mientras dure, las mismas
 * reglas de estados, inicial, finales y transiciones guardan en la subrutina y no
 * en la máquina. terminar_subrutina vuelve al modo normal. */
// Regla "subrutina". Forma 1: sin parámetro.
subrutina:
    // La palabra subrutina, su nombre y una llave {.
    SUBRUTINA ID LLAVE_IZQ
    // Apenas se leen, se ejecuta esta acción:
    {
        // crea la subrutina sin parámetro (NULL) y activa el modo subrutina.
        iniciar_subrutina($2, NULL);
    // Fin de la acción.
    }
    // Después vienen sus estados,
    estados
    // su estado inicial,
    inicial
    // sus finales,
    finales
    // sus transiciones,
    transiciones
    // y la llave } de cierre.
    LLAVE_DER
    // Al terminar, se ejecuta esta acción:
    {
        // sale del modo subrutina.
        terminar_subrutina();
    // Fin de la acción.
    }
    // O, forma 2: con parámetro.
    |
    // La palabra subrutina, su nombre, y el parámetro entre paréntesis, ej: mover(n).
    SUBRUTINA ID PARENTESIS_IZQ ID PARENTESIS_DER
    // Después una llave {.
    LLAVE_IZQ
    // Apenas se lee la llave, se ejecuta esta acción:
    {
        // crea la subrutina con su nombre ($2) y su parámetro ($4) y activa el modo subrutina.
        iniciar_subrutina($2, $4);
    // Fin de la acción.
    }
    // Después vienen sus estados,
    estados
    // su estado inicial,
    inicial
    // sus finales,
    finales
    // sus transiciones,
    transiciones
    // y la llave } de cierre.
    LLAVE_DER
    // Al terminar, se ejecuta esta acción:
    {
        // sale del modo subrutina.
        terminar_subrutina();
    // Fin de la acción.
    }
// Fin de la regla subrutina.
;


/* ===== Forma VIEJA de usar subrutinas: "usa X();" / "usa X(n);" (pendiente de eliminar) =====
 * Busca la subrutina, revisa su alfabeto y llama a expandir_subrutina, que la pega
 * ANTES de la máquina (siempre corre al principio). La forma nueva, que permite
 * llamarla en medio, está más abajo en la regla "transicion". */

/* Invocación de una subrutina sin parámetros.
   Ejemplo:
   usa mover();
*/
// Regla "uso_subrutina" (forma VIEJA).
uso_subrutina:
    // Forma 1: usa NOMBRE();
    USA ID PARENTESIS_IZQ PARENTESIS_DER PUNTO_COMA
    // Acción:
    {
        // busca la subrutina por su nombre ($2).
        Subrutina *s = buscar_subrutina($2);

        // Si no existe...
        if (s == NULL) {
            // ...imprime el error...
            printf(
                "ERROR SEMANTICO: la subrutina '%s' no fue declarada.\n",
                $2
            // ...y lo cuenta.
            ); registrar_error(); 
        // Si existe:
        } else {
            // avisa que la encontró.
            printf("Subrutina encontrada para uso: %s\n", $2);

            // Si todos sus símbolos están en el alfabeto...
            if (validar_alfabeto_subrutina(s)) {
                // ...la pega antes de la máquina, 1 vez.
                expandir_subrutina(s,1);
            // Fin del if.
            }
        // Fin del if/else.
        }
    // Fin de la acción.
    }
    // O, forma 2:
    |
    // usa NOMBRE(NUMERO);
    USA ID PARENTESIS_IZQ NUMERO PARENTESIS_DER PUNTO_COMA
     // Acción:
     {
        // busca la subrutina por su nombre.
        Subrutina *s = buscar_subrutina($2);

        // Si no existe...
        if (s == NULL) {
            // ...imprime el error...
            printf(
                "ERROR SEMANTICO: la subrutina '%s' no fue declarada.\n",
                $2
            // ...y lo cuenta.
            ); registrar_error(); 
        // Si existe:
        } else {
            // avisa que la encontró, con el número de repeticiones ($4).
            printf(
                "Subrutina encontrada para uso: %s(%d)\n",
                $2,
                $4
            );

            // Si todos sus símbolos están en el alfabeto...
            if (validar_alfabeto_subrutina(s)) {
                // ...la pega antes de la máquina, $4 veces.
                expandir_subrutina(s, $4);
            // Fin del if.
            }
        // Fin del if/else.
        }
     // Fin de la acción.
     }
// Fin de la regla uso_subrutina.
;


/* Una lista contiene una o más invocaciones de subrutinas. */
// Regla "lista_usos":
lista_usos:
    // puede ser un solo uso...
    uso_subrutina
    // ...o...
    |
    // ...una lista seguida de otro uso (recursiva: acepta varios).
    lista_usos uso_subrutina
// Fin de la regla.
;

/* Una máquina puede no utilizar subrutinas,
   o puede contener una lista de invocaciones.
   %empty esta producción también puede no consumir ningún token. */
// Regla "usos_opcionales":
usos_opcionales:
    // puede estar vacía (%empty = no hay ningún uso)...
    %empty
    // ...o...
    |
    // ...ser una lista de usos.
    lista_usos
// Fin de la regla.
;

/* ===== Alfabeto =====
 * Cada símbolo se guarda con agregar_simbolo (en lista_simbolos, más abajo).
 * Al cerrar la }, se revisa que esté el blanco '_': la cinta lo necesita para las
 * celdas vacías. */
// Regla "alfabeto":
alfabeto:
    // la palabra alfabeto, una llave {, la lista de símbolos y una llave }.
    ALFABETO LLAVE_IZQ lista_simbolos LLAVE_DER
 // Al terminar de leer el alfabeto, se ejecuta esta acción:
 {
        // si el blanco '_' NO está en el alfabeto...
        if (!existe_simbolo("'_'")) {
            // ...imprime el error...
            printf("ERROR SEMANTICO: el alfabeto debe incluir el simbolo blanco '_'.\n");
            // ...y lo cuenta.
            registrar_error();
        // Fin del if.
        }
    // Fin de la acción.
    }
; /* Un alfabeto tiene la palabra reservada alfabeto, luego {, una lista de símbolos y }.*/

/* Una lista puede contener un solo símbolo o una lista seguida de coma y otro símbolo. */
// Regla "lista_simbolos":
lista_simbolos:
    // puede ser un solo símbolo...
    SIMBOLO
    // Acción:
    {
        // guarda ese símbolo ($1) en el alfabeto.
        agregar_simbolo($1);
    // Fin de la acción.
    }
    // ...o...
    |
    // ...una lista, una coma y otro símbolo (recursiva: acepta varios).
    lista_simbolos COMA SIMBOLO
    // Acción:
    {
        // guarda el símbolo nuevo ($3; $1 es la lista y $2 la coma).
        agregar_simbolo($3);
    // Fin de la acción.
    }
// Fin de la regla.
;

/* ===== Estados =====
 * Aquí los estados se DECLARAN: cada ID se guarda con agregar_estado, sin validar.
 * Las listas son recursivas (lista COMA ID), así aceptan 1, 2 o los que sean. */
// Regla "estados":
estados:
    // la palabra estados, una llave {, la lista de estados y una llave }.
    ESTADOS LLAVE_IZQ lista_estados_declarados  LLAVE_DER
// Fin de la regla.
;
// Regla "lista_estados_declarados":
lista_estados_declarados:
    // puede ser un solo nombre (ID)...
    ID
    // Acción:
    {
        // guarda ese estado.
        agregar_estado($1);
    // Fin de la acción.
    }
    // ...o...
    |
    // ...una lista, una coma y otro nombre.
    lista_estados_declarados COMA ID
    // Acción:
    {
        // guarda el estado nuevo ($3).
        agregar_estado($3);
    // Fin de la acción.
    }
// Fin de la regla.
;

/* ===== Lista de estados FINALES (la usa la regla "finales", más abajo) =====
 * A diferencia de la declaración, aquí sí se valida: cada estado final tiene que
 * haber sido declarado antes. Si no, ERROR SEMANTICO y se cuenta el error. */
// Regla "lista_estados" (los estados FINALES):
lista_estados:
    // puede ser un solo nombre...
    ID
    // Acción:
    {
        // si ese estado fue declarado...
        if (existe_estado($1)) {
            // ...lo agrega a los finales...
            agregar_estado_final($1);
            // ...y avisa que es válido.
            printf("Estado final valido: %s\n", $1);
        // Si no fue declarado:
        } else {
            // imprime el error...
            printf(
                "ERROR SEMANTICO: el estado final '%s' no fue declarado.\n",
                $1
            // ...y lo cuenta.
            ); registrar_error(); 
        // Fin del if/else.
        }
    // Fin de la acción.
    }
    // ...o...
    |
    // ...una lista, una coma y otro nombre.
    lista_estados COMA ID
    // Acción:
    {
        // si el estado nuevo ($3) fue declarado...
        if (existe_estado($3)) {
            // ...lo agrega a los finales...
            agregar_estado_final($3);
            // ...y avisa que es válido.
            printf("Estado final valido: %s\n", $3);
        // Si no fue declarado:
        } else {
            // imprime el error...
            printf(
                "ERROR SEMANTICO: el estado final '%s' no fue declarado.\n",
                $3
            // ...y lo cuenta.
            ); registrar_error(); 
        // Fin del if/else.
        }
    // Fin de la acción.
    }
// Fin de la regla.
;

/* ===== Estado inicial =====
 * Valida que el estado exista y lo guarda con definir_estado_inicial
 * (turing.c decide si va a la máquina o a la subrutina). Las dos ramas del if
 * solo cambian el mensaje que se imprime. */
// Regla "inicial":
inicial:
    // la palabra inicial, dos puntos, un nombre y punto y coma. Ej: inicial: q0;
    INICIAL DOS_PUNTOS ID PUNTO_COMA
    // Acción:
    {
        // si ese estado ($3) fue declarado...
        if (existe_estado($3)) {

            // ...y estamos leyendo una subrutina:
            if (estamos_en_subrutina()) {
                // lo guarda como inicial (turing.c sabe que va en la subrutina)...
                definir_estado_inicial($3);

                // ...y avisa.
                printf(
                    "Estado inicial de subrutina valido: %s\n",
                    $3
                );
            // Si es una máquina:
            } else {
                // lo guarda como inicial...
                definir_estado_inicial($3);

                // ...y avisa.
                printf("Estado inicial valido: %s\n", $3);
            // Fin del if/else.
            }

        // Si el estado no fue declarado:
        } else {
            // imprime el error...
            printf(
                "ERROR SEMANTICO: el estado inicial '%s' no fue declarado.\n",
                $3
            // ...y lo cuenta.
            ); registrar_error(); 
        // Fin del if/else.
        }
    // Fin de la acción.
    }
// Fin de la regla.
;

/* ===== Finales, transiciones y su lista =====
 * Solo describen la forma; el trabajo lo hacen lista_estados (arriba) y
 * transicion (abajo). Una lista de transiciones tiene una o más. */
// Regla "finales":
finales:
    // la palabra finales, dos puntos, llave {, la lista de finales, llave } y punto y coma.
    FINALES DOS_PUNTOS LLAVE_IZQ lista_estados LLAVE_DER PUNTO_COMA
// Fin de la regla.
;

// Regla "transiciones":
transiciones:
    // la palabra transiciones, llave {, la lista de transiciones y llave }.
    TRANSICIONES LLAVE_IZQ lista_transiciones LLAVE_DER
// Fin de la regla.
;

// Regla "lista_transiciones":
lista_transiciones:
    // puede ser una sola transición...
    transicion
    // ...o...
    |
    // ...una lista seguida de otra transición (recursiva: acepta varias).
    lista_transiciones transicion
// Fin de la regla.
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
// Regla "transicion". Forma 1: una regla normal.
transicion:
    // Ej: q0, '0' -> q1, '1', DER;  ($1=q0, $3='0', $5=q1, $7='1', $9=DER)
    ID COMA SIMBOLO FLECHA ID COMA SIMBOLO COMA movimiento PUNTO_COMA
    // Acción:
    {
        // "valida" empieza en 1 (todo bien); si algo falla se pone en 0.
        int valida = 1;

        // Si el estado de origen NO fue declarado...
        if (!existe_estado($1)) {
            // ...imprime el error...
            printf(
                "ERROR SEMANTICO: el estado origen '%s' no fue declarado.\n",
                $1
            // ...lo cuenta...
            ); registrar_error(); 
            // ...y anota que la regla no es válida.
            valida = 0;
        // Fin del if.
        }

        // Si el estado de destino NO fue declarado...
        if (!existe_estado($5)) {
            // ...imprime el error...
            printf(
                "ERROR SEMANTICO: el estado destino '%s' no fue declarado.\n",
                $5
            // ...lo cuenta...
            ); registrar_error(); 
            // ...y anota que no es válida.
            valida = 0;
        // Fin del if.
        }

        // Si NO estamos en una subrutina (las subrutinas no tienen alfabeto propio)...
        if (!estamos_en_subrutina()) {
            // ...y el símbolo que lee NO está en el alfabeto...
            if (!existe_simbolo($3)) {
                // ...imprime el error...
                printf(
                    "ERROR SEMANTICO: el simbolo leido %s no pertenece al alfabeto.\n",
                    $3
                // ...lo cuenta...
                ); registrar_error(); 
                // ...y anota que no es válida.
                valida = 0;
            // Fin del if.
            }

            // Si el símbolo que escribe NO está en el alfabeto...
            if (!existe_simbolo($7)) {
                // ...imprime el error...
                printf(
                    "ERROR SEMANTICO: el simbolo escrito %s no pertenece al alfabeto.\n",
                    $7
                // ...lo cuenta...
                ); registrar_error(); 
                // ...y anota que no es válida.
                valida = 0;
            // Fin del if.
            }
        // Fin del if (no es subrutina).
        }

        // Si YA hay una regla para (origen, símbolo leído)...
        if (existe_transicion($1, $3)) {
            // ...imprime el error (habría dos caminos)...
            printf(
                "ERROR SEMANTICO: ya existe una transicion para (%s, %s).\n",
                $1,
                $3
            // ...lo cuenta...
            ); registrar_error(); 
            // ...y anota que no es válida.
            valida = 0;
        // Fin del if.
        }

        // Solo si pasó todas las revisiones...
        if (valida) {
            // ...guarda la regla con sus 5 datos.
            agregar_transicion($1, $3, $5, $7, $9);
        // Fin del if.
        }
    // Fin de la acción.
    }
    // O:
    |
    /* Forma 2, llamar a una subrutina:   q1 -> mover(3) -> q2;
     *   $1=q1 (origen)  $3=mover  $5=3 (cuántas veces)  $8=q2 (destino)
     *   Busca la subrutina por su nombre; si no existe es ERROR SEMANTICO.
     *   Si existe, insertar_subrutina pega las copias entre q1 y q2. */
    // Forma 2: llamar a una subrutina, ej: q1 -> mover(3) -> q2;
    ID FLECHA ID PARENTESIS_IZQ NUMERO PARENTESIS_DER FLECHA ID PUNTO_COMA
    // Acción:
    {
        // busca la subrutina por su nombre ($3).
        Subrutina *s = buscar_subrutina($3);

        // Si no existe...
        if (s == NULL) {
            // ...imprime el error...
            printf("ERROR SEMANTICO: la subrutina '%s' no fue declarada.\n", $3);
            // ...y lo cuenta.
            registrar_error();
        // Si existe:
        } else {
            // pega 3 copias ($5) entre q1 ($1) y q2 ($8).
            insertar_subrutina(s, $5, $1, $8);
        // Fin del if/else.
        }
    // Fin de la acción.
    }
// Fin de la regla transicion.
;


/* ===== Movimiento =====
 * Convierte la palabra IZQ / DER / QUIETO en su número. $$ es el valor que esta
 * regla le entrega a quien la usa: en transicion llega como $9. */
// Regla "movimiento":
movimiento:
    // si es la palabra IZQ...
    IZQ
    // Acción:
    {
        // ...la regla entrega ($$) el número MOV_IZQ.
        $$ = MOV_IZQ;
    // Fin de la acción.
    }
    // O:
    |
    // si es DER...
    DER
    // Acción:
    {
        // ...entrega MOV_DER.
        $$ = MOV_DER;
    // Fin de la acción.
    }
    // O:
    |
    // si es QUIETO...
    QUIETO
    // Acción:
    {
        // ...entrega MOV_QUIETO.
        $$ = MOV_QUIETO;
    // Fin de la acción.
    }
// Fin de la regla.
;




%%

/* ===== Epílogo: código C que Bison copia al final ===== */
/* Bison llama a esta función cuando encuentra un error sintáctico. */
/* (Después de esto yyparse devuelve un número distinto de 0, y main no ejecuta nada). */
// Recibe el mensaje de error que arma Bison (s).
void yyerror(const char *s) {
    // Lo imprime en la salida de errores (stderr). %s se reemplaza por el mensaje.
    fprintf(stderr, "Error sintactico: %s\n", s);
// Fin de yyerror.
}
