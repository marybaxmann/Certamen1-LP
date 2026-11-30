/* interprete.c: el motor de la FASE B, el que hace "funcionar" la máquina.
 * Es dueño de la cinta y del cabezal: los prepara, los muestra y los cambia paso a paso.
 * Las reglas (estados, transiciones) no viven aquí: las consulta a turing.c. */

// Trae printf (imprimir) y snprintf (armar textos).
#include <stdio.h>
// Trae funciones para textos: strcpy (copiar), strcmp (comparar), strlen (medir), strchr (buscar un carácter), memcpy y memmove (copiar bloques).
#include <string.h>
// Trae realloc (pedir o cambiar memoria).
#include <stdlib.h>
// Trae nuestros tipos (Transicion, TipoMovimiento...) y las funciones de turing.c.
#include "turing.h"

/* ===== La cinta y el cabezal =====
 * Cada celda guarda un símbolo como texto (puede tener varios caracteres, como "ab").
 * La cinta es un arreglo dinámico de celdas: empieza con TAM_CINTA casilleros y
 * crece cuando el cabezal se sale por un borde (la "repisa" que se cambia por una
 * más grande). Todo es static: solo este archivo puede tocar la cinta. */
// Celda = un arreglo de MAX_LARGO_SIMBOLO letras. Cada casilla de la cinta guarda un texto así.
typedef char Celda[MAX_LARGO_SIMBOLO];

// La cinta: un puntero a la primera celda. Parte en NULL (todavía no hay memoria pedida).
static Celda *cinta = NULL;
// capacidad = cuántas celdas tiene la cinta ahora. posicion_cabezal = en qué celda está el cabezal.
static int capacidad = 0;static int posicion_cabezal = 0;

/* ===== Preparar la cinta (lo llama main antes de ejecutar) =====
 * 1) pide memoria y llena todo con blancos "_";
 * 2) copia la entrada desde la celda 0, en uno de dos formatos:
 *    "0,1,ab" (separada por comas, para símbolos de varios caracteres) o
 *    "010" (un carácter por celda);
 * 3) deja el cabezal en la celda 0. */
// Recibe el texto de entrada (ej: "010"). const = esta función no lo va a modificar.
void inicializar_cinta(const char *entrada) {
    /* Llenamos la cinta con blancos */
    // La cinta parte con TAM_CINTA (100) celdas.
    capacidad = TAM_CINTA;
    // Pide memoria para 100 celdas (si ya había una cinta de antes, la reutiliza o la cambia de tamaño).
    cinta = realloc(cinta, capacidad * sizeof(Celda));
    // Recorre todas las celdas, desde la 0 hasta la última...
    for (int i = 0; i < capacidad; i++) {
        // ...y en cada una escribe el blanco "_".
        strcpy(cinta[i], "_");
    // Fin del for.
    }

    // i va a ser la celda donde se escribe el próximo símbolo de la entrada. Parte en la 0.
    int i = 0;

    /* Entrada con simbolos separados por comas */
    // ¿La entrada tiene alguna coma? (strchr busca la coma; si no la encuentra devuelve NULL).
    if (strchr(entrada, ',') != NULL) {
        // "inicio" apunta al comienzo del símbolo que vamos a copiar.
        const char *inicio = entrada;

        // Repite mientras no se acabe el texto ('\0' marca el final) y queden celdas.
        while (*inicio != '\0' && i < capacidad) {
            // Busca la próxima coma desde "inicio". Si no hay más comas, fin queda en NULL.
            const char *fin = strchr(inicio, ',');
            // Largo del símbolo: si hay coma, la distancia hasta ella; si no, todo lo que queda del texto.
            size_t largo = fin ? (size_t)(fin - inicio) : strlen(inicio);

            // Si el símbolo está vacío (dos comas seguidas) o es demasiado largo...
            if (largo == 0 || largo >= MAX_LARGO_SIMBOLO) {
                // ...avisa del error...
                printf("ERROR: simbolo de cinta invalido.\n");
                // ...y sale de la función sin terminar de copiar.
                return;
            // Fin del if.
            }

            // Copia "largo" letras del símbolo a la celda i.
            memcpy(cinta[i], inicio, largo);
            // Pone '\0' al final para marcar dónde termina el texto en la celda.
            cinta[i][largo] = '\0';
            // Pasa a la siguiente celda.
            i++;

            // Si no había más comas, este era el último símbolo...
            if (fin == NULL) {
                // ...así que sale del while.
                break;
            // Fin del if.
            }

            // Mueve "inicio" a la letra que está justo después de la coma.
            inicio = fin + 1;
        // Fin del while.
        }

    // Si la entrada NO tenía comas:
    } else {
        /* Entrada tradicional: un caracter por celda */
        // Repite mientras no se acabe el texto y queden celdas.
        while (entrada[i] != '\0' && i < capacidad) {
            // Pone en la celda i la letra número i de la entrada.
            cinta[i][0] = entrada[i];
            // Y '\0' justo después, para que la celda tenga un texto de 1 letra.
            cinta[i][1] = '\0';
            // Pasa a la siguiente letra y a la siguiente celda.
            i++;
        // Fin del while.
        }
    // Fin del if/else.
    }

    // El cabezal parte en la celda 0.
    posicion_cabezal = 0;
// Fin de inicializar_cinta.
}

