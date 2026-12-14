# api-client-googledrive


Worker de línea de comandos escrito en C para consumir la API de Google Drive y guardar metadatos de archivos en una base de datos SQLite.

---

# Objetivo

El objetivo de este proyecto es construir una aplicación worker capaz de:

- consumir una API externa,
- procesar respuestas en formato JSON,
- almacenar metadatos de forma persistente en una base de datos SQL.

El proveedor asignado para esta implementación es Google Drive.

El proyecto busca emular un sistema ligero de persistencia tipo "second brain" (segundo cerebro), capaz de agregar fuentes de datos externas y heterogéneas bajo un modelo de almacenamiento común. El recurso externo se guarda de forma polimórfica (JSON en una columna `TEXT`) bajo un esquema fijo de tablas, y se versionan los cambios que sufre a lo largo del tiempo.

El worker recibe sus tareas de dos formas, ambas con los mismos comandos: por línea de comandos (sintaxis tipo Docker) o desde una cola de tareas en la base de datos, que revisa y ejecuta de forma automática. El alcance y las obligaciones están en [`contrato.md`](contrato.md) y la planificación en [`workplan.md`](workplan.md).

---

# Dependencias y Requisitos Previos

### Dependencias

Además de la biblioteca estándar de C (glibc), el proyecto usa:

| Librería | Uso |
| -------- | --- |
| `libcurl` | Cliente HTTPS |
| `cJSON` | Parseo y armado de JSON |
| `libsqlite3` | Base de datos SQLite |
| `libcrypto` (OpenSSL) | SHA-256 para el `schema_hash` |

### Requisitos previos

