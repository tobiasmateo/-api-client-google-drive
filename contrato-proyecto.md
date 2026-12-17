# Contrato del Proyecto: api-client-googledrive

## 1. Partes

- **Solicitante:** Alejandro Rodríguez
- **Responsable del desarrollo:** Tobias Mateo

Ambas partes acuerdan el alcance y las obligaciones descritos a continuación para el desarrollo del proyecto.

## 2. Objeto del contrato

El responsable se compromete a desarrollar, en lenguaje C, un worker de línea de comandos que consulte la API de Google Drive y guarde los metadatos de los archivos en una base de datos SQLite.

El worker recibe sus tareas de dos formas, ambas con los mismos comandos:

- **Por CLI:** el usuario escribe los comandos directamente, con una sintaxis similar a la de Docker.
- **Por base de datos:** los comandos se cargan en una cola de tareas dentro de la base, y el worker revisa si hay tareas pendientes para él y las ejecuta solo.

## 3. Alcance funcional

El proyecto incluye:

1. Consultar los metadatos de un archivo público de Drive, a partir de su ID o de su URL.
2. Guardar la respuesta en SQLite, conservando el historial cuando los datos de un archivo cambian.
3. Validar la respuesta contra un schema mínimo definido en la documentación. Si Google cambia el formato o falta un dato esencial, el worker termina de forma controlada, informa el error y no guarda datos inconsistentes.
4. Comandos CLI para consultar un archivo, listar lo guardado, agregar tareas a la cola, ver su estado y procesarlas (una vez o de forma continua).
5. Procesamiento de la cola: el worker toma solo las tareas pendientes destinadas a él, una por vez, sin que dos ejecuciones simultáneas repitan una misma tarea.
6. Cierre de cada tarea con un estado final y, si falló, con el motivo.

## 4. Entregables

- Código fuente del worker, con instrucciones de compilación y uso.
- `README.md`, `contrato.md` y `workplan.md`.
- Modelo de datos mínimo: `task_queue`, `assets` y `assets_history`.
- Documentación complementaria: base de datos, configuración de la API, implementación y evidencias.

## 5. Criterios de aceptación

El contrato se da por cumplido cuando:

1. Por CLI, el worker procesa un archivo público y guarda sus metadatos.
2. Una tarea cargada en la cola es tomada, procesada y cerrada con estado final.
3. Si el archivo no existe o no es público, la tarea queda como fallida, con su motivo, y no se guarda nada.
4. Un cambio en los metadatos deja registro en el historial, y una consulta repetida sin cambios no duplica datos.
5. Ante una respuesta con formato inesperado, el worker termina de forma controlada.
6. Hay evidencias documentadas del funcionamiento.

## 6. Exclusiones

No se incluye:

- Descargar ni leer el contenido de los archivos.
- Crear, modificar ni borrar archivos en Drive.
- Acceder a archivos privados.
- Listar carpetas ni sincronizarlas.
- Interfaz gráfica.
- Despliegue productivo ni soporte posterior al período académico.