/* ===== Funciones para mirar la cinta =====
 * ultima_celda_usada: busca desde el final hacia atrás la última celda que no es "_".
 * Sirve para no imprimir (ni revisar) los cientos de blancos que sobran a la derecha. */
// Devuelve un número: la posición de la última celda que no está en blanco.
int ultima_celda_usada(void) {
    // Recorre las celdas desde la última (capacidad - 1) hacia atrás, hasta la 0.
    for (int i = capacidad - 1; i >= 0; i--) {
        /* si la celda i NO es "_", devolver i */
        // strcmp devuelve 0 si los textos son iguales; "!= 0" significa que la celda NO es "_".
        if (strcmp(cinta[i], "_") != 0) {
            // Encontró una celda con algo: devuelve su posición y termina la función.
            return i;
        // Fin del if.
        }
    // Fin del for.
    }
    // Si terminó el for sin encontrar nada, devuelve -1.
    return -1;   /* llegó al principio sin encontrar nada: la cinta está vacía */
// Fin de ultima_celda_usada.
}

/* mostrar_cinta: la "foto" de la cinta en cada paso de la traza.
 * Marca con [ ] la celda donde está el cabezal; las demás van entre espacios. */
// Imprime la cinta en una línea, con el cabezal entre corchetes.
void mostrar_cinta() {
    // fin = la última celda con algo escrito.
    int fin = ultima_celda_usada();
    /* si el cabezal está más a la derecha que fin, fin pasa a ser la posición del cabezal */
    // Si el cabezal está más a la derecha que esa celda...
    if (posicion_cabezal > fin) {
        // ...se imprime hasta el cabezal, para que siempre se vea dónde está.
        fin = posicion_cabezal;
    // Fin del if.
    }
    // Recorre desde la celda 0 hasta la celda fin (incluida, por eso <=).
    for (int i = 0; i <= fin; i++) {
        // ¿Esta celda es la del cabezal?
        if (i == posicion_cabezal) {
            // Sí: la imprime entre corchetes, ej: [0].
            printf("[%s]", cinta[i]);
        // No:
        } else {
            // la imprime entre espacios, ej:  0 .
            printf(" %s ", cinta[i]);
        // Fin del if/else.
        }
    // Fin del for.
    }

    // Salto de línea al final.
    printf("\n");
// Fin de mostrar_cinta.
}

/* mostrar_cinta_final: el resultado limpio al terminar (lo llama main),
 * por ejemplo "Cinta final: 101". */
// Imprime solo el contenido de la cinta, todo junto.
void mostrar_cinta_final(void) {
    // fin = la última celda con algo escrito.
    int fin = ultima_celda_usada();

    // Imprime el texto "Cinta final: " (sin salto de línea).
    printf("Cinta final: ");
    // Recorre desde la celda 0 hasta fin.
    for (int i = 0; i <= fin; i++) {
            // Imprime el contenido de la celda i, pegado al anterior.
            printf("%s", cinta[i]);
        /* imprimir la celda i, sin espacios ni corchetes */
    // Fin del for.
    }
    // Salto de línea al final.
    printf("\n");
// Fin de mostrar_cinta_final.
}

/* ===== Traducir entre la cinta y las reglas =====
 * En la cinta los símbolos se guardan sin comillas (0), pero en turing.c se
 * guardaron tal como venían del .tm, con comillas ('0'). Antes de buscar una regla
 * o revisar el alfabeto, convertir_simbolo le agrega las comillas para que coincidan. */
