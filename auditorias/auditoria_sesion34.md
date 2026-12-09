# Bitácora de Requerimientos y Auditoría IA — Sesión 34
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Marco de Pila y Prólogo/Epílogo  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Pech Ramírez Jordi Geovany  
**Matrícula:** 24531319  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Configuración de punteros RBP y RSP  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> - **Entender el desfase:** me costó ver por qué `(8, 1)` da 8 y no 16. Al entrar a la función `%rsp` está en 8 mod 16 (por el `call`), `push %rbp` lo deja en 0 y cada callee-saved suma 8. Con 1 registro ya hay 8 de desfase, entonces basta con restar 8.
> - **Fórmula:** busco el menor `N >= locales` con `(desfase + N) % 16 == 0`.
> - **Negativos:** los dos parámetros se rechazan con -1, no solo las locales.
> - **Epílogo:** `leave` ya hace `movq %rbp, %rsp` y `popq %rbp`, por eso solo es `leave; ret`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Convención de llamada ABI System V |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
C: C11, gcc -std=c11 -Wall -Wextra -Werror, Linux x86-64 (System V ABI). api_sesion34.h
   ya existe y no se puede modificar.
R: Ingeniero de compiladores experto en C y marcos de pila x86-64.
E: Implementa marco_alineado() y epilogo() de api_sesion34.h:
   1. El prólogo ya hizo push %rbp y empujó k registros callee-saved.
   2. marco_alineado(locales, k) regresa el menor N >= locales que deje %rsp
      alineado a 16 después de subq $N, %rsp.
   3. locales o k negativos -> -1.
   4. epilogo() regresa "leave; ret".
O: Solo el .c, empezando con #include "api_sesion34.h", sin main() y sin printf.
```

---

## 3. Código Devuelto por el Modelo (Claude)
```c
#include "api_sesion34.h"

int marco_alineado(int locales, int callee_saved) {
    if (locales < 0) {
        return -1;
    }
    int empujados = 8 * callee_saved;
    int total = locales + empujados;
    total = (total + 15) & ~15;
    return total - empujados;
}

const char *epilogo(void) {
    return "leave; ret";
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Preservación de registros Callee-Saved

### Salida del harness
```text
=== AUDITORIA SESION 34 - Configuracion de punteros RBP y RSP ===
Caso                               esperado:              obtenido:              resultado
[ 1] marco_alineado(0, 0)               esperado: 0            obtenido: 0            OK
[ 2] marco_alineado(8, 0)               esperado: 16           obtenido: 16           OK
[ 3] marco_alineado(24, 0)              esperado: 32           obtenido: 32           OK
[ 4] marco_alineado(8, 1)               esperado: 8            obtenido: 8            OK
[ 5] marco_alineado(-1, 0)              esperado: -1           obtenido: -1           OK
[ 6] epilogo()                          esperado: leave; ret   obtenido: leave; ret   OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion34.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones sacaron 6/6 y la fórmula de la IA (`total = locales + 8k`, redondear a 16 y restar `8k`) sí es correcta. Pero **solo revisa `locales < 0`**:
>
> | Caso | IA | Mi artesano |
> | :--- | :--- | :--- |
> | `marco_alineado(8, -1)` | 8 | -1 |
> | `marco_alineado(0, 1)` | 8 | 8 |
> | `marco_alineado(40, 3)` | 40 | 40 |
>
> **Registros negativos:** el contrato dice que "un número negativo de locales **o de registros**" se rechaza. La IA calcula un marco con `-1` registros como si nada. Yo valido los dos y también que la suma no se pase de `INT_MAX`.
>
> **Complejidad:** O(1).

---
**Firma digital:** jordipech76-boop
