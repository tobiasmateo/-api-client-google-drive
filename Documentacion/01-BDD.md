# 01 - Diseño de Base de Datos (SQLite)

## Motor y configuración
- Motor: SQLite 3 (verificado con versión 3.46.1 en WSL/Ubuntu).
- `PRAGMA foreign_keys = ON;` para integridad referencial.
- `PRAGMA journal_mode = WAL;` para permitir lecturas concurrentes mientras el worker escribe.

## Tablas

### 1. task_queue
Cola de trabajo para procesar identificadores públicos de Google Drive.
- `id`: clave primaria autoincremental.
- `file_id`: ID del archivo en Google Drive.
- `status`: estado de la tarea (`pending`, `processing`, `done`, `error`).
- `attempts` / `max_attempts`: control de reintentos (por defecto 3).
- `last_error`: último mensaje de error registrado.
- `created_at` / `updated_at`: timestamps UTC en formato ISO de SQLite.

### 2. assets
Almacena metadatos de los archivos consultados (sin descargar su contenido) con soporte de versionado.
- `file_id`: ID del archivo en Google Drive.
- `name`, `mime_type`, `size_bytes`, `web_view_link`, `md5_checksum`, `created_time`, `modified_time`: metadatos devueltos por Drive API v3 (`md5_checksum` puede ser NULL para Google Docs/Sheets/Slides).
- `schema_hash`: hash SHA-256 (OpenSSL) calculado sobre los metadatos canónicos para detectar cambios.
- `version`: número de versión secuencial por `file_id`.
- `is_current`: `1` para la versión vigente, `0` para históricas.
- `fetched_at`: fecha/hora de la captura.

## Índices y restricciones
- `idx_task_queue_status`: acelera la toma de tareas `pending`.
- `idx_assets_file_hash` (UNIQUE sobre `file_id, schema_hash`): evita duplicar una versión idéntica del mismo archivo.
- `idx_assets_current`: acelera la consulta de la versión activa de cada archivo.
