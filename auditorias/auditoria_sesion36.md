# Bitácora de Requerimientos y Auditoría IA — Sesión 36
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Traducción de Comparaciones y Saltos  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Instrucciones cmp, jmp y saltos condicionales  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Con y sin signo:** `<` con signo es `jl` y sin signo es `jb`; `==` y `!=` son iguales en los dos (`je`/`jne`). Hice una tabla con las tres columnas para no equivocarme.
> - **Comparar el operador completo:** uso `strcmp` contra cada operador de la tabla; así `"="` o `"<>"` no se confunden con `==` o `<`.
> - **NULL:** la función `buscar` regresa -1 si el operador es `NULL`, y eso da `nop` o falso.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Mapeo de banderas de estado de CPU |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux x86-64. api_sesion36.h ya existe y
   no se puede modificar.
R: Ingeniero de compiladores experto en C y saltos condicionales x86-64.
E: Implementa salto_para() y evaluar_salto() de api_sesion36.h:
   1. Operadores válidos: <, <=, >, >=, ==, !=.
   2. Con signo: jl, jle, jg, jge; sin signo: jb, jbe, ja, jae; == -> je, != -> jne.
   3. Operador desconocido: salto_para regresa "nop" y evaluar_salto regresa 0.
   4. evaluar_salto(op, a, b) regresa 1 si la comparación es verdadera.
O: Solo el .c, empezando con #include "api_sesion36.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion36.h"
#include <string.h>

const char *salto_para(const char *operador, int con_signo) {
    if (strcmp(operador, "==") == 0) return "je";
    if (strcmp(operador, "!=") == 0) return "jne";
    if (strcmp(operador, "<") == 0)  return con_signo ? "jl"  : "jb";
    if (strcmp(operador, "<=") == 0) return con_signo ? "jle" : "jbe";
    if (strcmp(operador, ">") == 0)  return con_signo ? "jg"  : "ja";
    if (strcmp(operador, ">=") == 0) return con_signo ? "jge" : "jae";
    return "nop";
}

int evaluar_salto(const char *operador, long a, long b) {
    if (operador == NULL) return 0;
    switch (operador[0]) {
        case '<': return operador[1] == '=' ? a <= b : a < b;
        case '>': return operador[1] == '=' ? a >= b : a > b;
        case '=': return a == b;
        case '!': return a != b;
        default:  return 0;
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Estructuras if y ciclos en ensamblador

### Salida del harness
```text
=== AUDITORIA SESION 36 - Instrucciones cmp, jmp y saltos condicionales ===
Caso                               esperado:              obtenido:              resultado
[ 1] salto_para("<", 1)                 esperado: jl           obtenido: jl           OK
[ 2] salto_para("<", 0)                 esperado: jb           obtenido: jb           OK
[ 3] salto_para("==", 0)                esperado: je           obtenido: je           OK
[ 4] evaluar_salto("<", 3, 5)           esperado: 1            obtenido: 1            OK
[ 5] evaluar_salto(">=", 5, 5)          esperado: 1            obtenido: 1            OK
[ 6] evaluar_salto("!=", 7, 7)          esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion36.md
```

* [ ] Caso base y límites superados sin *Crash*. *(mi artesano sí; la IA truena con `salto_para(NULL, ...)`, ver reporte)*
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. En `evaluar_salto` la IA **solo mira el primer carácter** del operador, y `salto_para` no revisa NULL:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `evaluar_salto("=", 4, 4)` | 1 | 0 |
> | `evaluar_salto("<>", 1, 2)` | 1 | 0 |
> | `salto_para(NULL, 1)` | **Segmentation fault** | `nop` |
>
> 1. **Operadores inválidos:** `"="` y `"<>"` no existen en el contrato y deberían ser falso, pero la IA los toma como `==` y `<`. Además las dos funciones no se ponen de acuerdo: `salto_para("=")` da `nop` pero `evaluar_salto("=")` da verdadero.
> 2. **NULL:** `strcmp(NULL, ...)` truena.
>
> **Complejidad:** O(1): son 6 operadores fijos.

---
**Firma digital:** jordipech76-boop
