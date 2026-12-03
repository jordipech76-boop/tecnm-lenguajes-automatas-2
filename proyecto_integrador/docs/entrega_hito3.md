# Entrega Hito 3: Lenguajito (Lenguajes y Autómatas II)

Equipo: José Manuel, Oscar Mauricio, María Jesús, Jordi Geovany y Héctor

## Qué se entrega
`--tac` genera el código de tres direcciones de un programa de Lenguajito, pliega constantes y quita código muerto. Se prueba con `make test-hito3` y con 5 programas propios en `tests/propias/`.

## Requisitos de la guía
| Requisito | Cómo se comprueba |
|---|---|
| --tac cubre expresiones, asignaciones, if/else, while y print | tests/propias/01 a 05 |
| Temporales únicos _t0, _t1... | tests/propias/03 y 04 |
| Plegado de constantes | tests/tac/01_folding.lj, propias 01, 02 y 05 |
| Eliminación de código muerto | propias 01 y 05 (desaparece _t0) |
| make test-hito3 en verde | `make test-hito3` |
| --tac de dos programas explicado en la demo | docs/guion_demo.md |
| README, esta entrega, tag v0.3-hito3 y demo | README.md, este archivo, tag de Jordi |

Resultado de `make test-hito3` al cerrar: **Hito 3: 15/15 pruebas superadas** (también `make test-hito1` 4/4 y `make test-hito2` 14/14). Las 5 pruebas propias coinciden con su `.esperado`, por ejemplo:

```bash
./lenguajito tests/propias/04_while.lj --tac | diff - tests/propias/04_while.esperado && echo OK
```

## Tabla C-R-E-O
| Integrante | IA que usó | Prompt | Qué se le corrigió |
|---|---|---|---|
| José Manuel | pendiente: lo manda José Manuel | | |
| Oscar | pendiente: lo manda Oscar | | |
| Jordi | Claude | Generar el TAC de las sentencias (`tac_gen.c`: declarar, asignar, print, bloques, if, if/else y while con shadowing `x.1`) y conectar `--tac` en `compilador.c`, siguiendo `tac.h` y las reglas del Plan del Hito 3 | La expresión de `int x = x + 1;` se traduce **antes** de declarar la `x` nueva (la de la derecha es la de afuera), y las etiquetas se piden antes de generar los cuerpos para que los ifs anidados no cambien la numeración |
| Héctor | pendiente: lo manda Héctor | | |
| María | Claude | Pedí las pruebas con TAC esperado, el Avance 3, el README, la entrega y el guion a partir del Plan del Hito 3 | El comando venía como `./compilador --tac archivo.lj`; se corrigió a `./lenguajito archivo.lj --tac` (así se llama el ejecutable y el modo va después del archivo). El Avance 3 se pasó al formato de 4 puntos de `avances.md` |
