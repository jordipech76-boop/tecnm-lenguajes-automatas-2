# Bitácora de Requerimientos y Auditoría IA — Sesión 26
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** TAC para Llamadas a Funciones  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Instrucciones param, call y return  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Contar los PARAM:** el número del `CALL` no siempre es 2; hay que contar solo los argumentos que no son `NULL`. En `CALL p, 0` me salía 2 porque lo tenía fijo.
> - **Llamada anidada `f(g(x))`:** primero va la llamada de adentro (`_t0 = CALL g, 1`) y su resultado es el PARAM de afuera. Como uso `*n`, las líneas se van acumulando solas.
> - **Sin resultado:** si `resultado` es `NULL` se escribe `CALL f, n` sin el `=`.
> - **Warning:** `snprintf` con `cap` de tipo `int` me marcó conversión de signo; lo arreglé con `(size_t)cap`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Convención de paso de argumentos TAC |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion26.h ya existe y no
   se puede modificar.
R: Ingeniero de compiladores experto en C y código de tres direcciones.
E: Implementa emitir_llamada() y emitir_return() de api_sesion26.h:
   1. Por cada argumento no NULL (a1 y luego a2) escribe "PARAM x" en lineas[*n]
      y avanza *n.
   2. Después escribe "res = CALL f, k" (k = PARAM emitidos) o "CALL f, k" si
      resultado es NULL.
   3. emitir_return escribe "RETURN v" o solo "RETURN" si valor es NULL.
   4. No escribas más de max líneas.
O: Solo el .c, empezando con #include "api_sesion26.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion26.h"
#include <stdio.h>

int emitir_llamada(char lineas[][64], int max, int *n, const char *funcion, const char *a1, const char *a2, const char *resultado) {
    int params = 0;
    const char *args[2] = { a1, a2 };

    for (int k = 0; k < 2; k++) {
        if (args[k] != NULL && *n < max) {
            snprintf(lineas[*n], 64, "PARAM %s", args[k]);
            (*n)++;
            params++;
        }
    }
    if (*n < max) {
        if (resultado != NULL) {
            snprintf(lineas[*n], 64, "%s = CALL %s, %d", resultado, funcion, params);
        } else {
            snprintf(lineas[*n], 64, "CALL %s, %d", funcion, params);
        }
        (*n)++;
    }
    return params;
}

void emitir_return(char *dst, int cap, const char *valor) {
    if (valor != NULL) {
        snprintf(dst, cap, "RETURN %s", valor);
    } else {
        snprintf(dst, cap, "RETURN");
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Llamadas anidadas f(g(x))

### Salida del harness
```text
=== AUDITORIA SESION 26 - Llamadas, parametros y retorno ===
Caso                               esperado:              obtenido:              resultado
[ 1] PARAM x                            esperado: PARAM x      obtenido: PARAM x      OK
[ 2] PARAM y                            esperado: PARAM y      obtenido: PARAM y      OK
[ 3] CALL con dos argumentos
     esperado: _t0 = CALL f, 2
     obtenido: _t0 = CALL f, 2
     -> OK
[ 4] llamada anidada f(g(x))
     esperado: _t1 = CALL f, 1
     obtenido: _t1 = CALL f, 1
     -> OK
[ 5] CALL sin argumentos
     esperado: _t0 = CALL p, 0
     obtenido: _t0 = CALL p, 0
     -> OK
[ 6] RETURN con valor                   esperado: RETURN _t0   obtenido: RETURN _t0   OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion26.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA revisa `max` **línea por línea**, entonces si no cabe todo deja la llamada a medias, y además no revisa que la función exista:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `f(x, y)` con `max = 2` | `PARAM x`, `PARAM y` y **sin CALL** | nada, regresa 0 |
> | `funcion = NULL` | `_t0 = CALL (null), 1` | nada, regresa 0 |
>
> 1. **Llamada incompleta:** quedan dos PARAM sueltos que la siguiente llamada se "comería" como suyos. Yo reviso que quepan los PARAM **y** el CALL juntos antes de escribir.
> 2. **Función NULL:** pasar `NULL` a `%s` es comportamiento indefinido (aquí sale `(null)`). Yo regreso 0.
>
> **Complejidad:** O(1): máximo 3 líneas por llamada.

---
**Firma digital:** jordipech76-boop
