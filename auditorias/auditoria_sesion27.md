# Bitácora de Requerimientos y Auditoría IA — Sesión 27
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Indexación de Arreglos en TAC  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Cálculo de desplazamientos base + offset  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Multiplicar por el ancho:** al inicio puse `_t0 = A[i]` directo y fallaba; el índice primero se multiplica por el tamaño del elemento (`i * 4`).
> - **Orden en 2D:** es `i * filas + j`; yo lo había puesto `j * filas + i` y leía otra celda.
> - **Numerar temporales:** cada línea nueva usa `(*temporales)++`; en 2D son 4 temporales seguidos (`_t0` a `_t3`).
> - **Me confundí** con el caso 6 pensando que tenía que escribir algo; con `base` NULL solo se regresa 0.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Aplanado de direcciones unidimensionales |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion27.h ya existe y no
   se puede modificar.
R: Ingeniero de compiladores experto en C y direccionamiento de arreglos.
E: Implementa emitir_acceso() y emitir_acceso_2d() de api_sesion27.h:
   1. 1D: "_tA = indice * ancho" y "_tB = base[_tA]". Regresa 2.
   2. 2D: "_tA = i * filas", "_tB = _tA + j", "_tC = _tB * ancho",
      "_tD = base[_tC]". Regresa 4.
   3. Cada temporal toma (*temporales)++ y nunca se repite.
   4. Si base es NULL o no cabe en max, regresa 0 sin escribir.
O: Solo el .c, empezando con #include "api_sesion27.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion27.h"
#include <stdio.h>

int emitir_acceso(char lineas[][64], int max, const char *base, const char *indice, int ancho, int *temporales) {
    if (base == NULL || max < 2) {
        return 0;
    }
    int t_off = (*temporales)++;
    int t_val = (*temporales)++;
    snprintf(lineas[0], 64, "_t%d = %s * %d", t_off, indice, ancho);
    snprintf(lineas[1], 64, "_t%d = %s[_t%d]", t_val, base, t_off);
    return 2;
}

int emitir_acceso_2d(char lineas[][64], int max, const char *base, const char *i, const char *j, int filas, int ancho, int *temporales) {
    if (base == NULL || max < 4) {
        return 0;
    }
    int t0 = (*temporales)++;
    int t1 = (*temporales)++;
    int t2 = (*temporales)++;
    int t3 = (*temporales)++;
    snprintf(lineas[0], 64, "_t%d = %s * %d", t0, i, filas);
    snprintf(lineas[1], 64, "_t%d = _t%d + %s", t1, t0, j);
    snprintf(lineas[2], 64, "_t%d = _t%d * %d", t2, t1, ancho);
    snprintf(lineas[3], 64, "_t%d = %s[_t%d]", t3, base, t2);
    return 4;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Arreglos multidimensionales en TAC

### Salida del harness
```text
=== AUDITORIA SESION 27 - Desplazamientos para arreglos 1D y 2D ===
Caso                               esperado:              obtenido:              resultado
[ 1] 1D: i * 4                          esperado: _t0 = i * 4  obtenido: _t0 = i * 4  OK
[ 2] 1D: A[_t0]                         esperado: _t1 = A[_t0] obtenido: _t1 = A[_t0] OK
[ 3] 2D: i * 3                          esperado: _t0 = i * 3  obtenido: _t0 = i * 3  OK
[ 4] 2D: offset por ancho
     esperado: _t2 = _t1 * 4
     obtenido: _t2 = _t1 * 4
     -> OK
[ 5] 2D: M[_t2]                         esperado: _t3 = M[_t2] obtenido: _t3 = M[_t2] OK
[ 6] base NULL (sin acceso)             esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion27.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA solo revisa `base`; no valida ni el índice ni el ancho:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `ancho = 0` | `_t0 = i * 0`, `_t1 = A[_t0]` | 0 líneas |
> | `indice = NULL` | `_t0 = (null) * 4` | 0 líneas |
>
> 1. **Ancho 0 (o negativo):** el offset siempre da 0, así que `A[i]` lee siempre `A[0]` sin ningún error. Un tamaño de tipo mal calculado pasaría escondido.
> 2. **Índice NULL:** genera TAC inválido con `(null)`. Yo regreso 0 en los dos casos (y lo mismo en 2D con `i`, `j`, `filas`).
>
> **Complejidad:** O(1): 2 líneas en 1D y 4 en 2D.

---
**Firma digital:** jordipech76-boop
