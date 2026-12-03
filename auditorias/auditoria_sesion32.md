# Bitácora de Requerimientos y Auditoría IA — Sesión 32
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Asignación Ingenua de Registros  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Asignador directo de temporales a registros  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Error de compilación:** puse `temporal == NULL` y gcc dijo `'NULL' undeclared`; solo tenía `ctype.h` y `limits.h`. Agregué `#include <stddef.h>`.
> - **Validar el nombre:** no basta con que empiece con `t`; todo lo demás tienen que ser dígitos y al menos uno. `"t"`, `"tx"` y `"t1a"` son inválidos.
> - **La cuenta:** `t0` va en `-8(%rbp)`, `t7` en `-64(%rbp)`: es `-8 * (N + 1)`. Reviso que no se pase de `int`.
> - **Registros:** también los índices negativos regresan `ninguno`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Uso de registros de propósito general |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux x86-64. api_sesion32.h ya existe y
   no se puede modificar.
R: Ingeniero de compiladores experto en C y asignación de registros.
E: Implementa slot_temporal() y registro_de_trabajo() de api_sesion32.h:
   1. slot_temporal("tN") regresa -8 * (N + 1). Si el nombre no es 't' seguido de
      dígitos, regresa 0.
   2. registro_de_trabajo(i): 0 "%rax", 1 "%rbx", 2 "%r10", 3 "%r11";
      cualquier otro índice regresa "ninguno".
O: Solo el .c, empezando con #include "api_sesion32.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion32.h"
#include <stdlib.h>

int slot_temporal(const char *temporal) {
    if (temporal == NULL || temporal[0] != 't') {
        return 0;
    }
    int n = atoi(temporal + 1);
    return -8 * (n + 1);
}

const char *registro_de_trabajo(int indice) {
    static const char *registros[] = { "%rax", "%rbx", "%r10", "%r11" };
    if (indice >= 4) {
        return "ninguno";
    }
    return registros[indice];
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Mapeo eficiente de registros RAX, RBX

### Salida del harness
```text
=== AUDITORIA SESION 32 - Asignador directo de temporales a registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] slot_temporal("t0")                esperado: -8           obtenido: -8           OK
[ 2] slot_temporal("t7")                esperado: -64          obtenido: -64          OK
[ 3] slot_temporal("x")                 esperado: 0            obtenido: 0            OK
[ 4] registro_de_trabajo(0)             esperado: %rax         obtenido: %rax         OK
[ 5] registro_de_trabajo(3)             esperado: %r11         obtenido: %r11         OK
[ 6] registro_de_trabajo(4)             esperado: ninguno      obtenido: ninguno      OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion32.md
```

* [x] Caso base y límites superados sin *Crash*.
* [ ] No existen accesos fuera de límites ni *Memory Leaks*. *(mi artesano sí; la IA lee fuera del arreglo con índice negativo, ver reporte)*
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA usa `atoi` después de la `t` y solo revisa `indice >= 4`:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `slot_temporal("t")` | -8 | 0 |
> | `slot_temporal("tx")` | -8 | 0 |
> | `slot_temporal("t1a")` | -16 | 0 |
> | `registro_de_trabajo(-1)` | lee `registros[-1]` (basura) | `ninguno` |
>
> 1. **Nombres inválidos:** `atoi` regresa 0 si no hay número y se para en la primera letra, así que `"tx"` termina en el mismo lugar que `t0`. Dos variables distintas usarían la misma ranura de la pila.
> 2. **Índice negativo:** con `-fsanitize=address` sale `global-buffer-overflow ... READ of size 8`. Yo reviso `indice < 0 || indice >= 4`.
>
> **Complejidad:** O(L) para el nombre; O(1) para el registro.

---
**Firma digital:** jordipech76-boop
