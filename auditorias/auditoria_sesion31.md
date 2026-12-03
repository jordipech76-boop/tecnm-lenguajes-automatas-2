# Bitácora de Requerimientos y Auditoría IA — Sesión 31
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Introducción a Ensamblador x86-64  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Mapeo de TAC a instrucciones mov/add/sub  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Leer el cuádruplo:** primero quería usar `sscanf`, pero no te dice si sobró texto ni si faltó el segundo número. Lo hice a mano con `strtol` revisando cada parte (`tN`, `=`, número, operador, número).
> - **Números negativos:** `10 - 25` da `-15`; con `strtol` el signo se lee solo.
> - **Overflow:** en C sumar dos `long` que se pasan es comportamiento indefinido, pero la CPU solo da la vuelta. Por eso hago la cuenta con `unsigned long` y luego regreso a `long`.
> - **Error:** se me olvidó `#include <errno.h>` y `errno` salía como no declarado.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Sintaxis estándar de ensamblador GNU |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux x86-64. api_sesion31.h ya existe y
   no se puede modificar.
R: Ingeniero de compiladores experto en C y ensamblador x86-64 (sintaxis AT&T).
E: Implementa mnemonico() y ejecutar_tac() de api_sesion31.h:
   1. mnemonico: '+' -> "addq", '-' -> "subq", '*' -> "imulq", otro -> "nop".
   2. ejecutar_tac recibe "tN = A op B" con A y B literales decimales con signo
      y regresa el resultado como lo calcularía la CPU en 64 bits.
   3. Un cuádruplo mal formado (falta algo, operador desconocido) vale 0.
O: Solo el .c, empezando con #include "api_sesion31.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion31.h"
#include <stdio.h>

const char *mnemonico(char op) {
    switch (op) {
        case '+': return "addq";
        case '-': return "subq";
        case '*': return "imulq";
        default:  return "nop";
    }
}

long ejecutar_tac(const char *tac) {
    long a = 0, b = 0;
    char op = '+';
    sscanf(tac, "%*s = %ld %c %ld", &a, &op, &b);

    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        default:  return 0;
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Ejecución de operaciones aritméticas en CPU

### Salida del harness
```text
=== AUDITORIA SESION 31 - Mapeo de TAC a instrucciones mov/add/sub ===
Caso                               esperado:              obtenido:              resultado
[ 1] mnemonico('+')                     esperado: addq         obtenido: addq         OK
[ 2] mnemonico('*')                     esperado: imulq        obtenido: imulq        OK
[ 3] mnemonico('?')                     esperado: nop          obtenido: nop          OK
[ 4] ejecutar_tac("t0 = 4 + 5")         esperado: 9            obtenido: 9            OK
[ 5] ejecutar_tac("t1 = 10 - 25")       esperado: -15          obtenido: -15          OK
[ 6] ejecutar_tac("t2 = 7 * 6")         esperado: 42           obtenido: 42           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion31.md
```

* [ ] Caso base y límites superados sin *Crash*. *(mi artesano sí; la IA truena con `NULL`, ver reporte)*
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA usa `sscanf` y **no revisa lo que regresa**:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `"t3 = 8 +"` (falta B) | 8 | 0 |
> | `NULL` | **Segmentation fault** | 0 |
>
> 1. **Mal formado:** si falta el segundo número, `b` se queda en 0 y la IA regresa `8 + 0`. El contrato dice que vale cero.
> 2. **NULL:** `sscanf(NULL, ...)` truena. Yo reviso el puntero antes.
> 3. Además la IA hace `a + b` con `long`, que si se desborda es comportamiento indefinido; yo uso `unsigned long` igual que la CPU.
>
> **Complejidad:** O(L), L = largo del cuádruplo.

---
**Firma digital:** jordipech76-boop