// Recibe dos cosas:
void convertir_simbolo(
    // el símbolo sin comillas (ej: 0)...
    const char *simbolo,
    // ...y el arreglo donde se va a dejar el resultado con comillas (2 lugares extra para las comillas).
    char resultado[MAX_LARGO_SIMBOLO + 2]
) {
    // snprintf arma un texto y lo guarda en un arreglo, sin pasarse de su tamaño:
    snprintf(
        // dónde se guarda,
        resultado,
        // cuánto espacio hay como máximo,
        MAX_LARGO_SIMBOLO + 2,
        // el molde: una comilla, el símbolo (%s) y otra comilla,
        "'%s'",
        // y el símbolo que va en el %s.
        simbolo
    // Fin de la llamada a snprintf.
    );
// Fin de convertir_simbolo.
}

/* ===== Cinta extensible =====
 * Cuando el cabezal se sale de la cinta, se pide una cinta con un casillero más.
 * A la derecha basta con agregar un "_" al final.
 * A la izquierda hay que correr todo un casillero a la derecha (memmove), poner "_"
 * en la celda 0 y sumarle 1 al cabezal, porque todas las celdas cambiaron de número. */
// Agrega una celda en blanco al final de la cinta.
void agrandar_a_la_derecha(void) {
    // Ahora la cinta tiene una celda más.
    capacidad++;
    // Pide memoria para "capacidad" celdas: realloc mantiene lo que ya había escrito.
    cinta = realloc(cinta, capacidad * sizeof(Celda));
    // La celda nueva (la última, capacidad - 1) se llena con "_".
    strcpy(cinta[capacidad - 1], "_");
    /* 1. sumar 1 a capacidad */
    /* 2. pedir la repisa nueva: la misma línea de realloc que está en inicializar_cinta */
    /* 3. poner "_" en el último casillero */
// Fin de agrandar_a_la_derecha.
}
// Agrega una celda en blanco al principio de la cinta.
void agrandar_a_la_izquierda(void) {
    // Ahora la cinta tiene una celda más.
    capacidad++;
    // Pide memoria para la cinta más grande (lo escrito se mantiene).
    cinta = realloc(cinta, capacidad * sizeof(Celda));
    // Corre todo el contenido una celda a la derecha (desde la 0 hasta la penúltima).
    memmove(cinta + 1, cinta, (capacidad - 1) * sizeof(Celda));
    // La celda 0, que quedó libre, se llena con "_".
    strcpy(cinta[0], "_");
    // Como todo se corrió a la derecha, el cabezal también: su número sube en 1.
    posicion_cabezal++;

// Fin de agrandar_a_la_izquierda.
}

/* ===== Aplicar UNA regla a la cinta =====
 * Es la parte "física" de un paso: escribir, mover y, si hace falta, agrandar.
 * No decide qué regla usar (eso lo hace ejecutar_maquina); solo la aplica. */
// Recibe un puntero t a la regla que hay que aplicar.
void ejecutar_transicion(Transicion *t) {
    /* 1. Escribir el nuevo símbolo en la cinta */
    /* (la regla lo trae con comillas, '1'; se copia sin la primera ni la última,
     *  por eso el +1 y el -2) */
    // Mide el símbolo que hay que escribir, con sus comillas (ej: '1' mide 3).
    size_t largo = strlen(t->simbolo_escrito);
    
    // Si mide menos de 2 (no tiene comillas) o sin comillas no cabe en una celda...
    if (largo < 2 || largo - 2 >= MAX_LARGO_SIMBOLO) {
        // ...avisa del error...
        printf("ERROR: simbolo escrito demasiado largo.\n");
    // ...y sale sin escribir nada.
    return;
// Fin del if.
}

// Copia el símbolo a la celda del cabezal:
memcpy(
    // destino: la celda donde está el cabezal,
    cinta[posicion_cabezal],
    // origen: el símbolo desde la segunda letra (+1 salta la comilla inicial),
    t->simbolo_escrito + 1,
    // cuántas letras: el largo menos las 2 comillas.
    largo - 2 
// Fin de memcpy.
);

// Pone '\0' al final para marcar dónde termina el texto en la celda.
cinta[posicion_cabezal][largo - 2] = '\0';


    /* Mover el cabezal */
    // Si el movimiento es a la izquierda...
    if (t->movimiento == MOV_IZQ) {
        // ...el cabezal baja 1 (va a la celda anterior).
        posicion_cabezal--;
    // Fin del if.
    }
    // Si no, y el movimiento es a la derecha...
    else if (t->movimiento == MOV_DER) {
        // ...el cabezal sube 1 (va a la celda siguiente).
        posicion_cabezal++;
    // Fin del else if.
    }
    // Si no, y es QUIETO...
    else if (t->movimiento == MOV_QUIETO) {
        /* No cambia la posición */
    // Fin del else if.
    }

    /* Si el cabezal se salió de la cinta, la cinta crece */
    // Si el cabezal quedó en una posición negativa (se salió por la izquierda)...
    if (posicion_cabezal < 0) {
        // ...agranda la cinta por la izquierda.
        agrandar_a_la_izquierda();
    // Si no, y quedó más allá de la última celda (se salió por la derecha)...
    } else if (posicion_cabezal >= capacidad) {
        // ...agranda la cinta por la derecha.
        agrandar_a_la_derecha();
    // Fin del if/else.
    }
// Fin de ejecutar_transicion.
}

