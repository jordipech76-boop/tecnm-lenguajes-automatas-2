# Bitácora de Requerimientos y Auditoría IA — Sesión 28
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Constant Folding  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Plegado y simplificación de constantes  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Saber si es número:** primero usé `atoi` y `"x"` me daba 0, entonces `x + 3` se plegaba a 3. Cambié a `strtol` revisando que `fin` apunte al `'\0'`, así solo cuentan enteros completos.
> - **Resta negativa:** `7 - 10` tiene que salir `-3`; con `%ld` sale bien.
> - **División entre cero:** si no la reviso el programa truena con *Floating point exception*. Si el divisor es 0 dejo la instrucción original.
> - **Identidades:** las puse en los dos lados (`x + 0` y `0 + x`, `x * 1` y `1 * x`).

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Reducción estática en compilación |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion28.h ya existe y no
   se puede modificar.
R: Ingeniero de compiladores experto en C y optimización de código intermedio.
E: Implementa plegar(dst, cap, res, op, a, b) de api_sesion28.h:
   1. Si a y b son enteros completos, calcula y escribe "res = valor".
   2. x + 0 y x * 1 -> "res = x"; x * 0 -> "res = 0".
   3. Si el divisor es 0 o no se puede simplificar, escribe "res = a op b".
   4. Nunca más de cap bytes en dst.
O: Solo el .c, empezando con #include "api_sesion28.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion28.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int es_numero(const char *s) {
    if (s == NULL || *s == '\0') return 0;
    if (*s == '-') s++;
    return isdigit((unsigned char)*s);
}

void plegar(char *dst, int cap, const char *res, const char *op, const char *a, const char *b) {
    int na = es_numero(a);
    int nb = es_numero(b);

    if (na && nb) {
        int x = atoi(a);
        int y = atoi(b);
        switch (op[0]) {
            case '+': snprintf(dst, cap, "%s = %d", res, x + y); return;
            case '-': snprintf(dst, cap, "%s = %d", res, x - y); return;
            case '*': snprintf(dst, cap, "%s = %d", res, x * y); return;
            case '/':
                if (y != 0) { snprintf(dst, cap, "%s = %d", res, x / y); return; }
                break;
        }
    }
    if (op[0] == '+' && nb && atoi(b) == 0) { snprintf(dst, cap, "%s = %s", res, a); return; }
    if (op[0] == '*' && nb && atoi(b) == 1) { snprintf(dst, cap, "%s = %s", res, a); return; }
    if (op[0] == '*' && nb && atoi(b) == 0) { snprintf(dst, cap, "%s = 0", res); return; }

    snprintf(dst, cap, "%s = %s %s %s", res, a, op, b);
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Simplificación de expresiones constantes

### Salida del harness
```text
=== AUDITORIA SESION 28 - Plegado de constantes e identidades ===
Caso                               esperado:              obtenido:              resultado
[ 1] 3 + 5                              esperado: _t0 = 8      obtenido: _t0 = 8      OK
[ 2] 2 * 3                              esperado: _t0 = 6      obtenido: _t0 = 6      OK
[ 3] 7 - 10                             esperado: _t0 = -3     obtenido: _t0 = -3     OK
[ 4] x + 0                              esperado: _t0 = x      obtenido: _t0 = x      OK
[ 5] x + y (sin plegar)                 esperado: _t0 = x + y  obtenido: _t0 = x + y  OK
[ 6] 10 / 0 (no plegar)                 esperado: _t0 = 10 / 0 obtenido: _t0 = 10 / 0 OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion28.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA decide si es número **viendo solo el primer carácter** y luego usa `atoi`:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `3x + 5` | `_t0 = 8` | `_t0 = 3x + 5` |
> | `2147483647 * 2` | `_t0 = -2` (desbordó) | `_t0 = 2147483647 * 2` |
> | `1 * x` | `_t0 = 1 * x` | `_t0 = x` |
>
> 1. **Texto sobrante:** el contrato dice "nada de prefijos ni texto sobrante", pero `3x` pasa como 3. Cambia el resultado del programa.
> 2. **Desbordamiento:** multiplica en `int`, que es comportamiento indefinido; plegó a un número equivocado. Yo calculo en `long` y si no cabe en `int` no pliego.
> 3. **Identidad del lado izquierdo:** no es error pero se pierde la optimización.
>
> **Complejidad:** O(L), L = largo de los operandos (lo que tarda `strtol`).

---
**Firma digital:** jordipech76-boop
