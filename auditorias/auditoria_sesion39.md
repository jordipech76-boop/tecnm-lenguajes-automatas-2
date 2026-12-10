# Bitácora de Requerimientos y Auditoría IA — Sesión 39
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Auditoría de Rendimiento y Memoria  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Inspección de tiempos y fugas de memoria  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Bloques de arena:** al principio hice `objetos * tamano / bloque` y en `(5, 40, 100)` me daba 2, pero en un bloque de 100 solo caben **2** objetos de 40 (sobran 20 y el tercero no se parte). Lo correcto es ver cuántos caben por bloque (`bloque / tamano`) y sacar el techo de `objetos / por_bloque`.
> - **Sin multiplicar:** así además me ahorro el overflow de `objetos * tamano` con números grandes.
> - **Bitácora:** recorro los tokens separados por espacio. Si llega una `f` sin reservas vivas, o un token que no es exactamente `m` o `f`, regreso -1.
> - **Datos raros:** con bloque 0 o un objeto más grande que el bloque regreso -1, para no dividir entre cero.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Compilador sin memory leaks en Heap |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion39.h ya existe y no
   se puede modificar.
R: Ingeniero de compiladores experto en C y manejo de memoria (arenas, fugas).
E: Implementa bloques_arena() y fugas_en_log() de api_sesion39.h:
   1. bloques_arena(objetos, tamano, bloque): cuántos bloques de arena hacen
      falta; cada bloque se llena antes de pedir otro y se reserva completo.
   2. fugas_en_log(log): tokens separados por espacios, "m" reserva y "f" libera;
      regresa cuántas reservas quedaron vivas.
   3. Más liberaciones que reservas o un token inválido -> -1.
O: Solo el .c, empezando con #include "api_sesion39.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion39.h"
#include <stddef.h>

int bloques_arena(int objetos, int tamano, int bloque) {
    if (objetos <= 0) {
        return 0;
    }
    int total = objetos * tamano;
    return (total + bloque - 1) / bloque;
}

int fugas_en_log(const char *log) {
    if (log == NULL) {
        return -1;
    }
    int vivas = 0;
    for (const char *p = log; *p != '\0'; p++) {
        if (*p == 'm') {
            vivas++;
        } else if (*p == 'f') {
            vivas--;
            if (vivas < 0) {
                return -1;
            }
        }
    }
    return vivas;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Compilación de programas largos

### Salida del harness
```text
=== AUDITORIA SESION 39 - Inspeccion de tiempos y fugas de memoria ===
Caso                               esperado:              obtenido:              resultado
[ 1] bloques_arena(1000, 32, 4096)      esperado: 8            obtenido: 8            OK
[ 2] bloques_arena(10, 32, 1024)        esperado: 1            obtenido: 1            OK
[ 3] bloques_arena(0, 32, 4096)         esperado: 0            obtenido: 0            OK
[ 4] fugas_en_log("m f")                esperado: 0            obtenido: 0            OK
[ 5] fugas_en_log("m m f")              esperado: 1            obtenido: 1            OK
[ 6] fugas_en_log("f")                  esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion39.md
```

* [ ] Caso base y límites superados sin *Crash*. *(mi artesano sí; la IA truena con `bloque = 0`, ver reporte)*
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6, pero la IA calcula `(objetos * tamano + bloque - 1) / bloque` y lee la bitácora **carácter por carácter**:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `bloques_arena(5, 40, 100)` | 2 | 3 |
> | `bloques_arena(100000, 32768, 4096)` | -248575 | -1 |
> | `bloques_arena(3, 8, 0)` | **Floating point exception** | -1 |
> | `fugas_en_log("m x")` | 1 | -1 |
> | `fugas_en_log("mm f")` | 1 | -1 |
>
> 1. **Objetos partidos:** la IA suma bytes como si un objeto se pudiera partir entre dos bloques. Con objetos de 40 en bloques de 100 pide 2 bloques cuando hacen falta 3, y el programa se quedaría sin memoria.
> 2. **Overflow:** `objetos * tamano` se pasa de `int` y da un número negativo de bloques.
> 3. **Bloque 0:** divide entre cero y el programa truena.
> 4. **Tokens inválidos:** el contrato dice que cualquier otro token es inválido, pero la IA ignora la `x` y cuenta `"mm"` como dos reservas.
>
> **Complejidad:** O(1) para los bloques; O(L) para la bitácora, L = largo del texto.

---
**Firma digital:** jordipech76-boop