/* nombre_movimiento: el movimiento se guarda como número (MOV_IZQ, MOV_DER...);
 * esto lo traduce a texto para que la traza diga "DER" y no "1". */
// Recibe un movimiento (un número) y devuelve su nombre como texto.
const char *nombre_movimiento(TipoMovimiento m) {
    // Si es MOV_IZQ...
    if (m == MOV_IZQ) {
        // ...devuelve el texto "IZQ".
        return "IZQ";
    // Si no, y es MOV_DER...
    } else if (m == MOV_DER) {
        // ...devuelve "DER".
        return "DER";
    // En cualquier otro caso (MOV_QUIETO)...
    } else {
        // ...devuelve "QUIETO".
        return "QUIETO";
    // Fin del if/else.
    }
    
// Fin de nombre_movimiento.
}

/* ===== Revisar la entrada antes de empezar =====
 * Cada símbolo de la entrada tiene que estar en el alfabeto de la máquina.
 * Si no, ejecutar_maquina ni siquiera parte: el resultado es ENTRADA INVALIDA. */
// Devuelve 1 si todos los símbolos de la entrada están en el alfabeto, y 0 si no.
int cinta_valida(void) {
    // fin = la última celda con algo escrito (los blancos de después no se revisan).
    int fin = ultima_celda_usada();

    // Recorre desde la celda 0 hasta fin.
    for (int i = 0; i <= fin; i++) {
        // Espacio para guardar el símbolo de la celda con comillas.
        char simbolo[MAX_LARGO_SIMBOLO + 2];
        // Le pone comillas al símbolo de la celda i (0 → '0'), porque así está guardado el alfabeto.
        convertir_simbolo(cinta[i], simbolo);
        // Si ese símbolo NO está en el alfabeto (el ! significa "no")...
        if (!existe_simbolo(simbolo)) {
            // ...avisa cuál es el símbolo que sobra...
            printf("ERROR: el simbolo '%s' de la entrada no pertenece al alfabeto.\n", cinta[i]);
            // ...y devuelve 0: la entrada no es válida.
            return 0;
        // Fin del if.
        }
    // Fin del for.
    }
    // Si revisó todo sin problemas, devuelve 1.
    return 1;   /* revisó todas las celdas y estaban bien */
// Fin de cinta_valida.
}

/* ===== EL CORAZÓN DE LA FASE B: la simulación completa =====
 * Lo llama main una vez por máquina. Parte en el estado inicial y repite
 * "leer → buscar regla → aplicarla" hasta que la máquina termina.
 * Hay 4 finales posibles: ENTRADA INVALIDA, DETENIDA, RECHAZA o ACEPTA. */
