# Bitácora de Requerimientos y Auditoría IA — Sesión 37
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Integración de Pipeline del Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Conexión de Frontend, TAC y Backend  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Medir antes de escribir:** el contrato dice que si no cabe "no se escribe nada". Si hago `snprintf(salida, cap, ...)` directo ya escribió la mitad. Primero mido con `snprintf(NULL, 0, ...)` y solo si cabe escribo.
> - **Los `%` del ensamblador:** en el formato de `printf` cada `%rbp` tiene que ir como `%%rbp`; la primera vez me salía basura.
> - **Lo probé de verdad:** guardé la salida en `prog.s`, la compilé con `gcc prog.s -o prog` y `./prog; echo $?` dio **7**. El `ld` daba un warning de `missing .note.GNU-stack`; agregué `.section .note.GNU-stack,"",@progbits` al final y se quitó.
> - **Nombre del símbolo:** valido que sea un identificador (letra o `_` y luego letras/dígitos).

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Flujo modular completo sin fisuras |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux x86-64, ensamblador GNU (AT&T).
   api_sesion37.h ya existe y no se puede modificar.
R: Ingeniero de compiladores experto en C y generación de ensamblador x86-64.
E: Implementa emitir_funcion(nombre, retorno, salida, cap) de api_sesion37.h:
   1. Escribe, cada una en su línea: .text, .globl <nombre>, <nombre>:,
      pushq %rbp, movq %rsp, %rbp, movq $<retorno>, %rax, leave, ret.
   2. Regresa 0 si todo cupo.
   3. Si algún puntero es NULL o no cabe en cap, regresa -1 y no escribe nada.
O: Solo el .c, empezando con #include "api_sesion37.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion37.h"
#include <stdio.h>

int emitir_funcion(const char *nombre, int retorno, char *salida, int cap) {
    if (nombre == NULL || salida == NULL) {
        return -1;
    }
    int n = snprintf(salida, cap,
                     ".text\n"
                     ".globl %s\n"
                     "%s:\n"
                     "\tpushq %%rbp\n"
                     "\tmovq %%rsp, %%rbp\n"
                     "\tmovq $%d, %%rax\n"
                     "\tleave\n"
                     "\tret\n",
                     nombre, nombre, retorno);
    if (n < 0 || n >= cap) {
        return -1;
    }
    return 0;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Compilación de código fuente a ASM

### Salida del harness
```text
=== AUDITORIA SESION 37 - Conexion de Frontend, TAC y Backend ===
Caso                               esperado:              obtenido:              resultado
[ 1] emitir_funcion("main", 7)          esperado: 0            obtenido: 0            OK
[ 2] salida .globl main                 esperado: 1            obtenido: 1            OK
[ 3] salida pushq %rbp                  esperado: 1            obtenido: 1            OK
[ 4] salida movq $7, %rax               esperado: 1            obtenido: 1            OK
[ 5] emitir_funcion(NULL)               esperado: -1           obtenido: -1           OK
[ 6] buffer de 16 bytes                 esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion37.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6. La IA escribe directo con `snprintf(salida, cap, ...)` y **después** revisa si cupo:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | buffer de 16 bytes | regresa -1 pero el buffer quedó con `".text\n.globl ma"` | regresa -1 y el buffer **intacto** |
> | nombre `"f\nmovq $60, %rax"` | regresa 0 y mete esa línea al ensamblador | -1 |
>
> 1. **Escritura a medias:** el harness solo revisa el -1, pero el contrato dice "no se escribe nada". Si alguien usa el buffer después, tendría un `.s` cortado.
> 2. **Inyección:** un nombre con salto de línea mete instrucciones extra al archivo `.s`. Yo solo acepto identificadores válidos.
> 3. Mi salida sí ensambla y corre: `gcc prog.s -o prog && ./prog; echo $?` → `7`.
>
> **Complejidad:** O(L), L = largo del texto emitido.

---
**Firma digital:** jordipech76-boop
