# Bitácora de Requerimientos y Auditoría IA — Sesión 29
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Dead Code Elimination  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Detección de código inalcanzable  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Qué corta el flujo:** solo el `GOTO` incondicional y el `RETURN`. Casi uso `strstr(..., "GOTO")`, pero eso también agarra `IFFALSE a GOTO L1`, que sí puede seguir. Usé `strncmp(linea, "GOTO ", 5)`.
> - **La etiqueta revive:** al ver una línea que termina en `:` se apaga la bandera de muerto.
> - **Compactar en el mismo arreglo:** llevo dos índices (lectura `k`, escritura `m`) y copio con `memcpy` solo si son distintos.
> - **Lista vacía:** con `n = 0` regreso 0 de una vez.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Análisis de flujo tras retornos y gotos |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion29.h ya existe y no
   se puede modificar.
R: Ingeniero de compiladores experto en C y análisis de flujo.
E: Implementa int eliminar_muerto(char lineas[][64], int n):
   1. Conserva todo hasta un GOTO o RETURN (incluyéndolos).
   2. Descarta lo que sigue hasta la próxima etiqueta (línea que termina en ':').
   3. Compacta en el mismo arreglo sin cambiar el orden y regresa el nuevo tamaño.
O: Solo el .c, empezando con #include "api_sesion29.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion29.h"
#include <string.h>

int eliminar_muerto(char lineas[][64], int n) {
    int escritura = 0;
    int inalcanzable = 0;

    for (int i = 0; i < n; i++) {
        size_t len = strlen(lineas[i]);
        if (len > 0 && lineas[i][len - 1] == ':') {
            inalcanzable = 0;
        }
        if (!inalcanzable) {
            if (escritura != i) {
                strcpy(lineas[escritura], lineas[i]);
            }
            escritura++;
            if (strstr(lineas[i], "GOTO") != NULL || strstr(lineas[i], "RETURN") != NULL) {
                inalcanzable = 1;
            }
        }
    }
    return escritura;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Eliminación de bloques inalcanzables

### Salida del harness
```text
=== AUDITORIA SESION 29 - Eliminacion de codigo inalcanzable ===
Caso                               esperado:              obtenido:              resultado
[ 1] tras GOTO: nuevo tamano            esperado: 4            obtenido: 4            OK
[ 2] tras GOTO: etiqueta viva           esperado: L1:          obtenido: L1:          OK
[ 3] tras RETURN: nuevo tamano          esperado: 4            obtenido: 4            OK
[ 4] tras RETURN: etiqueta viva         esperado: L5:          obtenido: L5:          OK
[ 5] sin codigo muerto                  esperado: 3            obtenido: 3            OK
[ 6] lista vacia                        esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion29.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6, pero la IA usa `strstr(linea, "GOTO")` y trata **cualquier** salto como incondicional. Probé el esqueleto de un `if`:
>
> ```text
> IFFALSE a < b GOTO L1
> _t0 = 1
> x = _t0
> L1:
> RETURN x
> ```
>
> | | IA | Mi artesano |
> | :--- | :--- | :--- |
> | tamaño | 3 | 5 |
> | quedó | `IFFALSE...`, `L1:`, `RETURN x` | todo igual |
>
> **La IA borró el cuerpo del if**, que sí se ejecuta cuando la condición es verdadera. Es el error más grave del lote porque cambia lo que hace el programa sin avisar. Yo solo marco muerto si la línea **empieza** con `GOTO ` o es `RETURN`.
>
> **Complejidad:** O(n·L): una pasada, copiando cada línea (L = 64).

---
**Firma digital:** jordipech76-boop
