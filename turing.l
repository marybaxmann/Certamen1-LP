/* turing.l: el LEXER, el primer paso de la FASE A. Flex lo convierte en yylex().
 * Lee el .tm carácter por carácter y lo corta en TOKENS (palabras con tipo: MAQUINA,
 * ID, SIMBOLO, FLECHA...). No entiende el orden ni el sentido: eso lo hace turing.y. */

/* ===== Prólogo: código C que Flex copia tal cual al principio de lex.yy.c ===== */
%{
/* Trae printf (imprimir). */
#include <stdio.h>
/* Trae los nombres de los tokens (MAQUINA, ID...) que define Bison, para usar los mismos. */
#include "turing.tab.h" /*Es un archivo generado por Bison que contiene las definiciones de tokens para que Flex y Bison compartan los mismos nombres. */
/* Trae strdup (copiar textos). */
#include <string.h>
/* Trae atoi (convertir un texto como "3" en el número 3). */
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
    /* Si el texto dice exactamente maquina... */
"maquina" {
    /* ...le entrega al parser el token MAQUINA. */
    return MAQUINA;
/* Fin de la acción. */
}

    /* Si dice alfabeto... */
"alfabeto" {
    /* ...entrega ALFABETO. */
    return ALFABETO;
}

    /* Si dice estados... */
"estados" {
    /* ...entrega ESTADOS. */
    return ESTADOS;
}

    /* Si dice inicial... */
"inicial" {
    /* ...entrega INICIAL. */
    return INICIAL;
}

    /* Si dice finales... */
"finales" {
    /* ...entrega FINALES. */
    return FINALES;
}

    /* Si dice transiciones... */
"transiciones" {
    /* ...entrega TRANSICIONES. */
    return TRANSICIONES;
}

    /* Los tres movimientos de la cabeza (en mayúsculas). */
    /* Si dice IZQ... */
"IZQ" {
    /* ...entrega IZQ. */
    return IZQ;
}

    /* Si dice DER... */
"DER" {
    /* ...entrega DER. */
    return DER;
}

    /* Si dice QUIETO... */
"QUIETO" {
    /* ...entrega QUIETO. */
    return QUIETO;
}

    /* Palabras de subrutinas. "usa" es de la forma vieja (usa X(n);). */
    /* Si dice subrutina... */
"subrutina" {
    /* ...entrega SUBRUTINA. */
    return SUBRUTINA;
}

    /* Si dice usa... */
"usa" {
    /* ...entrega USA. */
    return USA;
}

    /* ----- Tokens que además traen un VALOR -----
     * yytext es el texto que calzó. Como Flex lo reutiliza para el siguiente token,
     * se guarda una copia con strdup en yylval: así llega al parser como $1, $3, etc.
     *
     * SIMBOLO: uno o más caracteres entre comillas simples, por ejemplo '0' o 'ab'.
     * Por eso se permiten símbolos de varios caracteres. Se guarda CON las comillas
     * ("'0'"), y así queda en turing.c (de ahí viene convertir_simbolo en interprete.c). */
    /* Una comilla, uno o más caracteres que no sean comilla, y otra comilla. Ej: '0' o 'ab'. */
\'[^\']+\' {
    /* yytext es lo que calzó (con las comillas); strdup hace una copia y queda en yylval.texto, el valor del token. */
    yylval.texto = strdup(yytext);
    /* Entrega el token SIMBOLO (su valor viaja en yylval). */
    return SIMBOLO;    
/* Fin de la acción. */
}

    /* NUMERO: uno o más dígitos, como el 3 de mover(3). atoi convierte el texto
     * "3" en el número 3. */
    /* Uno o más dígitos del 0 al 9. Ej: 3 o 10. */
[0-9]+ {
    /* atoi convierte el texto en número, y queda en yylval.numero. */
    yylval.numero = atoi(yytext);
    /* Entrega el token NUMERO. */
    return NUMERO;
/* Fin de la acción. */
}

    /* ID: nombres de máquinas, estados y subrutinas (q0, qA, mover, Complemento).
     * Empieza con letra o _, y sigue con letras, dígitos o _. */
    /* Una letra o guion bajo, seguida de letras, dígitos o guiones bajos. Ej: q0, qA, mover. */
[a-zA-Z_][a-zA-Z0-9_]* {
    /* Guarda una copia del nombre en yylval.texto. */
    yylval.texto = strdup(yytext);
    /* Entrega el token ID. */
    return ID;
/* Fin de la acción. */
}

    /* ----- Lo que se descarta -----
     * Comentarios // dentro del .tm y espacios en blanco: se consumen sin hacer
     * return, así que el parser nunca los ve. */
    /* Dos barras y todo lo que sigue hasta el final de la línea: un comentario del .tm. */
"//".* {
    /* ignorar comentario */
/* Fin de la acción: no hace nada y no entrega token, así que se ignora. */
}

    /* Uno o más espacios, tabs o saltos de línea. */
[ \t\r\n]+ {
    /* ignorar espacios, tabuladores, retorno de carro de Windows y saltos de línea */
/* Fin de la acción: también se ignoran. */
}

    /* ----- Signos de puntuación -----
     * No traen valor: solo marcan la forma, y Bison los usa para reconocer las
     * reglas (por ejemplo, la FLECHA y los paréntesis en q1 -> mover(3) -> q2;). */
    /* Una llave que abre... */
"{" {
    /* ...entrega LLAVE_IZQ. */
    return LLAVE_IZQ;
}

    /* Una llave que cierra... */
"}" {
    /* ...entrega LLAVE_DER. */
    return LLAVE_DER;
}

    /* Dos puntos... */
":" {
    /* ...entrega DOS_PUNTOS. */
    return DOS_PUNTOS;
}

    /* Punto y coma... */
";" {
    /* ...entrega PUNTO_COMA. */
    return PUNTO_COMA;
}

    /* Una coma... */
"," {
    /* ...entrega COMA. */
    return COMA;
}

    /* La flecha (guion y signo mayor)... */
"->" {
    /* ...entrega FLECHA. */
    return FLECHA;
}

    /* Paréntesis que abre... */
"(" {
    /* ...entrega PARENTESIS_IZQ. */
    return PARENTESIS_IZQ;
}

    /* Paréntesis que cierra... */
")" {
    /* ...entrega PARENTESIS_DER. */
    return PARENTESIS_DER;
}

    /* ----- Último recurso: error léxico -----
     * El punto calza con cualquier carácter, pero va al FINAL, así que solo se usa
     * si ninguna regla anterior calzó (por ejemplo # o un - suelto). Avisa y sigue
     * leyendo; normalmente después el parser también reclama un error de sintaxis. */
    /* El punto calza con cualquier carácter que no haya calzado antes. */
. {
    /* Avisa del error léxico mostrando el carácter (yytext). No entrega token: sigue leyendo. */
    printf("ERROR LEXICO: caracter no reconocido: %s\n", yytext);
/* Fin de la acción. */
}

%%

/* ===== Epílogo: código C que Flex copia al final =====
 * yywrap se llama cuando se acaba el archivo. Devolver 1 significa "no hay más
 * archivos que leer, termina". Como la escribimos nosotros, no hace falta la
 * biblioteca de Flex (-lfl) al compilar. */
/* Flex llama a yywrap cuando se acaba el archivo. */
int yywrap() {
    /* Devuelve 1: no hay más archivos, la lectura termina. */
    return 1;
/* Fin de yywrap. */
}