- Linux (probado en WSL con Ubuntu), `gcc` con soporte GNU11 y `make`.
- Salida a internet por el puerto 443.
- Un proyecto de Google Cloud con la **Google Drive API** habilitada y una **API key** (ver [Autenticación y seguridad](#autenticación-y-seguridad)).
- Un archivo de Drive compartido como "cualquier persona con el enlace" para probar.
- Opcional: la CLI `sqlite3` para inspeccionar la base.

Instalación de dependencias en Ubuntu/Debian:

```
sudo apt install build-essential libcurl4-openssl-dev libsqlite3-dev libcjson-dev libssl-dev
```

El `Makefile` enlaza con `-lcurl -lsqlite3 -lcjson -lcrypto`.

---

# Compilación y Uso

### Compilar

```
make
```

Otros objetivos del `Makefile`:

```
make test        # tests locales, sin internet
make test-red    # pruebas contra la API real (necesita internet y la API key)
make clean       # borra los archivos generados
```

### Configurar la API key

```
cp .env.example .env
# editar .env y completar GDRIVE_API_KEY
set -a; source .env; set +a
```

La clave nunca se escribe en el código ni se sube al repositorio (`.env` está en `.gitignore`).

### Comandos

La base de datos se crea sola, en `db/gdrive_worker.db`, la primera vez que se ejecuta cualquier comando.

| Comando | Función |
| ------- | ------- |
| `./worker fetch <id o url>` | Consulta un archivo y guarda sus metadatos |
| `./worker list` | Lista los archivos guardados |
| `./worker queue add fetch <id o url>` | Agrega una tarea a la cola |
| `./worker queue list` | Lista las tareas y su estado |
| `./worker run` | Procesa las tareas pendientes y termina |
| `./worker run --watch` | Revisa la cola cada pocos segundos y procesa las tareas nuevas |
| `./worker --db <ruta> ...` | Usa otra base de datos (por defecto, `db/gdrive_worker.db`) |
| `./worker --help` | Muestra la ayuda |

Ejemplo:

```
./worker fetch https://docs.google.com/document/d/ID_DEL_ARCHIVO/edit
./worker queue add fetch ID_DEL_ARCHIVO
./worker run
./worker queue list
```

### Códigos de salida

| Código | Significado |
| ------ | ----------- |
| 0 | Operación exitosa |
| 1 | Uso incorrecto: ID o URL inválidos, o falta `GDRIVE_API_KEY` |
| 2 | Error de red o de conexión HTTPS |
| 3 | La API respondió con error (400, 401, 403, 404, 429, 5xx) |
| 4 | Datos inválidos: la respuesta no es JSON o no cumple el schema fijo |
| 5 | Error de base de datos |

En cualquier error no se guarda nada. En modo cola (`run`), el fallo de una tarea no corta el programa: la tarea queda como `FAILED` con su motivo, y el worker sigue con la siguiente.

---

# Contrato de la API

### Proveedor

API de Google Drive (v3).

### Endpoint

```
https://www.googleapis.com/drive/v3/files/{fileId}?fields=id,name,mimeType,size,createdTime,modifiedTime,webViewLink,md5Checksum&key={API_KEY}
```

Donde `{fileId}` es el identificador del archivo. Si la entrada es una URL como `https://drive.google.com/file/d/{fileId}/view` o `https://docs.google.com/document/d/{fileId}/edit`, el ID es el segmento que sigue a `/d/`. El ID debe contener solo letras, números, `-` y `_`.

### Respuesta Esperada de la API

La API devuelve los metadatos del archivo como un objeto JSON. El parámetro `fields` define qué campos se incluyen.

Ejemplo de respuesta:

```
{
  "id": "10sPcOoL-uCYmFVOKJssAtfF0tqEgwjAcyhWo7BG-8Y0",
  "name": "Comandos CPT",
  "mimeType": "application/vnd.google-apps.document",
  "webViewLink": "https://docs.google.com/document/d/10sPcOoL-uCYmFVOKJssAtfF0tqEgwjAcyhWo7BG-8Y0/edit?usp=drivesdk",
  "createdTime": "2025-12-13T20:40:30.398Z",
  "modifiedTime": "2026-10-30T19:06:42.778Z",
  "size": "252660"
}
```

### Schema fijo

Aunque `meta_payload` es polimórfico, solo se acepta guardar una respuesta que cumpla este schema:

| Campo | Tipo | Condición | Nota |
| ----- | ---- | --------- | ---- |
| `id` | string | Obligatorio | Identificador del archivo |
| `name` | string | Obligatorio | Se guarda como `title` |
| `mimeType` | string | Obligatorio | |
| `webViewLink` | string | Obligatorio | Se guarda como `asset_uri` |
| `createdTime` | string | Opcional | Fecha RFC 3339 |
| `modifiedTime` | string | Opcional | Fecha RFC 3339 |
| `size` | string numérico | Opcional | No existe en todos los archivos |
| `md5Checksum` | string | Opcional | No existe en los archivos nativos de Google |

### Cambios de formato y errores

| Situación | Comportamiento |
| --------- | -------------- |
| Falta un campo obligatorio, o un campo conocido llega con otro tipo | Se informa el campo y no se guarda nada (código 4) |
| Falta un campo opcional, o su tipo es inesperado | Advertencia; se ignora ese campo y se guarda el resto |
| Aparecen campos que no están en el schema | Se podan: solo se guardan los campos del schema, y se informa por consola |
| La respuesta no es JSON válido | Se informa y no se guarda nada (código 4) |
| HTTP 400, 401, 403, 404, 429 o 5xx | Se informa el código y el mensaje de la API, y no se guarda nada (código 3) |
| Un campo opcional aparece o desaparece | No es un error: cambia el `schema_hash` y se registra como cambio de estructura |

### Autenticación y seguridad

- **Mecanismo:** API key de Google Cloud, enviada en el parámetro `key`. Solo da acceso a archivos compartidos públicamente; con una API key no hay identidad de usuario, así que un archivo privado responde con error aunque la clave sea válida.
- **Almacenamiento:** se lee de la variable de entorno `GDRIVE_API_KEY`. No va en el código ni en el repositorio.
- **Conexión:** siempre por HTTPS, con la verificación de certificado habilitada en `libcurl`.
- **Registros:** como la clave viaja en la URL, el worker no imprime la URL completa de la solicitud.
- **Contenido:** no se descarga el contenido de los archivos, solo los metadatos.
- **Solo lectura:** una API key no permite modificar archivos. Escribir en Drive requeriría OAuth 2.0 o una cuenta de servicio, fuera del alcance de este proyecto.

**Cómo obtener la API key:**

1. Crear un proyecto en [Google Cloud Console](https://console.cloud.google.com).
2. Habilitar la **Google Drive API** (APIs y servicios > Biblioteca).
3. Crear la clave (APIs y servicios > Credenciales > Crear credenciales > Clave de API).
4. Restringirla a la Google Drive API (Restricciones de API > Restringir clave), así no sirve para otros servicios si alguien la consigue.
5. Opcional: restringirla por IP. Es más seguro, pero si el proveedor de internet cambia la IP, la clave falla con un 403 hasta actualizar la restricción.
6. Guardarla en `GDRIVE_API_KEY`.

La guía completa está en [`Documentacion/02-API-SETUP.md`](Documentacion/02-API-SETUP.md).

---

# Modelo de Persistencia

El esquema se encuentra en `db/schema.sql`:

```sql
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS task_queue (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    worker TEXT NOT NULL,
    command TEXT NOT NULL,
    params TEXT,
    status TEXT NOT NULL DEFAULT 'PENDING'
        CHECK (status IN ('PENDING', 'PROCESSING', 'COMPLETED', 'FAILED')),
    error_message TEXT,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    started_at DATETIME,
    finished_at DATETIME
);

CREATE INDEX IF NOT EXISTS idx_task_queue_worker_status
ON task_queue(worker, status);

CREATE TABLE IF NOT EXISTS assets (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    asset_uri TEXT UNIQUE NOT NULL,
    title TEXT,
    entity TEXT NOT NULL CHECK (entity = 'file'),
    provider TEXT NOT NULL CHECK (provider = 'googledrive'),
    meta_payload TEXT NOT NULL CHECK (json_valid(meta_payload)),
    schema_hash TEXT NOT NULL CHECK (length(schema_hash) = 64),
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS assets_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    asset_id INTEGER NOT NULL,
    history_payload TEXT NOT NULL CHECK (json_valid(history_payload)),
    schema_hash TEXT NOT NULL CHECK (length(schema_hash) = 64),
    changed_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (asset_id) REFERENCES assets (id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_assets_history_asset_id
ON assets_history(asset_id);
```

Decisiones de diseño del esquema:

- `PRAGMA foreign_keys = ON;`: SQLite no valida las foreign keys por defecto, así que el programa también lo activa en cada conexión.
- `CHECK (json_valid(...))`: la base rechaza un JSON corrupto en lugar de descubrirlo al leerlo.
- `CHECK (entity = ...)` y `CHECK (provider = ...)`: ambos son constantes en este proyecto, y el esquema lo deja documentado.
- Índice sobre `assets_history(asset_id)`: SQLite no indexa solo las columnas de foreign key, y sin índice buscar el historial de un asset recorre toda la tabla.
- Índice sobre `task_queue(worker, status)`: acelera la búsqueda de tareas pendientes de este worker.

### Cola de tareas

| Campo | Descripción |
| ----- | ----------- |
| **worker** | Worker destinatario de la tarea. Este worker solo toma las tareas con `googledrive` |
| **command** | Comando a ejecutar (`fetch`) |
| **params** | Parámetros del comando (ID o URL del archivo) |
| **status** | `PENDING`, `PROCESSING`, `COMPLETED` o `FAILED` |
| **error_message** | Motivo del fallo, si la tarea terminó como `FAILED` |

Las tareas pueden cargarse con `queue add` o insertándolas directamente en la tabla.

### Assets

| Campo | Descripción |
| ----- | ----------- |
| **asset_uri** | URL canónica única del archivo (`webViewLink`) |
| **title** | Nombre del archivo (`name`) |
| **entity** | Tipo de entidad lógica (`file`) |
| **provider** | Proveedor de datos (`googledrive`) |
| **meta_payload** | JSON validado de la respuesta, solo con los campos del schema |
| **schema_hash** | SHA-256 de la estructura del payload (ver más abajo) |

### Versionado y schema_hash

- `assets.meta_payload` guarda siempre el JSON vigente, ya validado y podado.
- `assets.schema_hash` es el SHA-256 de la **estructura** del payload: la lista ordenada de campos con su tipo JSON, sin valores (por ejemplo `id:string`, `name:string`, `size:string`).
- En cada consulta se compara el payload nuevo con el guardado:
  - **Igual:** no se escribe nada.
  - **Distinto:** el estado anterior se copia a `assets_history` (con su hash) y luego se actualiza `assets`, todo en una transacción.
- Si además el hash cambió, hubo un **cambio de estructura** (un campo opcional apareció o desapareció), y se informa por consola.

Esto permite:

- Un seguimiento básico de cambios.
- La preservación del historial de metadatos.
- La auditoría de la evolución de los datos de la API a lo largo del tiempo.

> **Nota:** La fuente externa original nunca se modifica.

---

# Flujo de la Aplicación

Los dos modos comparten la misma lógica de procesamiento.

**Modo CLI (`fetch`):**

1. Recibir el ID o la URL.
2. Extraer y validar el ID, y leer `GDRIVE_API_KEY`.
3. Solicitar los metadatos a la API por HTTPS con `libcurl`.
4. Si el HTTP no es 200, informar el error y terminar sin guardar.
5. Parsear el JSON con `cJSON` y validarlo contra el schema fijo, podando los campos desconocidos.
6. Calcular el `schema_hash` del payload validado.
7. Guardar en SQLite, todo en una transacción: insertar el asset si es nuevo; si ya existía y el payload cambió, copiar el estado anterior a `assets_history` y luego actualizarlo.

**Modo cola (`run`):**

1. Tomar una tarea `PENDING` con `worker = 'googledrive'` y pasarla a `PROCESSING` en una única transacción (`BEGIN IMMEDIATE`), para que dos ejecuciones simultáneas no tomen la misma.
2. Ejecutar el comando con los pasos del modo CLI.
3. Cerrar la tarea como `COMPLETED`, o como `FAILED` con el motivo en `error_message`.
4. Repetir hasta que no queden tareas pendientes. Con `--watch`, esperar unos segundos y volver a revisar.

---

# Tests

Sin frameworks externos: un macro propio `CHECK` (`tests/check.h`) imprime `ok - ...` o `FALLA - ...`, y el programa termina con error si algo falla.

| Nivel | Qué cubre |
| ----- | --------- |
| **Unitarios** (`make test`) | Extracción del ID (ID suelto, URLs de Drive y Docs, entradas inválidas). Validación del schema (campos obligatorios, opcionales y desconocidos) con respuestas JSON de `tests/fixtures/`. `schema_hash` estable: mismo hash si solo cambian los valores, hash distinto si un campo opcional aparece o desaparece. |
| **Integración** (`make test`) | Sobre una base SQLite temporal: inserción de un asset, actualización con historial y `ROLLBACK`, consulta repetida sin cambios (no duplica), restricciones `CHECK` y `ON DELETE CASCADE`, y toma exclusiva de tareas (una segunda toma de la misma tarea no devuelve nada). |
| **Con red real** (`make test-red`) | Consulta a la API con un archivo público, un archivo inexistente y un archivo no público. |
| **Manual** | Ejecución del worker con la API real. Las salidas se guardan como evidencia. |

Las salidas reales de las pruebas están en [`Documentacion/04-Evidencias.md`](Documentacion/04-Evidencias.md).

---

# Estructura del Proyecto

```
api-client-googledrive/
├── README.md
├── contrato.md
├── workplan.md
├── Makefile
├── .env.example
├── .gitignore
├── db/
│   └── schema.sql
├── src/
│   ├── main.c
│   ├── cli.c / cli.h
│   ├── drive.c / drive.h
│   ├── schema.c / schema.h
│   ├── db.c / db.h
│   └── queue.c / queue.h
├── tests/
│   ├── check.h
│   ├── test_extraer_id.c
│   ├── test_schema.c
│   ├── test_db.c
│   ├── test_api_real.c
│   └── fixtures/
└── Documentacion/
    ├── 01-BDD.md
    ├── 02-API-SETUP.md
    ├── 03-Implementacion.md
    └── 04-Evidencias.md
```

---

# Documentación a Generar

| Documento | Contenido |
| --------- | --------- |
| [`contrato.md`](contrato.md) | Partes, alcance y obligaciones |
| [`workplan.md`](workplan.md) | Qué se implementa, cuándo y en qué tiempos, con diagrama PERT |
| [`Documentacion/01-BDD.md`](Documentacion/01-BDD.md) | Análisis de la base de datos |
| [`Documentacion/02-API-SETUP.md`](Documentacion/02-API-SETUP.md) | Configuración de la API key |
| [`Documentacion/03-Implementacion.md`](Documentacion/03-Implementacion.md) | Arquitectura y decisiones de diseño |
| [`Documentacion/04-Evidencias.md`](Documentacion/04-Evidencias.md) | Tests, salidas y capturas |

De forma opcional, las decisiones de arquitectura se registran como ADR (Architecture Decision Record), uno por decisión.

---

# Estado Actual

Estado actual del repositorio:

- Repositorio inicializado.
- Contrato y workplan en elaboración.
- Esquema de la base de datos definido.
- Arquitectura planificada.

*La implementación todavía no comenzó.*

---

# Notas

Este proyecto está destinado a fines educativos para la materia Redes de las Computadoras II. El worker solo consume metadatos de archivos públicos y no modifica el contenido de Google Drive.
