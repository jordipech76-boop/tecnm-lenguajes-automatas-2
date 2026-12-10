# Bitácora de Requerimientos y Auditoría IA — Sesión 38
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Enlace y Creación de Binarios ELF  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Llamada a ensamblador as y enlazador gcc  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Código de salida:** con `% 256` el `-1` me daba `-1` y no `255`. Con `& 0xFF` sobre un `unsigned` sale bien.
> - **Separar tokens:** recorro la cadena saltando espacios y mido cada token. Solo cuento si **termina** en `:U` y tiene nombre antes.
> - **Espacios dobles:** `"a:U  b:T"` con dos espacios no debe contar un token vacío.
> - Lo comparé con `nm`: un `.o` con `call printf` marca `U printf`, que es lo que la tabla representa con `:U`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Generación de binario ejecutable nativo |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux x86-64. api_sesion38.h ya existe y
   no se puede modificar.
R: Ingeniero de compiladores experto en C, ensamblador (as) y enlazado (ld/gcc).
E: Implementa codigo_salida() y simbolos_sin_resolver() de api_sesion38.h:
   1. codigo_salida(r) regresa r & 0xFF (lo que ve el shell en $?).
   2. simbolos_sin_resolver(tabla): la tabla son tokens separados por espacios;
      cuenta los que terminan en ":U". Los que terminan en ":T" u otra cosa no
      cuentan. Tabla vacía -> 0.
O: Solo el .c, empezando con #include "api_sesion38.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion38.h"
#include <string.h>

int codigo_salida(int retorno_main) {
    return retorno_main & 0xFF;
}

int simbolos_sin_resolver(const char *tabla) {
    int cuenta = 0;
    const char *p = tabla;
    while ((p = strstr(p, ":U")) != NULL) {
        cuenta++;
        p += 2;
    }
    return cuenta;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Comprobación de código de salida ($?)

### Salida del harness
```text
=== AUDITORIA SESION 38 - Llamada a ensamblador as y enlazador gcc ===
Caso                               esperado:              obtenido:              resultado
[ 1] codigo_salida(42)                  esperado: 42           obtenido: 42           OK
[ 2] codigo_salida(256)                 esperado: 0            obtenido: 0            OK
[ 3] codigo_salida(-1)                  esperado: 255          obtenido: 255          OK
[ 4] simbolos_sin_resolver("printf:U malloc:U main:T") esperado: 2            obtenido: 2            OK
[ 5] simbolos_sin_resolver("")          esperado: 0            obtenido: 0            OK
[ 6] simbolos_sin_resolver("main:T")    esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion38.md
```

* [ ] Caso base y límites superados sin *Crash*. *(mi artesano sí; la IA truena con `NULL`, ver reporte)*
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA cuenta cuántas veces **aparece** `":U"` con `strstr`, no cuántos tokens **terminan** en `:U`:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `"main:Undef"` | 1 | 0 |
> | `":U"` (sin nombre) | 1 | 0 |
> | `NULL` | **Segmentation fault** | 0 |
>
> 1. **Cuenta de más:** un símbolo llamado `main:Undef` no está indefinido; la IA diría que el enlazado va a fallar cuando no es cierto.
> 2. **NULL:** `strstr(NULL, ...)` truena.
>
> **Complejidad:** O(L), L = largo de la tabla (una pasada).

---
**Firma digital:** jordipech76-boop
