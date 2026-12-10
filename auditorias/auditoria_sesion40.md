# Bitácora de Requerimientos y Auditoría IA — Sesión 40
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 4: Demostración Final del Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Compilador Modular Funcional Completo  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Usar los ayudantes del profe:** `evaluar` ya resuelve `a op b`; lo que me tocaba era recorrer las sentencias separadas por `;`, guardar las variables y atender el `return`.
> - **El return:** primero lo comparaba con `strncmp(p, "return", 6)` y una variable llamada `returned` la tomaba como return. Ahora reviso que después de `return` **no** siga una letra (`!es_alnum(p[6])`).
> - **Actualizar variables:** si la variable ya existe le cambio el valor; si no, la agrego. Con la tabla llena (16) no escribo fuera del arreglo.
> - **Nombres largos:** `leer_nombre` corta a 15 letras, así que dos nombres largos parecidos chocarían; si el nombre pasa de 15, rechazo el programa.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Reporte Final de Arquitectura y Pruebas |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion40.h ya existe (struct
   Variable { char nombre[16]; long valor; }) y no se puede modificar.
R: Ingeniero de compiladores experto en C e intérpretes.
E: Implementa long ejecutar_programa(const char *fuente):
   1. Sentencias separadas por ';': "x = expr" guarda el valor y "return expr"
      termina y regresa el valor.
   2. expr es un átomo (número con signo o variable) o átomo op átomo, con
      op en + - *.
   3. Variables no asignadas valen 0; máximo 16 variables.
   4. Sin return, programa vacío o NULL -> 0.
O: Solo el .c, empezando con #include "api_sesion40.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion40.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long valor_de(const char *tok, const Variable *vars, int n) {
    while (isspace((unsigned char)*tok)) tok++;
    if (isdigit((unsigned char)*tok) || *tok == '-') {
        return strtol(tok, NULL, 10);
    }
    char nombre[16];
    sscanf(tok, "%15[A-Za-z0-9_]", nombre);
    for (int i = 0; i < n; i++) {
        if (strcmp(vars[i].nombre, nombre) == 0) return vars[i].valor;
    }
    return 0;
}

static long expresion(const char *e, const Variable *vars, int n) {
    const char *op = strpbrk(e + 1, "+-*");
    if (op == NULL) return valor_de(e, vars, n);
    long a = valor_de(e, vars, n);
    long b = valor_de(op + 1, vars, n);
    switch (*op) {
        case '+': return a + b;
        case '-': return a - b;
        default:  return a * b;
    }
}

long ejecutar_programa(const char *fuente) {
    if (fuente == NULL) return 0;

    char copia[256];
    snprintf(copia, sizeof copia, "%s", fuente);
    Variable vars[16];
    int n = 0;

    for (char *s = strtok(copia, ";"); s != NULL; s = strtok(NULL, ";")) {
        while (isspace((unsigned char)*s)) s++;
        if (strncmp(s, "return", 6) == 0) {
            return expresion(s + 6, vars, n);
        }
        char *igual = strchr(s, '=');
        if (igual == NULL) continue;
        char nombre[16];
        sscanf(s, "%15[A-Za-z0-9_]", nombre);
        long v = expresion(igual + 1, vars, n);

        int i = 0;
        while (i < n && strcmp(vars[i].nombre, nombre) != 0) i++;
        if (i == n && n < 16) {
            strcpy(vars[n].nombre, nombre);
            n++;
        }
        if (i < 16) vars[i].valor = v;
    }
    return 0;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Seis programas representativos (la batería de 10 va en el proyecto)

### Salida del harness
```text
=== AUDITORIA SESION 40 - Compilador Modular Funcional Completo ===
Caso                               esperado:              obtenido:              resultado
[ 1] x = 5; return x + 3                esperado: 8            obtenido: 8            OK
[ 2] x = 2; y = x * 3; return y - 1     esperado: 5            obtenido: 5            OK
[ 3] a = 4; b = a * a; return b         esperado: 16           obtenido: 16           OK
[ 4] return 7                           esperado: 7            obtenido: 7            OK
[ 5] x = 0; return x                    esperado: 0            obtenido: 0            OK
[ 6] return z                           esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion40.md
```

* [x] Caso base y límites superados sin *Crash*.
* [ ] No existen accesos fuera de límites ni *Memory Leaks*. *(mi artesano sí; la IA se sale de su buffer con un programa largo, ver reporte)*
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6, pero la IA tiene tres fallos que el harness no prueba:
>
> | Programa | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `x = -2; return x` | **-4** | -2 |
> | `x = -2; y = x - 1; return y` | -5 | -3 |
> | `returned = 5; return returned` | 0 | 5 |
> | programa de 440 caracteres que regresa 42 | 0 y `stack-buffer-overflow` con ASan | 42 |
>
> 1. **Negativos:** la IA busca el operador con `strpbrk(e + 1, "+-*")` y toma el signo de `-2` como si fuera una resta (`-2 - 2 = -4`). Un número negativo cambia el resultado del programa.
> 2. **`returned`:** compara solo los primeros 6 caracteres, entonces cualquier variable que empiece con `return` termina el programa.
> 3. **Programas largos:** copia la fuente a un arreglo de 256 y la corta; con ASan además sale una lectura fuera del arreglo.
>
> Mi versión usa los ayudantes del profe (que leen el signo dentro del átomo), revisa que después de `return` no siga una letra y recorre la cadena original sin copiarla.
>
> **Complejidad:** O(L · V), L = largo del programa y V = variables (máximo 16) por la búsqueda lineal.

---
**Firma digital:** jordipech76-boop
