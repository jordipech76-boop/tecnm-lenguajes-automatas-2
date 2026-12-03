/* plegado.c - plegado de constantes y propagacion de temporales (--tac).
 * Responsable: Oscar.
 *
 * Es el pase de los laboratorios 28 y 30, sobre la lista de cuadruplos:
 *   1. Plegar: si los dos operandos de "x = a op b" son numeros, se hace la
 *      cuenta y queda la copia "x = resultado". Igual con "x = -a".
 *      Las comparaciones dan 1 o 0.
 *   2. Propagar: si un temporal quedo como copia de un numero (_t0 = 6), ese
 *      numero reemplaza a _t0 en las instrucciones que lo leen. Es seguro
 *      porque cada temporal se asigna una sola vez. Con las variables NO se
 *      hace: una variable cambia dentro de un while o en una rama del if.
 * La copia "_t0 = 6" se queda; la quita eliminar_codigo_muerto (muerto.c)
 * cuando ya nadie la lee.
 *
 * Lo que NO se pliega, porque cambiaria lo que pasa al ejecutar:
 *   - una division entre cero (en --run es un error)
 *   - un resultado que no cabe en int (INT_MAX + 1, INT_MIN / -1, -INT_MIN)
 */
#include "tac.h"

#include <limits.h>
#include <string.h>

/* Calcula a op b como lo haria --run (evaluador.c). Devuelve 1 si se puede
 * plegar y deja el resultado en *r; 0 si hay que dejarlo para la ejecucion. */
static int calcular(const char *op, int a, int b, int *r) {
    long long x = a, y = b, v;

    if (strcmp(op, "+") == 0)       v = x + y;
    else if (strcmp(op, "-") == 0)  v = x - y;
    else if (strcmp(op, "*") == 0)  v = x * y;
    else if (strcmp(op, "/") == 0) {
        if (y == 0) return 0;              /* el error se queda para la ejecucion */
        v = x / y;                         /* trunca hacia cero, igual que en C */
    }
    else if (strcmp(op, "<") == 0)  v = x < y;
    else if (strcmp(op, "<=") == 0) v = x <= y;
    else if (strcmp(op, ">") == 0)  v = x > y;
    else if (strcmp(op, ">=") == 0) v = x >= y;
    else if (strcmp(op, "==") == 0) v = x == y;
    else if (strcmp(op, "!=") == 0) v = x != y;
    else return 0;                         /* operador desconocido: no se toca */

    if (v < INT_MIN || v > INT_MAX) return 0;
    *r = (int)v;
    return 1;
}

/* Convierte q en la copia "res = valor". */
static void volver_copia(Cuadruplo *q, int valor) {
    q->tipo = TAC_COPIA;
    snprintf(q->a, TAC_TEXTO, "%d", valor);
    q->op[0] = '\0';
    q->b[0] = '\0';
}

/* Paso 1 sobre una instruccion. Devuelve 1 si la plego. */
static int plegar(Cuadruplo *q) {
    int a, b, r;
    if (q->tipo == TAC_BINARIA && tac_es_literal(q->a, &a) && tac_es_literal(q->b, &b)
        && calcular(q->op, a, b, &r)) {
        volver_copia(q, r);
        return 1;
    }
    if (q->tipo == TAC_NEG && tac_es_literal(q->a, &a) && a != INT_MIN) {
        volver_copia(q, -a);
        return 1;
    }
    return 0;
}

/* Si el operando es el temporal 'tmp', lo cambia por 'num'. */
static int reemplazar(char operando[TAC_TEXTO], const char *tmp, const char *num) {
    if (strcmp(operando, tmp) != 0) return 0;
    strcpy(operando, num);
    return 1;
}

/* Paso 2: la copia "tmp = num" en v[i] se propaga a las instrucciones que leen
 * tmp. Solo se cambian los campos que se leen (a y b); res es destino o etiqueta. */
static int propagar(Tac *t, int i, int valor) {
    const Cuadruplo *c = &t->v[i];
    int cambios = 0;
    for (int j = 0; j < t->n; j++) {
        Cuadruplo *q = &t->v[j];
        switch (q->tipo) {
        case TAC_BINARIA:
            cambios += reemplazar(q->a, c->res, c->a);
            cambios += reemplazar(q->b, c->res, c->a);
            break;
        case TAC_NEG:
            /* -INT_MIN no cabe y no se pliega: se deja "_t2 = -_t1" en vez de "--2147483648" */
            if (valor != INT_MIN) cambios += reemplazar(q->a, c->res, c->a);
            break;
        case TAC_COPIA:
        case TAC_IFFALSO:
        case TAC_PRINT:
            if (j != i) cambios += reemplazar(q->a, c->res, c->a);
            break;
        default:
            break;                          /* goto y etiquetas no leen operandos */
        }
    }
    return cambios;
}

int plegar_constantes(Tac *t) {
    if (t == NULL) return 0;

    int cambios = 0;
    int valor;
    /* En orden: al plegar _t0 y propagarlo, la instruccion que lo usaba (mas
     * abajo) ya tiene dos numeros cuando le toca su turno. Asi 2 * 3 + 4
     * queda en una sola pasada. */
    for (int i = 0; i < t->n; i++) {
        Cuadruplo *q = &t->v[i];
        cambios += plegar(q);
        if (q->tipo == TAC_COPIA && tac_es_temporal(q->res) && tac_es_literal(q->a, &valor)) {
            cambios += propagar(t, i, valor);
        }
    }
    return cambios;
}
