# Bitácora de Requerimientos y Auditoría IA — Sesión 25
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Control de Flujo: Bucles while y for  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Estructura de ciclo en instrucciones TAC  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Orden de las líneas:** al principio puse el `GOTO` de regreso antes del `IFFALSE` y el ciclo nunca salía. Lo correcto es marca → `IFFALSE cond GOTO fin` → cuerpo → `GOTO inicio` → marca de fin.
> - **Las dos etiquetas:** cada ciclo gasta dos (`L0`/`L1`); el segundo ciclo tiene que seguir en `L2`, por eso uso `(*etiquetas)++` dos veces.
> - **El `post` del for:** va **antes** del `GOTO` de regreso; si lo pongo después nunca se ejecuta.
> - **Error de compilación:** se me olvidó el paréntesis en `(*n)++` y puse `*n++`, que mueve el puntero y no el contador. `-Werror` me avisó por "value computed is not used".

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Garantía de actualización de iterador |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion25.h ya existe y no
   se puede modificar.
R: Ingeniero de compiladores experto en C y generación de código intermedio.
E: Implementa emitir_while() y emitir_for() de api_sesion25.h:
   1. while: "Lk:", "IFFALSE cond GOTO Lk+1", "GOTO Lk", "Lk+1:".
   2. for: inicio, "Lk:", "IFFALSE cond GOTO Lk+1", post, "GOTO Lk", "Lk+1:".
      Si inicio o post son NULL esa línea no se emite.
   3. Cada ciclo toma dos etiquetas de *etiquetas y escribe a partir de lineas[*n],
      avanzando *n. Nunca más de max líneas.
O: Solo el .c, empezando con #include "api_sesion25.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion25.h"
#include <stdio.h>

void emitir_while(char lineas[][64], int max, int *n, const char *cond, int *etiquetas) {
    (void)max;
    int inicio = *etiquetas;
    int fin = *etiquetas + 1;
    *etiquetas += 2;

    snprintf(lineas[*n], 64, "L%d:", inicio);                    (*n)++;
    snprintf(lineas[*n], 64, "IFFALSE %s GOTO L%d", cond, fin);  (*n)++;
    snprintf(lineas[*n], 64, "GOTO L%d", inicio);                (*n)++;
    snprintf(lineas[*n], 64, "L%d:", fin);                       (*n)++;
}

void emitir_for(char lineas[][64], int max, int *n, const char *inicio, const char *cond, const char *post, int *etiquetas) {
    (void)max;
    int ini = *etiquetas;
    int fin = *etiquetas + 1;
    *etiquetas += 2;

    if (inicio != NULL) {
        snprintf(lineas[*n], 64, "%s", inicio);
        (*n)++;
    }
    snprintf(lineas[*n], 64, "L%d:", ini);                       (*n)++;
    snprintf(lineas[*n], 64, "IFFALSE %s GOTO L%d", cond, fin);  (*n)++;
    if (post != NULL) {
        snprintf(lineas[*n], 64, "%s", post);
        (*n)++;
    }
    snprintf(lineas[*n], 64, "GOTO L%d", ini);                   (*n)++;
    snprintf(lineas[*n], 64, "L%d:", fin);                       (*n)++;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Bucles anidados y condiciones de parada

### Salida del harness
```text
=== AUDITORIA SESION 25 - Esqueleto TAC de while y for ===
Caso                               esperado:              obtenido:              resultado
[ 1] while: marca de inicio             esperado: L0:          obtenido: L0:          OK
[ 2] while: condicion
     esperado: IFFALSE a < b GOTO L1
     obtenido: IFFALSE a < b GOTO L1
     -> OK
[ 3] dos ciclos sin colision            esperado: L2:          obtenido: L2:          OK
[ 4] for: inicializacion                esperado: i = 0        obtenido: i = 0        OK
[ 5] for: actualizacion                 esperado: i = i + 1    obtenido: i = i + 1    OK
[ 6] for sin post (NULL)                esperado: 5            obtenido: 5            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion25.md
```

* [x] Caso base y límites superados sin *Crash*.
* [ ] No existen accesos fuera de límites ni *Memory Leaks*. *(mi artesano sí; la IA ignora `max` y se sale del arreglo, ver reporte)*
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA recibe `max` pero lo **ignora** (`(void)max;`), así que escribe las 4 líneas aunque no quepan. Lo probé con un arreglo de 3 líneas seguido de otro buffer:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `while` con `max = 3` | escribe 4 líneas, `n = 4`, y **pisa el buffer de al lado** (quedó con `L1:`) | no escribe nada, `n = 0` |
>
> **Por qué importa:** es un desbordamiento de arreglo; en un programa con varios ciclos se corrompe memoria sin que truene en el momento. Yo calculo cuántas líneas lleva el ciclo (4, o hasta 6 en el for) y si `*n + total > max` no emito nada ni gasto etiquetas.
>
> **Complejidad:** O(1): a lo mucho 6 líneas por ciclo.

---
**Firma digital:** jordipech76-boop
