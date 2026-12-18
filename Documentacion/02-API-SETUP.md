# 02 - Configuración del entorno y Google Drive API

## 1. Entorno de desarrollo (WSL / Ubuntu)

Instalación de compilador, librerías y herramientas en Ubuntu (WSL):

    sudo apt update && sudo apt upgrade -y
    sudo apt install -y build-essential libcurl4-openssl-dev libsqlite3-dev libcjson-dev libssl-dev sqlite3 git

Verificación rápida:

    gcc --version
    sqlite3 --version

## 2. Obtención de la API Key en Google Cloud Console

1. Ingresar a Google Cloud Console y crear el proyecto api-client-googledrive.
2. Ir a APIs y servicios > Biblioteca, buscar Google Drive API y hacer clic en Habilitar.
3. Ir a APIs y servicios > Credenciales > Crear credenciales > Clave de API.
4. Editar la clave creada y, en Restricciones de API, seleccionar Restringir clave y marcar únicamente Google Drive API.

## 3. Configuración local

Copiar la plantilla y completar la clave:

    cp .env.example .env
    set -a; source .env; set +a

El archivo .env está incluido en .gitignore para evitar que la credencial se suba al repositorio.

## 4. Prueba de conectividad con curl

Con un archivo de Google Drive compartido como "Cualquier persona con el enlace" (lector), se probó la consulta pasando únicamente el ID del archivo:

    curl -s "https://www.googleapis.com/drive/v3/files/1yq_i41ZmmnsEuPQaKaFyL8RQbjkej4k3TWsOUTcRy3c?fields=id,name,mimeType,size,createdTime,modifiedTime,webViewLink,md5Checksum&key=${GDRIVE_API_KEY}"

Respuesta obtenida (200 OK):

    {
      "id": "1yq_i41ZmmnsEuPQaKaFyL8RQbjkej4k3TWsOUTcRy3c",
      "name": "Borrado",
      "mimeType": "application/vnd.google-apps.document",
      "webViewLink": "https://docs.google.com/document/d/1yq_i41ZmmnsEuPQaKaFyL8RQbjkej4k3TWsOUTcRy3c/edit?usp=drivesdk",
      "createdTime": "2026-11-04T14:31:11.128Z",
      "modifiedTime": "2026-12-18T21:25:27.148Z",
      "size": "2163"
    }