// Ejecuta la máquina que está sobre la mesa.
void ejecutar_maquina() {
/* Variables locales de esta ejecución: en qué estado va la máquina y cuántos pasos lleva.
 * El estado inicial se lo pide a turing.c, que es quien guardó la máquina. */
// "estado" guarda en qué estado va la máquina. Parte en el estado inicial.
char *estado = obtener_estado_inicial();
// "pasos" cuenta cuántos pasos se han dado. Parte en 0.
int pasos = 0;
    /* Final 1: la entrada trae símbolos fuera del alfabeto → no se ejecuta. */
    // Si la entrada NO es válida...
    if (!cinta_valida()) {
        // ...imprime el resultado...
        printf("Resultado: ENTRADA INVALIDA\n");
        // ...y termina sin ejecutar nada.
        return;
    // Fin del if.
    }
    /* El ciclo principal: cada vuelta es un paso de la máquina.
     * Se repite mientras NO esté en un estado final. */
    // Repite mientras el estado actual NO sea final.
    while (!es_estado_final(estado)) {
        /* Final 2: freno de seguridad. Una máquina de Turing puede no detenerse
         * nunca; si pasa MAX_PASOS (10.000), la paramos → DETENIDA. */
        // Si ya se dieron MAX_PASOS pasos...
        if (pasos >= MAX_PASOS) {
            // ...avisa que puede ser un bucle infinito...
            printf("ERROR: se alcanzó el límite de pasos (%d). Posible bucle infinito.\n", MAX_PASOS);
            // ...imprime el resultado DETENIDA...
            printf("Resultado: DETENIDA\n");
            // ...y termina.
            return;
            
        // Fin del if.
        }

        /* LEER: qué símbolo hay bajo el cabezal (con comillas, para que coincida
         * con como se guardaron las reglas). */
        // Espacio para guardar el símbolo bajo el cabezal, con comillas.
        char simbolo_actual[MAX_LARGO_SIMBOLO + 2];

        // Le pone comillas al símbolo que está bajo el cabezal:
        convertir_simbolo(
            // el símbolo de la celda donde está el cabezal,
            cinta[posicion_cabezal],
            // y dónde se guarda el resultado.
            simbolo_actual
        // Fin de la llamada.
        );

        /* BUSCAR: le pregunta a turing.c qué regla hay para (estado, símbolo).
         * Como la máquina es determinista, hay una sola o ninguna. */
        // t = la regla para (estado actual, símbolo leído). Si no hay ninguna, t queda en NULL.
        Transicion *t =
            // buscar_transicion está en turing.c.
            buscar_transicion(estado, simbolo_actual);

        /* Final 3: no hay regla para esta situación → la máquina se queda sin
         * camino → RECHAZA. */
        // Si no encontró ninguna regla...
        if (t == NULL) {
            // ...imprime el mensaje de máquina detenida:
            printf(
                // el texto, con dos %s que se reemplazan por...
                "Maquina detenida: no existe transicion para (%s, %s).\n",
                // ...el estado actual...
                estado,
                // ...y el símbolo leído.
                simbolo_actual
            // Fin del printf.
            );
            // Imprime el resultado RECHAZA.
            printf("Resultado: RECHAZA\n");

            // Termina la función.
            return;
        // Fin del if.
        }

        /* TRAZA: imprimir qué regla se va a usar en este paso. Si la regla tiene
         * una nota (las que creó insertar_subrutina al entrar o salir de una
         * subrutina), se agrega al lado: [entra a mover(3)] / [sale de mover]. */
        // Imprime la línea del paso (sin salto de línea al final, por si hay una nota):
        printf(
            // el molde, con un %d (número de paso) y cinco %s (textos),
            "\nPaso %d: %s, %s -> %s, %s, %s",
            // el número de paso (pasos + 1, para que el primero sea el 1),
            pasos + 1,
            // el estado de origen de la regla,
            t->estado_origen,
            // el símbolo que lee,
            t->simbolo_leido,
            // el estado de destino,
            t->estado_destino,
            // el símbolo que escribe,
            t->simbolo_escrito,
            // y el nombre del movimiento ("IZQ", "DER" o "QUIETO").
            nombre_movimiento(t->movimiento)
        // Fin del printf.
        );
        // Si la regla tiene una nota (el puntero no es NULL)...
        if (t->nota != NULL) {          
            // ...la imprime entre corchetes, al lado del paso.
            printf("   [%s]", t->nota);
        // Fin del if.
        }
        // Ahora sí, el salto de línea.
        printf("\n");

        /* APLICAR: escribir y mover en la cinta, y avanzar al estado nuevo. */
        // Aplica la regla a la cinta: escribe y mueve el cabezal.
        ejecutar_transicion(t);
        // La máquina pasa al estado de destino de la regla.
        estado = t->estado_destino;
        // Suma 1 al contador de pasos.
        pasos++;


        /* Mostrar cómo quedó todo después del paso. */
        // Imprime el estado actual y la celda donde quedó el cabezal.
        printf("Estado actual: %s   Cabezal: celda %d\n", estado, posicion_cabezal);
        // Imprime cómo quedó la cinta.
        mostrar_cinta();
    // Fin del while: vuelve arriba a preguntar si el estado es final.
    }

    /* Final 4: se salió del while porque el estado es final → ACEPTA.
     * (Después, main imprime la cinta final). */
    // Si salió del while, es porque llegó a un estado final. Imprime:
    printf(
        // el texto, con %s para el nombre del estado...
        "\nMaquina detenida en estado final: %s\n",
        // ...y el estado final al que llegó.
        estado
    // Fin del printf.
    );
    // Imprime el resultado ACEPTA.
    printf("Resultado: ACEPTA\n");
// Fin de ejecutar_maquina.
}
