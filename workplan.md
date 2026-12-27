# Workplan

**Fecha estimada de entrega:** lunes 22 de febrero de 2027.

> La columna "Duración" es fija (son las estimaciones de esfuerzo por tarea). Las columnas de fecha y el estado se van actualizando a medida que avanza el proyecto. Cada cambio queda registrado en la sección "Registro de cambios" y en el commit correspondiente.

## Cronograma

| # | Tarea | Duración | Fecha inicio | Fecha fin | Depende de | Estado |
|---|-------|----------|--------------|-----------|------------|--------|
| T0 | Contrato, Workplan y README iniciales | 2 días | 15/12/2026 | 17/12/2026 | — | Completada |
| T1 | Entorno (WSL, librerías), API Key en Cloud Console + `02-API-SETUP.md` | 1 día | 18/12/2026 | 18/12/2026 | T0 | Completada |
| T2 | Diseñar schema SQLite (`task_queue`, `assets`, `assets_history`) + `01-BDD.md` | 1 día | 22/12/2026 | 22/12/2026 | T0 | Completada |
| T4 | Cliente HTTPS con libcurl (request, API key, códigos HTTP) | 1 días | 27/12/2026 | 27/12/2026 | T1 | Completada |
| T3 | Extracción del ID desde ID suelto o URL + tests unitarios | 1 día | 04/01/2027 | 04/01/2027 | T1 | Pendiente |
| T5 | Parseo JSON con cJSON + validación contra schema fijo + poda de campos | 2 días | 05/01/2027 | 06/01/2027 | T4 | Pendiente |
| T6 | Persistencia en SQLite (`assets`): crear tablas, insertar, actualizar | 1 día | 07/01/2027 | 07/01/2027 | T2, T5 | Pendiente |
| T7 | `schema_hash` (SHA-256) + historial (`assets_history`) en transacción | 2 días | 08/01/2027 | 11/01/2027 | T6 | Pendiente |
| T8 | CLI: `fetch`, `list`, `--db`, `--help` + códigos de salida | 1 día | 12/01/2027 | 12/01/2027 | T3, T7 | Pendiente |
| T9 | Cola de tareas: `queue add`, `queue list`, `run`, toma exclusiva y estados | 2 días | 13/01/2027 | 14/01/2027 | T8 | Pendiente |
| T10 | `run --watch` + manejo de errores HTTP y de cambios de schema | 1 día | 15/01/2027 | 15/01/2027 | T9 | Pendiente |
| T11 | Testing end-to-end + evidencia (`04-Evidencias.md`) | 3 días | 18/01/2027 | 20/01/2027 | T10 | Pendiente |
| T12 | README final + `03-Implementacion.md` | 2 días | 21/01/2027 | 22/01/2027 | T10 | Pendiente |
| T13 | Buffer / contingencia | 2 días | 18/02/2027 | 19/02/2027 | T11, T12 | Pendiente |
| T14 | Entrega final del proyecto | — | 22/02/2027 | 22/02/2027 | T13 | Pendiente |

**Duración total del camino crítico:** 15 días de esfuerzo (T1→T4→T5→T6→T7→T8→T9→T10→T11). Sumando T2, T3 y T12 (secuenciales por ser una sola persona), la ocupación efectiva es de 20 días hábiles, más 2 días de buffer (sin contar el 24/12 ni el 31/12).

## Hitos

| Hito | Contenido | Tareas | Fecha esperada |
|------|-----------|--------|----------------|
| 1 | Entorno listo y primera consulta real a la API | T1, T2 y T4 | 28/12/2026 |
| 2 | Validación del schema y persistencia con historial | T3, T5 a T7 | 11/01/2027 |
| 3 | Aplicación completa: CLI y cola de tareas | T8 a T10 | 15/01/2027 |
| 4 | Pruebas, evidencias y documentación final | T11 y T12 | 22/01/2027 |
| Entrega | Entrega final del proyecto | T14 | 22/02/2027 |

## Riesgos

- **Testing al final:** la validación (T11) queda al final de la cadena. Para evitar grandes correcciones, cada bloque se prueba apenas se termina (extrae el ID, llega la respuesta, valida el schema, guarda en la base) y no al final del cronograma.
- **Toma exclusiva de tareas (T9):** es la parte menos conocida del proyecto. Se prueba con dos procesos `run` simultáneos sobre una misma tarea, para verificar que solo uno la procese (idealmente con `UPDATE ... RETURNING` en SQLite >= 3.35 o transacción `BEGIN IMMEDIATE`).
- **Feriados y otras materias:** el plan no usa los feriados, los fines de semana ni el 24/12 o 31/12. Si algún tramo se atrasa, se recupera con el buffer (T13) o con esos días.

## Diagrama PERT

```mermaid
graph LR
    T0["T0: Contrato, Workplan y README iniciales (2d, hecho)"] --> T1
    T0 --> T2
    T1["T1: Entorno + API Key + 02-API-SETUP (1d)"] --> T3["T3: Extracción del ID (1d)"]
    T1 --> T4["T4: Cliente HTTPS libcurl (2d)"]
    T2["T2: Schema SQLite + 01-BDD (1d)"] --> T6
    T4 --> T5["T5: JSON + validación + poda (2d)"]
    T5 --> T6["T6: Persistencia SQLite (1d)"]
    T6 --> T7["T7: schema_hash + historial (2d)"]
    T3 --> T8["T8: CLI y códigos de salida (1d)"]
    T7 --> T8
    T8 --> T9["T9: Cola de tareas (2d)"]
    T9 --> T10["T10: run --watch + manejo de errores (1d)"]
    T10 --> T11["T11: Testing + 04-Evidencias (3d)"]
    T10 --> T12["T12: README final + 03-Implementacion (2d)"]
    T11 -.-> T12
    T11 --> T13["T13: Buffer (2d)"]
    T12 --> T13
    T13 --> T14["T14: Entrega 22/02"]

```
