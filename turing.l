/* turing.l: el LEXER, el primer paso de la FASE A. Flex lo convierte en yylex().
 * Lee el .tm carácter por carácter y lo corta en TOKENS (palabras con tipo: MAQUINA,
 * ID, SIMBOLO, FLECHA...). No entiende el orden ni el sentido: eso lo hace turing.y. */

/* ===== Prólogo: código C que Flex copia tal cual al principio de lex.yy.c ===== */
%{
#include <stdio.h>
#include "turing.tab.h" /*Es un archivo generado por Bison que contiene las definiciones de tokens para que Flex y Bison compartan los mismos nombres. */
#include <string.h>
#include <stdlib.h>
%}

%%

    /* ===== REGLAS: patrón { acción } =====
     * Cada vez que el parser pide el siguiente token (llamando a yylex), Flex busca
     * qué patrón calza con lo que viene en el texto y ejecuta su acción.
     * La acción casi siempre es "return TOKEN": le entrega al parser el tipo de palabra.
     * Si dos patrones calzan, gana el que toma MÁS caracteres; si empatan, gana el
     * que está escrito PRIMERO en este archivo. Por eso el orden importa. */

    /* ----- Palabras reservadas del lenguaje -----
     * Van antes que la regla de ID: "maquina" también calzaría como ID (mismo
     * largo), pero como estas están primero, gana la palabra reservada. */
"maquina" {
    return MAQUINA;
}

"alfabeto" {
    return ALFABETO;
}

"estados" {
    return ESTADOS;
}

"inicial" {
    return INICIAL;
}

"finales" {
    return FINALES;
}

"transiciones" {
    return TRANSICIONES;
}

    /* Los tres movimientos de la cabeza (en mayúsculas). */
"IZQ" {
    return IZQ;
}

"DER" {
    return DER;
}

"QUIETO" {
    return QUIETO;
}

    /* Palabras de subrutinas. "usa" es de la forma vieja (usa X(n);). */
"subrutina" {
    return SUBRUTINA;
}

"usa" {
    return USA;
}

    /* ----- Tokens que además traen un VALOR -----
     * yytext es el texto que calzó. Como Flex lo reutiliza para el siguiente token,
     * se guarda una copia con strdup en yylval: así llega al parser como $1, $3, etc.
     *
     * SIMBOLO: uno o más caracteres entre comillas simples, por ejemplo '0' o 'ab'.
     * Por eso se permiten símbolos de varios caracteres. Se guarda CON las comillas
     * ("'0'"), y así queda en turing.c (de ahí viene convertir_simbolo en interprete.c). */
\'[^\']+\' {
    yylval.texto = strdup(yytext);
    return SIMBOLO;    
}

    /* NUMERO: uno o más dígitos, como el 3 de mover(3). atoi convierte el texto
     * "3" en el número 3. */
[0-9]+ {
    yylval.numero = atoi(yytext);
    return NUMERO;
}

    /* ID: nombres de máquinas, estados y subrutinas (q0, qA, mover, Complemento).
     * Empieza con letra o _, y sigue con letras, dígitos o _. */
[a-zA-Z_][a-zA-Z0-9_]* {
    yylval.texto = strdup(yytext);
    return ID;
}

    /* ----- Lo que se descarta -----
     * Comentarios // dentro del .tm y espacios en blanco: se consumen sin hacer
     * return, así que el parser nunca los ve. */
"//".* {
    /* ignorar comentario */
}

[ \t\r\n]+ {
    /* ignorar espacios, tabuladores, retorno de carro de Windows y saltos de línea */
}

    /* ----- Signos de puntuación -----
     * No traen valor: solo marcan la forma, y Bison los usa para reconocer las
     * reglas (por ejemplo, la FLECHA y los paréntesis en q1 -> mover(3) -> q2;). */
"{" {
    return LLAVE_IZQ;
}

"}" {
    return LLAVE_DER;
}

":" {
    return DOS_PUNTOS;
}

";" {
    return PUNTO_COMA;
}

"," {
    return COMA;
}

"->" {
    return FLECHA;
}

"(" {
    return PARENTESIS_IZQ;
}

")" {
    return PARENTESIS_DER;
}

    /* ----- Último recurso: error léxico -----
     * El punto calza con cualquier carácter, pero va al FINAL, así que solo se usa
     * si ninguna regla anterior calzó (por ejemplo # o un - suelto). Avisa y sigue
     * leyendo; normalmente después el parser también reclama un error de sintaxis. */
. {
    printf("ERROR LEXICO: caracter no reconocido: %s\n", yytext);
}

%%

/* ===== Epílogo: código C que Flex copia al final =====
 * yywrap se llama cuando se acaba el archivo. Devolver 1 significa "no hay más
 * archivos que leer, termina". Como la escribimos nosotros, no hace falta la
 * biblioteca de Flex (-lfl) al compilar. */
int yywrap() {
    return 1;
}