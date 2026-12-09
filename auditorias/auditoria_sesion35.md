# Bitácora de Requerimientos y Auditoría IA — Sesión 35
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Paso de Argumentos por Registro  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Mapeo a registros RDI, RSI, RDX, RCX, R8, R9  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Dos contadores:** al principio creía que el índice era la posición global del argumento, pero `(3, 'f')` es `%xmm3`: enteros y flotantes llevan cada uno su propio contador.
> - **double:** el contrato dice que `float` y `double` van en `%xmm`, así que acepto `'f'` y `'d'` (y `'p'` para punteros, como entero).
> - **en_pila:** enteros = total - flotantes; lo que pase de 6 enteros más lo que pase de 8 flotantes va a la pila.
> - **Datos inválidos:** si hay más flotantes que el total, regreso -1.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Alineación de pila a 16 bytes |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux x86-64 (System V ABI). api_sesion35.h
   ya existe y no se puede modificar.
R: Ingeniero de compiladores experto en C y convenciones de llamada.
E: Implementa registro_argumento() y en_pila() de api_sesion35.h:
   1. Enteros/punteros ('e'): %rdi, %rsi, %rdx, %rcx, %r8, %r9; del 7.º en adelante
      "pila".
   2. Flotantes ('f'): %xmm0 a %xmm7, con contador independiente; del 9.º en
      adelante "pila".
   3. en_pila(total, flotantes): cuántos argumentos de la firma van a la pila.
O: Solo el .c, empezando con #include "api_sesion35.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion35.h"

static const char *REG_ENTEROS[6] = { "%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9" };
static const char *REG_FLOTANTES[8] = { "%xmm0", "%xmm1", "%xmm2", "%xmm3",
                                        "%xmm4", "%xmm5", "%xmm6", "%xmm7" };

const char *registro_argumento(int indice, char tipo) {
    if (tipo == 'f') {
        return indice < 8 ? REG_FLOTANTES[indice] : "pila";
    }
    return indice < 6 ? REG_ENTEROS[indice] : "pila";
}

int en_pila(int total, int flotantes) {
    int enteros = total - flotantes;
    int pila = 0;
    if (enteros > 6) pila += enteros - 6;
    if (flotantes > 8) pila += flotantes - 8;
    return pila;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Funciones con múltiples parámetros

### Salida del harness
```text
=== AUDITORIA SESION 35 - Mapeo a registros RDI, RSI, RDX, RCX, R8, R9 ===
Caso                               esperado:              obtenido:              resultado
[ 1] registro_argumento(0, 'e')         esperado: %rdi         obtenido: %rdi         OK
[ 2] registro_argumento(5, 'e')         esperado: %r9          obtenido: %r9          OK
[ 3] registro_argumento(3, 'f')         esperado: %xmm3        obtenido: %xmm3        OK
[ 4] registro_argumento(6, 'e')         esperado: pila         obtenido: pila         OK
[ 5] en_pila(8, 0)                      esperado: 2            obtenido: 2            OK
[ 6] en_pila(7, 3)                      esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion35.md
```

* [x] Caso base y límites superados sin *Crash*.
* [ ] No existen accesos fuera de límites ni *Memory Leaks*. *(mi artesano sí; la IA lee fuera del arreglo con índice negativo, ver reporte)*
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA trata **cualquier tipo que no sea `'f'` como entero** y no valida nada:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `registro_argumento(2, 'd')` (double) | `%rdx` | `%xmm2` |
> | `registro_argumento(0, 'x')` | `%rdi` | `invalido` |
> | `registro_argumento(-1, 'e')` | lee `REG_ENTEROS[-1]` (basura) | `invalido` |
> | `en_pila(3, 5)` | 0 | -1 |
>
> 1. **double:** el contrato dice que `double` también va en `%xmm`. La IA lo mandaría en un registro de enteros, y la función llamada leería basura.
> 2. **Índice negativo:** lectura fuera del arreglo, igual que en la sesión 32.
> 3. **5 flotantes de 3 en total** no tiene sentido; la IA regresa 0 como si fuera válido.
>
> **Complejidad:** O(1).

---
**Firma digital:** jordipech76-boop
