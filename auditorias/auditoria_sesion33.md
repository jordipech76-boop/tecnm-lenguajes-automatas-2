# Bitácora de Requerimientos y Auditoría IA — Sesión 33
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Derramamiento a Memoria (Spilling)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Manejo de pila ante agotamiento de registros  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Ranuras:** al principio regresaba `vivas - registros` directo y con `(3, 8)` me daba -5. Lo correcto es 0 cuando sí caben.
> - **El empate:** con `{2,2,2}` me salía 2 porque usaba `>=`; con `>` estricto se queda el primero (índice 0), que es lo que pide el contrato.
> - **NULL:** reviso `proximos == NULL || n <= 0` antes de leer `proximos[0]`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Instrucciones push/pop hacia stack frame |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux. api_sesion33.h ya existe y no
   se puede modificar.
R: Ingeniero de compiladores experto en C y derramamiento de registros.
E: Implementa ranuras_derrame() y victima_desalojo() de api_sesion33.h:
   1. ranuras_derrame(vivas, registros): cuántos valores no caben; 0 si caben.
   2. victima_desalojo(proximos, n): índice del valor cuyo próximo uso es el más
      lejano; si hay empate, el índice menor.
   3. Arreglo vacío o NULL -> -1.
O: Solo el .c, empezando con #include "api_sesion33.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion33.h"

int ranuras_derrame(int vivas, int registros) {
    int faltan = vivas - registros;
    return faltan > 0 ? faltan : 0;
}

int victima_desalojo(const int *proximos, int n) {
    if (n <= 0) {
        return -1;
    }
    int mejor = 0;
    for (int i = 1; i < n; i++) {
        if (proximos[i] > proximos[mejor]) {
            mejor = i;
        }
    }
    return mejor;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Estrés con más de 10 variables activas

### Salida del harness
```text
=== AUDITORIA SESION 33 - Manejo de pila ante agotamiento de registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] ranuras_derrame(12, 8)             esperado: 4            obtenido: 4            OK
[ 2] ranuras_derrame(10, 8)             esperado: 2            obtenido: 2            OK
[ 3] ranuras_derrame(3, 8)              esperado: 0            obtenido: 0            OK
[ 4] victima_desalojo({1,9,4}, 3)       esperado: 1            obtenido: 1            OK
[ 5] victima_desalojo({2,2,2}, 3)       esperado: 0            obtenido: 0            OK
[ 6] victima_desalojo(NULL, 0)          esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion33.md
```

* [ ] Caso base y límites superados sin *Crash*. *(mi artesano sí; la IA truena con `NULL` y `n > 0`, ver reporte)*
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA solo revisa `n <= 0`, no el puntero, y tampoco valida los números negativos:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `victima_desalojo(NULL, 3)` | **Segmentation fault** | -1 |
> | `ranuras_derrame(3, -2)` | 5 | 0 |
>
> 1. **NULL con n > 0:** el harness solo prueba `(NULL, 0)`, que la IA pasa de suerte por el `n <= 0`. Con `n = 3` lee `proximos[0]` y truena.
> 2. **Registros negativos:** no tiene sentido y la IA reserva 5 ranuras. Yo regreso 0.
>
> **Complejidad:** O(1) para las ranuras; O(n) para la víctima (una pasada).

---
**Firma digital:** jordipech76-boop
