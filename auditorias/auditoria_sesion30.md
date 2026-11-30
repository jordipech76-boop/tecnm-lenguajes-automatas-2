# Bitácora de Requerimientos y Auditoría IA — Sesión 30
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 3: Generador de TAC End-to-End  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Traductor completo de AST a TAC  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Recursión:** primero resuelvo hijo izquierdo y derecho, y luego decido si pliego, si aplico identidad o si emito `_tN = a op b`.
> - **Saber si un hijo es constante:** hago que la función regrese 1 si el subárbol quedó en literal, así `(2+3)*(4+5)` llega hasta `45` sin emitir líneas.
> - **Número de temporal:** como cada línea crea un temporal, uso `_t` + número de línea; así `x*y + 6` sale `_t0` y `_t1`.
> - **Me tronó** con *Floating point exception* probando `10 / 0`; agregué que si el divisor es 0 no se pliega y la línea se emite.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Contrato de Emisión Lineal Optimizada |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion30.h ya existe (struct
   Nodo con tipo 'N'/'V'/'B', op, valor[16], izq, der) y no se puede modificar.
R: Ingeniero de compiladores experto en C y optimización de TAC.
E: Implementa generar_tac_opt(raiz, lineas, max, resultado, cap):
   1. Recorre el árbol en postorden; si los dos hijos son constantes, pliega
      sin emitir línea.
   2. Resuelve x + 0, x * 1 y x * 0 sin emitir operación.
   3. Si no, emite "_tN = izq op der" (N = número de línea).
   4. No pliegues una división entre cero.
   5. Escribe en resultado el literal o temporal final y regresa cuántas líneas emitió.
O: Solo el .c, empezando con #include "api_sesion30.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion30.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int es_constante(const char *s) {
    char *fin;
    strtol(s, &fin, 10);
    return *s != '\0' && *fin == '\0';
}

static void traducir(const Nodo *nodo, char lineas[][64], int max, int *n, char *lugar) {
    if (nodo->tipo != 'B') {
        strcpy(lugar, nodo->valor);
        return;
    }
    char izq[16], der[16];
    traducir(nodo->izq, lineas, max, n, izq);
    traducir(nodo->der, lineas, max, n, der);

    if (es_constante(izq) && es_constante(der)) {
        long a = strtol(izq, NULL, 10);
        long b = strtol(der, NULL, 10);
        long r = 0;
        switch (nodo->op) {
            case '+': r = a + b; break;
            case '-': r = a - b; break;
            case '*': r = a * b; break;
            case '/': r = a / b; break;
        }
        snprintf(lugar, 16, "%ld", r);
        return;
    }
    if (nodo->op == '+' && strcmp(der, "0") == 0) { strcpy(lugar, izq); return; }
    if (nodo->op == '*' && strcmp(der, "1") == 0) { strcpy(lugar, izq); return; }
    if (nodo->op == '*' && strcmp(der, "0") == 0) { strcpy(lugar, "0"); return; }

    if (*n < max) {
        snprintf(lugar, 16, "_t%d", *n);
        snprintf(lineas[*n], 64, "%s = %s %c %s", lugar, izq, nodo->op, der);
        (*n)++;
    }
}

int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap) {
    int n = 0;
    char lugar[16];
    traducir(raiz, lineas, max, &n, lugar);
    snprintf(resultado, cap, "%s", lugar);
    return n;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Suite de 5 programas complejos

### Salida del harness
```text
=== AUDITORIA SESION 30 - AST a TAC optimizado de punta a punta ===
Caso                               esperado:              obtenido:              resultado
[ 1] x + 2 * 3 (linea)                  esperado: _t0 = x + 6  obtenido: _t0 = x + 6  OK
[ 2] x + 2 * 3 (resultado)              esperado: _t0          obtenido: _t0          OK
[ 3] x * y + 2 * 3
     esperado: _t1 = _t0 + 6
     obtenido: _t1 = _t0 + 6
     -> OK
[ 4] todo constante: sin lineas         esperado: 0            obtenido: 0            OK
[ 5] todo constante: resultado          esperado: 45           obtenido: 45           OK
[ 6] x + 0 (identidad)                  esperado: x            obtenido: x            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion30.md
```

* [ ] Caso base y límites superados sin *Crash*. *(mi artesano sí; la IA truena con `10 / 0`, ver reporte)*
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6, pero el harness no prueba la división entre cero, y la IA **sí la pliega**: hace `a / b` sin revisar `b`, aunque el prompt lo pedía.
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `10 / 0` | **truena**: *Floating point exception* (código 136) | `_t0 = 10 / 0`, resultado `_t0` |
> | hijo `NULL` (`x + NULL`) | no llegó (ya había tronado); no revisa NULL | regresa -1 |
>
> 1. **División entre cero:** el compilador no debe morir por un programa del usuario; la división se deja para el backend. Yo pliego solo si `!(op == '/' && b == 0)`.
> 2. **Árbol roto o sin espacio:** la IA usa `nodo->tipo` sin revisar NULL y, si se acaba `max`, deja `lugar` sin valor. Yo marco error y regreso -1.
>
> **Complejidad:** O(N), N = nodos del árbol (cada nodo se visita una vez).

---
**Firma digital:** jordipech76-boop
