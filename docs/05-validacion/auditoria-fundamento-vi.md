# Auditoría estática del Fundamento VI — Seguridad y resiliencia

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Autoridad:** makeAutomatic  
**Alcance:** API Python, interfaz React/TypeScript, firmware ESP32-S3, cabeceras C++, scripts de ciclo de vida y configuraciones de compilación.  
**Método:** inspección estática y búsquedas dirigidas sobre el repositorio local en `main` (`d5a277c`), seguida de correcciones mínimas y pruebas focalizadas. Sin acceso físico ni AWS.  
**Resultado:** 15 hallazgos: **1 alta, 8 medias y 6 bajas**. **14 corregidos y verificados**; **F-08 permanece abierto** a la espera de autorización y validación física. Se registra un **cierre parcial técnico del alcance software**, no la aceptación integral del Fundamento VI.

> Esta auditoría no demuestra seguridad, resiliencia ni recuperación. La ausencia de hallazgos en un área no equivale a ausencia de defectos. No se declara conformidad normativa: `docs/scientific/AUTHORIZED_SOURCES.md` no registra una norma de seguridad con edición y texto accesible, y no se citó literatura externa.

## 1. Marco y fuentes

Se aplicaron `AGENTS.md` §7, §8, §10.9, §11 y §16; `docs/00-gobierno/fundamentos-calidad.md`; `criterios-calidad.md`; `definicion-de-terminado.md`; `docs/scientific/POLICY.md`; y el estado registrado en `docs/07-roadmap/plan-maestro.md`. La evidencia es exclusivamente el código, las configuraciones y la documentación del repositorio. No se usaron fuentes no autorizadas ni se infirieron resultados de pruebas.

## 2. Cobertura y exclusiones

| Área | Evidencia inspeccionada | Resultado |
| --- | --- | --- |
| Autenticación y autorización | `api/security.py`, `api/auth_store.py`, rutas de `api/main.py` | Cobertura de roles en 149 rutas de negocio; login y salud públicas; hallazgos F-01, F-03, F-09, F-11 |
| API y entradas | `api/main.py`, modelos Pydantic, validadores de contratos | Límite de cuerpo y límites de consulta con defectos: F-02, F-04, F-06 |
| Persistencia PostgreSQL | `api/pg_pool.py`, `api/migrations.py`, `api/persistence.py`, `api/engineering_store.py`, `api/spatial_store.py`, `api/history_store.py` | Consultas parametrizadas, listas de identificadores y checksums; F-13 |
| Históricos y recuperación | `api/history_acquisition.py`, `api/history_store.py` | Spool y restauración: F-05, F-15 |
| Motores de cálculo | `api/sizing_engine.py`, `tuning_engine.py`, `application_engine.py`, `commissioning_engine.py`, `report_contract.py`, `report_engine.py` | Comprobaciones de finitud y decimales; exclusión silenciosa en informes: F-07 |
| Interfaz | `ui/src/api.ts`, `ui/src/App.tsx`, `ui/src/main.tsx`, `ui/src/panels.tsx`, `ui/src/reports.tsx` | Sin sumideros XSS; token en `sessionStorage`; F-11, F-12, F-14 |
| Firmware y C++ | `firmware/esp32s3/main/app_main.cpp`, `esp_hal.cpp`, `sdkconfig.defaults`, `include/controlcore` (búsqueda dirigida) | Estado seguro y WDT; configuración de producción: F-08 |
| Ciclo de vida y secretos | `scripts/controlcore.sh`, `.gitignore`, `api/requirements.txt`, `ui/package.json` | Host restringido a bucle local, `umask 077`, URI en modo 600; sin secretos versionados; F-01, F-15 |
| OPC UA | `api/opcua_secure.py` | Certificado y clave regenerados al iniciar: F-10 |

**Exclusiones:** `build/`, `ui/node_modules/`, `.venv/`, artefactos binarios, `ui/dist/`, `firmware/esp32s3/build/` y el `sdkconfig` generado (ignorado por Git; se usó como evidencia local). No se revisaron línea por línea las 154 cabeceras de `include/controlcore`; se aplicaron búsquedas dirigidas de finitud numérica, buffers y manejo de errores. No se ejecutaron pruebas unitarias, de integración, de concurrencia, de carga, de penetración, de caos, físicas ni de restauración.

## 3. Resumen de hallazgos

| ID | Severidad | Clasificación | Componente | Hallazgo |
| --- | --- | --- | --- | --- |
| F-01 | Alta | Demostrada | Autenticación | Credenciales administrativas por defecto activas y persistidas |
| F-02 | Media | Requiere validación dinámica | API | Límite de cuerpo evitable con `Transfer-Encoding: chunked` |
| F-03 | Media | Demostrada | Autenticación | Mapas de bloqueo no acotados y bloqueo de cuentas por fuerza bruta |
| F-04 | Media | Demostrada | API | `/health` sin autenticación expone error PostgreSQL y dispara sondeo |
| F-05 | Media | Demostrada | Históricos | Spool corrupto se descarta silenciosamente |
| F-06 | Media | Demostrada | API | Límites de consulta histórica sin cota y fechas inválidas producen 500 |
| F-07 | Media | Demostrada | Informes | Filas con tiempo inválido se omiten sin declararlo |
| F-08 | Media | Demostrada; impacto físico requiere validación | Firmware | Secure Boot, cifrado de flash y de NVS no habilitados por defecto |
| F-09 | Baja | Demostrada | Sesiones | Fallo de persistencia de sesión ignorado en el login |
| F-10 | Baja | Demostrada | OPC UA | Certificado regenerado en cada arranque y clave sin permisos explícitos |
| F-11 | Baja | Demostrada | API/UI | Token de sesión en la cadena de consulta de WebSocket |
| F-12 | Baja | Demostrada | API/UI | Sin cabeceras de seguridad ni CSP |
| F-13 | Baja | Potencial | Restauración | Nombres de columna de archivo interpolados en SQL |
| F-14 | Baja | Demostrada | UI | Sin barrera de errores de React |
| F-15 | Media | Demostrada; condición local | Históricos | Spool por defecto en directorio temporal compartido y predecible |

**Recuento por clasificación:** 12 demostradas, 1 potencial (F-13) y 2 que requieren validación dinámica para confirmar impacto (F-02, F-08).

## 4. Hallazgos detallados

Las secciones siguientes conservan el diagnóstico original. La corrección aplicada, la prueba y el estado residual de cada hallazgo se registran en la matriz de trazabilidad de la sección 9.

### F-01 — Credenciales administrativas por defecto activas

- **Severidad:** Alta. **Clasificación:** demostrada en código y configuración.
- **Ubicación:** `api/security.py:103-115` (semillas), `api/security.py:71-88` (persistencia de semillas), `api/security.py:135-145` y `api/auth_store.py:120-138` (alta en PostgreSQL).
- **Evidencia:** si no se definen `CONTROLCORE_ADMIN_PASSWORD`, `CONTROLCORE_TECHNICIAN_PASSWORD` u `CONTROLCORE_OPERATOR_PASSWORD`, se crean `admin/admin-local`, `technician/technician-local` y `operator/operator-local`. Si la base está vacía, las semillas se persisten. `api/README.md:55-56` documenta los valores y pide cambiarlos «antes de exponer».
- **Causa:** valores de respaldo embebidos y ausencia de cambio forzado o rechazo de arranque cuando faltan los secretos.
- **Materialización e impacto:** cualquier persona con acceso HTTP obtiene rol administrador si la instancia se publica mediante proxy, túnel, VPN mal configurada o si el operador no cambia la contraseña. El host de ciclo de vida está restringido a bucle local (`scripts/controlcore.sh:77-80`), lo que reduce pero no elimina el riesgo.
- **Corrección mínima propuesta:** en modo persistente, no crear usuarios por defecto si faltan las variables; fallar el arranque o crear cuentas deshabilitadas; exigir cambio de contraseña en el primer acceso; conservar semillas solo en pruebas explícitas.
- **Validación posterior:** arrancar sin variables y verificar rechazo de login con `admin-local`; prueba automatizada que asegure ausencia de administrador activo por defecto.

### F-02 — Límite de cuerpo evitable con codificación por bloques

- **Severidad:** Media. **Clasificación:** requiere validación dinámica.
- **Ubicación:** `api/main.py:390-434` (middleware), `api/main.py:396-399` (solo `Content-Length`), `api/main.py:47-49` (`LoginRequest` sin límites), `api/main.py:351-353` y `api/main.py:1919-1936` (importación base64).
- **Evidencia:** el middleware compara únicamente `content-length`; si falta o se usa `Transfer-Encoding: chunked`, no aplica el límite de 80 000 000 bytes. FastAPI/Starlette consume el cuerpo completo antes de validar el modelo. Los campos `username`, `password` y `bundle_base64` no tienen `max_length`.
- **Causa:** control de tamaño basado en una cabecera opcional y ausencia de límite en el receptor ASGI o en el proxy.
- **Materialización e impacto:** una petición sin `Content-Length`, especialmente a login o importación, puede forzar el buffering de un cuerpo arbitrariamente grande y agotar memoria/CPU. El impacto real depende del servidor y del proxy; requiere prueba dinámica.
- **Corrección mínima propuesta:** envolver `receive` con un contador acumulado que aborte al superar el límite; limitar `max_length` en los modelos; documentar y exigir límite equivalente en el proxy.
- **Validación posterior:** enviar cuerpos por bloques de tamaño creciente a login e importación; verificar 413 y memoria acotada.

### F-03 — Bloqueo de cuentas y mapas de fallo no acotados

- **Severidad:** Media. **Clasificación:** demostrada.
- **Ubicación:** `api/security.py:155-185` (autenticación y bloqueo), `api/security.py:180-185` (registro de fallos), `api/main.py:411-431` (límite por IP).
- **Evidencia:** `_failures` y `_locked_until` son diccionarios indexados por nombre de usuario sin expiración ni cota; cada intento con un nombre arbitrario crea entradas. El límite global es 200 peticiones por segundo por IP, sin límite específico de login. Cinco fallos bloquean la cuenta 60 segundos.
- **Causa:** estado de bloqueo en memoria sin política de retención y ausencia de limitación por IP y cuenta en el endpoint de login.
- **Materialización e impacto:** un cliente no autenticado puede mantener bloqueada la cuenta `admin` con cinco intentos por minuto y hacer crecer la memoria con nombres aleatorios. El resultado es denegación de servicio de autenticación y consumo de memoria.
- **Corrección mínima propuesta:** caché acotada con expiración; límite por IP y cuenta con retroceso exponencial; purga periódica; registrar y alertar el bloqueo sin permitir que un tercero mantenga cuentas bloqueadas indefinidamente.
- **Validación posterior:** prueba de carga con nombres aleatorios y con ataques dirigidos; medir cota de memoria y disponibilidad de login legítimo.

### F-04 — `/health` público expone error de PostgreSQL y ejecuta sondeo

- **Severidad:** Media. **Clasificación:** demostrada.
- **Ubicación:** `api/main.py:537-539` (ruta sin dependencia), `api/service.py:279-301` (respuesta y sondeo).
- **Evidencia:** la ruta no usa `require_role`; devuelve `postgres_error` con `self.store.last_error`, que proviene del texto de excepción de psycopg (`api/persistence.py:42-60`). Cada llamada ejecuta `store.available()` y, si la base responde, `sync_persistence()`.
- **Causa:** reutilización del endpoint de diagnóstico operativo como endpoint público de salud.
- **Materialización e impacto:** un cliente no autenticado puede obtener host, usuario, base o mensajes internos del error PostgreSQL, y puede provocar sondeos y sincronizaciones repetidas. La severidad depende del contenido real del error y del coste de la sincronización.
- **Corrección mínima propuesta:** respuesta pública mínima (`status`, `api`, `control`); diagnóstico detallado solo para técnico/administrador; cachear el sondeo y no sincronizar desde salud.
- **Validación posterior:** detener PostgreSQL y consultar `/health` sin token; verificar ausencia de detalles internos y de escrituras.

### F-05 — Spool corrupto descartado silenciosamente

- **Severidad:** Media. **Clasificación:** demostrada.
- **Ubicación:** `api/history_acquisition.py:112-121` (`_load_spool`), `api/history_acquisition.py:123-135` (`_write_spool`).
- **Evidencia:** cualquier excepción al leer o parsear el spool deja `_spool = []` y `spool_pending = 0`; no se registra `last_error`, no se incrementa `spool_lost` y no se conserva el archivo. El spool contiene brechas de adquisición que aún no llegaron a PostgreSQL.
- **Causa:** recuperación defensiva que convierte un fallo de lectura en un estado aparentemente normal.
- **Materialización e impacto:** una escritura truncada, un disco lleno, una terminación abrupta o una modificación externa puede eliminar todas las brechas pendientes al reiniciar. Se pierde evidencia de adquisición sin señal visible.
- **Corrección mínima propuesta:** renombrar el archivo corrupto a cuarentena con marca temporal; registrar `last_error` y un contador; exponerlo en `history/status`; no iniciar con spool vacío silencioso.
- **Validación posterior:** truncar o corromper el spool, reiniciar y verificar cuarentena, estado degradado y conservación del contenido recuperable.

### F-06 — Límites históricos sin cota y fechas inválidas con 500

- **Severidad:** Media. **Clasificación:** demostrada.
- **Ubicación:** `api/main.py:1969` (sesiones), `1987` (muestras), `2018` (estados), `2046` (eventos), `1937-1957` (`_bounds`); `api/history_store.py:1085-1120` (`_select` con `LIMIT %s`).
- **Evidencia:** `limit` se acepta sin `Query(ge=..., le=...)` ni recorte para sesiones, muestras, estados y eventos. En sesiones un valor negativo llega a PostgreSQL y provoca error; en muestras, estados y eventos se convierte en una consulta vacía o no acotada. Un valor enorme ordena y transfiere la tabla. `datetime.fromisoformat` puede lanzar `ValueError` que no se convierte a `HTTPException`, produciendo 500.
- **Causa:** ausencia de límites de contrato en parámetros de consulta y de traducción de errores de fecha.
- **Materialización e impacto:** un usuario con rol operador puede forzar lecturas grandes y consumo de memoria, o provocar errores 500 con parámetros inválidos. No se demostró agotamiento total del servicio.
- **Corrección mínima propuesta:** cota única documentada (por ejemplo 5000), rechazo de negativos con 422, y captura de `ValueError` en `_bounds` devolviendo 422 con código estable.
- **Validación posterior:** pruebas de propiedad sobre `limit` y fechas; medir tiempo y memoria con límites máximos.

### F-07 — Informes omiten filas con tiempo inválido sin declararlo

- **Severidad:** Media. **Clasificación:** demostrada.
- **Ubicación:** `api/report_engine.py:207-210` (`_summary_from`), `248-251` (`_wall_intervals`), `340-343` (`_session_ids`), `423-426` (fallback de cubetas).
- **Evidencia:** las conversiones de intervalos y sesiones capturan toda excepción y hacen `continue` o sustituyen por texto. No se cuentan las filas excluidas ni se añade una limitación o marca de calidad al documento.
- **Causa:** tolerancia a datos históricos inválidos sin trazabilidad de la exclusión.
- **Materialización e impacto:** un informe puede sellarse, exportarse y archivarse con duraciones, coberturas o transiciones incompletas, y el lector no puede saber que se omitieron registros. Afecta la integridad de resultados de ingeniería y la detección de datos inválidos.
- **Corrección mínima propuesta:** contabilizar exclusiones por motivo y publicarlas en `data_quality`/`limitations`; si la política lo exige, fallar el informe ante filas persistidas inválidas.
- **Validación posterior:** insertar un intervalo con fecha inválida y verificar que el informe declara la exclusión o falla de forma controlada.

### F-08 — Firmware sin Secure Boot, cifrado de flash ni cifrado de NVS por defecto

- **Severidad:** Media. **Clasificación:** demostrada en configuración; impacto físico requiere validación dinámica.
- **Ubicación:** `firmware/esp32s3/sdkconfig.defaults:1-13`; `firmware/esp32s3/sdkconfig:468-469`, `1925`, `2197` (generado localmente, ignorado por Git).
- **Evidencia:** la configuración por defecto no habilita Secure Boot, cifrado de flash ni cifrado de NVS. El `sdkconfig` local muestra `# CONFIG_SECURE_BOOT is not set`, `# CONFIG_SECURE_FLASH_ENC_ENABLED is not set`, `# CONFIG_NVS_ENCRYPTION is not set` y `# CONFIG_FLASH_ENCRYPTION_ENABLED is not set`.
- **Causa:** perfil de desarrollo sin perfil de producción explícito ni procedimiento de aprovisionamiento.
- **Materialización e impacto:** un atacante con acceso físico puede leer el firmware y NVS, extraer secretos/configuración y reemplazar la imagen sin firma. No se demostró explotación remota. La habilitación implica eFuse irreversible y custodia de claves.
- **Corrección mínima propuesta:** definir un perfil de producción separado con Secure Boot v2, cifrado de flash y de NVS; documentar aprovisionamiento, custodia y recuperación; mantener el perfil de desarrollo identificado como tal.
- **Validación posterior:** comparar configuración de compilación de producción; intento autorizado de lectura y reflasheo físico en laboratorio.

### F-09 — Fallo de persistencia de sesión ignorado

- **Severidad:** Baja. **Clasificación:** demostrada.
- **Ubicación:** `api/security.py:230-245` (`SessionStore.create`), `api/auth_store.py:158-180` (`save_session` devuelve booleano).
- **Evidencia:** el valor de retorno de `save_session` no se comprueba; la sesión se registra en memoria y se devuelve el token aunque PostgreSQL no la haya guardado.
- **Causa:** error de persistencia convertido en éxito aparente.
- **Materialización e impacto:** el usuario inicia sesión durante una indisponibilidad de base; tras reiniciar, el token deja de ser válido sin explicación. No permite escalada de privilegios, pero oculta un estado degradado.
- **Corrección mínima propuesta:** comprobar el resultado y responder 503 o marcar la sesión como efímera; reflejar la degradación en `/health` autenticado y en `access_log`.
- **Validación posterior:** forzar fallo de escritura y verificar rechazo o advertencia explícita.

### F-10 — Certificado OPC UA regenerado en cada arranque

- **Severidad:** Baja. **Clasificación:** demostrada.
- **Ubicación:** `api/opcua_secure.py:51-66` (generación), `88-95` (llamada incondicional en `start`). El módulo no se referencia desde `api/main.py`.
- **Evidencia:** cada `start()` sobrescribe `server.der` y `server.pem`; no se conserva la identidad entre reinicios y el código no fija permisos explícitos para la clave: dependen de la implementación de `asyncua` y del `umask`.
- **Causa:** generación automática sin comprobación de existencia ni política de rotación.
- **Materialización e impacto:** los clientes que confían en el certificado anterior pierden la conexión tras cada reinicio; la clave privada puede quedar legible según el `umask` del proceso. El lanzador usa `umask 077`, lo que mitiga cuando se inicia por el script, pero no es garantía para otros modos.
- **Corrección mínima propuesta:** generar solo si faltan los archivos; fijar `0600` en la clave; documentar rotación y alta en el almacén de confianza.
- **Validación posterior:** dos arranques consecutivos conservan la huella; comprobar modo `600` y rechazo de certificados no confiados.

### F-11 — Token de sesión en la URL de WebSocket

- **Severidad:** Baja. **Clasificación:** demostrada.
- **Ubicación:** `api/main.py:2245` y `2270` (parámetro `token`), `ui/src/api.ts:819` y `825` (construcción de URL).
- **Evidencia:** el token viaja como `?token=...`; los servidores y proxies suelen registrar la URL completa.
- **Causa:** autenticación de WebSocket por cadena de consulta.
- **Materialización e impacto:** el token de 30 minutos puede quedar en logs, historial o trazas y ser reutilizado. Requiere acceso a esos registros.
- **Corrección mínima propuesta:** usar subprotocolo o ticket efímero de un solo uso; evitar el token en la URL.
- **Validación posterior:** inspeccionar logs y URL; el token no debe aparecer.

### F-12 — Sin cabeceras de seguridad ni CSP

- **Severidad:** Baja. **Clasificación:** demostrada.
- **Ubicación:** `api/main.py:377-434` (creación de la aplicación y middleware); no se encontró middleware de cabeceras. `ui/src` no contiene `innerHTML`, `dangerouslySetInnerHTML`, `eval` ni `new Function`.
- **Evidencia:** no se emiten `Content-Security-Policy`, `X-Content-Type-Options`, `X-Frame-Options` ni `Referrer-Policy`. Tampoco hay CORS explícito, lo que mantiene el comportamiento same-origin por defecto.
- **Causa:** ausencia de endurecimiento de respuestas.
- **Materialización e impacto:** posibilidad de clickjacking sobre la interfaz local y falta de defensa en profundidad ante futuros XSS o sniffing de tipos. No se demostró un XSS actual.
- **Corrección mínima propuesta:** middleware con `default-src 'self'`, `nosniff`, `frame-ancestors 'none'` y `Referrer-Policy: no-referrer`; ajustar si la UI requiere estilos inline.
- **Validación posterior:** pruebas de cabeceras y regresión funcional de la UI.

### F-13 — Nombres de columna interpolados en la restauración

- **Severidad:** Baja. **Clasificación:** potencial.
- **Ubicación:** `api/history_store.py:1813-1818` (tabla y checksum validados), `1831-1833` (columnas interpoladas).
- **Evidencia:** la tabla se limita a `RESTORE_TABLES` y el SHA-256 se verifica, pero `columns` proviene de las claves del JSON y se inserta con `f"INSERT INTO {table} ({','.join(columns)}) ..."`. Los valores sí están parametrizados.
- **Causa:** validación de tabla sin validación equivalente de identificadores de columna.
- **Materialización e impacto:** requiere modificar simultáneamente el archivo de archivo y su metadato/checksum en la base; con ese acceso ya existe un compromiso local. La restauración no está expuesta por la API (solo se invoca desde pruebas y llamadas internas). El riesgo es de defensa en profundidad, no una inyección remota demostrada.
- **Corrección mínima propuesta:** obtener las columnas permitidas de `information_schema` o de una constante por tabla; rechazar claves desconocidas antes de construir SQL.
- **Validación posterior:** archivo con clave maliciosa rechazado sin ejecutar SQL; prueba de restauración legítima.

### F-14 — Sin barrera de errores en la interfaz

- **Severidad:** Baja. **Clasificación:** demostrada.
- **Ubicación:** `ui/src/main.tsx:6-10` (raíz), `ui/src/App.tsx:99` (componente raíz). No existe `ErrorBoundary`, `componentDidCatch` ni `getDerivedStateFromError` en `ui/src`.
- **Evidencia:** una excepción de render no capturada desmonta el árbol de React y deja la pantalla vacía; no hay ruta de recuperación ni diagnóstico visible.
- **Causa:** ausencia de límite de error de nivel superior.
- **Materialización e impacto:** un dato inesperado del API o un defecto de render puede dejar al operador sin interfaz hasta recargar manualmente, perdiendo visibilidad del estado.
- **Corrección mínima propuesta:** barrera de error en la raíz con mensaje, identificador de correlación y botón de recarga; registrar el fallo.
- **Validación posterior:** prueba de componente que lance durante el render y verifique el fallback.

### F-15 — Spool por defecto en directorio temporal compartido

- **Severidad:** Media. **Clasificación:** demostrada; explotación condicionada a acceso local.
- **Ubicación:** `api/history_acquisition.py:79-82` (ruta por defecto), `112-135` (lectura y escritura).
- **Evidencia:** si no se define `CONTROLCORE_HISTORY_GAP_SPOOL`, la ruta es `Path(tempfile.gettempdir()) / "controlcore-history-gaps.jsonl"`. La escritura usa `open("w")` sobre `<ruta>.tmp` y `os.replace`; la lectura sigue enlaces simbólicos. El nombre es fijo y `/tmp` suele ser escribible por todos.
- **Causa:** archivo de estado durable en un directorio compartido y predecible, sin comprobación de propietario ni `O_NOFOLLOW`.
- **Materialización e impacto:** en un host multiusuario, un atacante local puede precrear un enlace simbólico y provocar el truncado/sobrescritura de un archivo escribible por el servicio, leer contenido de brechas o inyectar registros falsos. El `umask 077` del lanzador no protege el nombre en `/tmp`.
- **Corrección mínima propuesta:** usar por defecto un directorio privado de estado (modo 700), abrir con `O_NOFOLLOW|O_CREAT|O_EXCL` o `mkstemp` en ese directorio, fijar `0600` y verificar propietario.
- **Validación posterior:** prueba con enlace simbólico en `/tmp`; el servicio debe rechazar o usar el directorio privado; comprobar permisos.

## 5. Controles observados sin hallazgo demostrado

Estos controles reducen el riesgo, pero no constituyen una garantía:

- **Autorización:** 149 rutas de negocio usan `Depends(require_role(...))`; los dos WebSocket resuelven la sesión antes de aceptar (`api/main.py:2244-2251` y `2270-2275`). Solo login y salud son públicos por diseño (con el defecto F-04).
- **Contraseñas y sesiones:** PBKDF2-HMAC-SHA256 con 260 000 iteraciones y sal por usuario; comparación con `hmac.compare_digest`; tokens aleatorios de 32 bytes; en PostgreSQL se almacena SHA-256 del token, no el token (`api/auth_store.py:51-52`).
- **SQL:** las consultas de datos usan parámetros; los identificadores de tabla de históricos están en listas cerradas (`HISTORY_TABLES`, `SELECT_ORDERS`, `RESTORE_TABLES`); las migraciones usan checksum, bloqueo consultivo y una transacción por versión (`api/migrations.py:327-375`).
- **Números:** los contratos y motores comprueban finitud (`is_finite`) y los documentos canónicos usan `allow_nan=False`; los valores de informe son cadenas decimales y la cobertura se valida en rango.
- **Secretos:** no hay `.env`, claves ni credenciales versionadas; el lanzador aplica `umask 077`, limita el host a bucle local y guarda la URI PostgreSQL en modo 600.
- **Frontend:** no se encontraron sumideros de HTML crudo ni `eval`; el token se guarda en `sessionStorage`, no en `localStorage`.
- **C y C++:** se observaron comprobaciones de finitud, límites de longitud en tramas ESP y ausencia de `strcpy`, `sprintf` o `gets` en el código revisado.

## 6. Limitaciones y validación pendiente

1. **F-08 sigue abierto:** el perfil de producción está preparado y documentado, pero no se activó. Secure Boot, cifrado de flash y de NVS requieren autorización, custodia de claves, aprovisionamiento irreversible y prueba física.
2. **Pruebas dinámicas acotadas:** se ejecutaron pruebas focalizadas de API, UI, PostgreSQL y OPC UA. No se ejecutaron fuzzing, SAST/SCA con herramientas externas, pruebas de penetración, carga sostenida, caos, disco lleno ni corte de energía.
3. **Sin AWS ni alta disponibilidad:** no se evaluaron RDS/S3/PITR, cuotas, IAM, RPO/RTO ni recuperación entre servidores.
4. **Cobertura C++ dirigida:** no se revisaron línea por línea las 154 cabeceras; las conclusiones sobre memoria y concurrencia son limitadas.
5. **`sdkconfig` generado:** la evidencia de F-08 corresponde al archivo local ignorado por Git; la configuración versionada es `sdkconfig.defaults` y el perfil `sdkconfig.production.defaults` no se aplica automáticamente.
6. **Contratos frágiles no elevados a hallazgo:** `api/memory_transaction.py:20-34` revierte solo el primer nivel de las tablas; los llamadores actuales usan copias profundas, por lo que no se demostró fuga. Cualquier nuevo llamador que mute estructuras anidadas requiere prueba de concurrencia y rollback.
7. **F-01 en bases existentes:** la corrección impide nuevas credenciales fijas, pero no cambia automáticamente contraseñas ya persistidas. El operador debe rotar las cuentas heredadas; no se modifican credenciales sin autorización.
8. **F-03 en múltiples procesos:** el bloqueo y el límite de login son locales al proceso. Un despliegue con varios workers requiere un almacén compartido; el ciclo de vida actual usa un único proceso.
9. **F-07 contabiliza eventos:** `excluded_invalid_time` cuenta eventos de exclusión, no identificadores únicos; una misma fila puede contarse en más de un cálculo. El informe declara la omisión, pero el conteo no es un censo exacto.
10. **CSP sin navegador real:** las cabeceras se verificaron por prueba de API; no se ejecutó una prueba e2e que confirme que la política no bloquea recursos legítimos.
11. **Sin conformidad normativa:** no se cita IEC 62443, ISO 27001 ni otra norma porque no están registradas con edición y texto accesible en `docs/scientific/AUTHORIZED_SOURCES.md`. No se declara seguridad funcional, PL/SIL ni aptitud industrial.

## 7. Consistencia documental

- `docs/00-gobierno/fundamentos-calidad.md` ratifica seis fundamentos e incorpora VI con sus obligaciones y prohibiciones.
- `docs/00-gobierno/criterios-calidad.md` y `docs/00-gobierno/definicion-de-terminado.md` referencian los seis fundamentos y exigen evaluación de seguridad y resiliencia.
- `docs/05-validacion/ACEPTACION_FUNDAMENTO_V.md` conserva el registro histórico y aclara que VI no forma parte de esa aceptación.
- `docs/07-roadmap/plan-maestro.md` registra la incorporación y esta auditoría en la entrada 0.65.
- `README.md`, `api/README.md` y `firmware/README.md` describen las nuevas variables, la ausencia de contraseñas fijas y el perfil de producción no aplicado.
- Las menciones a «cinco fundamentos» que permanecen son históricas y están fechadas o contextualizadas; no se reescribió el registro de la decisión 0.64.

## 8. Pruebas ejecutadas

| Comando / ámbito | Resultado |
| --- | --- |
| `pytest api/tests/test_api.py test_audit_vi.py test_reports.py test_history.py test_b21.py test_opcua_secure.py` | **47 pruebas superadas**, 0 fallos |
| `pytest api/tests/test_v_c_postgres.py test_v_c1_postgres.py` con PostgreSQL local aislado | **7 pruebas superadas**, incluida restauración con columna maliciosa |
| `cd ui && npx vitest run` | **24 archivos, 111 pruebas superadas**; 18 pruebas directamente afectadas repetidas tras corregir `animation.ts`, 0 fallos |
| `npx tsc -b` | **0 errores**. El error preexistente era un parámetro `direct` no usado en `applyRelations`; se eliminó el parámetro y su argumento, sin cambiar el comportamiento |
| Firmware / hardware | No ejecutado: F-08 requiere autorización y laboratorio físico |

Las pruebas anteriores son evidencia de los defectos corregidos; no sustituyen validación dinámica de seguridad, pruebas de penetración, carga ni validación física.

## 9. Matriz de trazabilidad de los 15 hallazgos

| ID | Sev. | Causa demostrada | Corrección aplicada | Evidencia | Prueba | Resultado | Estado residual |
| --- | --- | --- | --- | --- | --- | --- | --- |
| F-01 | Alta | Contraseñas fijas y semillas persistentes sin secreto del operador | Cuentas solo desde `CONTROLCORE_*_PASSWORD`; sin secretos el arranque falla; login limita intentos | `api/security.py:29-52,103-108`; `api/main.py` (verificación de usuarios) | `test_no_default_credentials_without_explicit_secrets`, `test_explicit_admin_password_is_the_only_seeded_account`, `test_create_app_fails_without_configured_users` | Superada | Bases existentes requieren rotación manual |
| F-02 | Media | Límite basado solo en `Content-Length`; sin límite de campos | Lectura acotada del cuerpo por bloques, replay al app, límite configurable y `max_length` en login/importación | `api/main.py:390-520` | `test_streamed_body_limit_is_enforced`; `test_body_size_limit` | Superada | Proxy externo debe replicar el límite |
| F-03 | Media | Mapas de fallo sin cota y bloqueo por usuario sin cliente | Clave (usuario, cliente), poda acotada, límite específico de login | `api/security.py:155-220`; `api/main.py` (login) | `test_lockout_is_per_client_and_tracking_is_bounded`, `test_login_rate_limit_is_enforced` | Superada | Estado local por proceso; multi-worker requiere almacén compartido |
| F-04 | Media | `/health` público devolvía error y sincronizaba | Salud pública mínima; detalles bajo técnico; sonda cacheada 5 s; sin sincronización en salud | `api/service.py:279-315`; `api/main.py` (salud) | `test_health_hides_internal_details_and_details_require_role` | Superada | Sin prueba con PostgreSQL caído real |
| F-05 | Media | Spool corrupto se descartaba sin error | Cuarentena con marca temporal, `last_error` y contador expuesto | `api/history_acquisition.py:118-150` | `test_corrupt_spool_is_preserved_and_reported` | Superada | Sin prueba de disco lleno/corte de energía |
| F-06 | Media | Límites sin cota y fechas inválidas con 500 | `Query(ge=1,le=5000)`; fechas y nanosegundos inválidos a 422 | `api/main.py` (históricos y `_bounds`) | `test_history_limits_and_invalid_instants_are_rejected` | Superada | Otros listados conservan sus límites propios |
| F-07 | Media | Filas con tiempo inválido omitidas sin señal | Contadores de exclusión, estado parcial, limitación explícita; filas malformadas ya no se filtran silenciosamente | `api/report_engine.py:90-100,199-260,340-350,1080-1140`; `api/history_store.py:68-82` | `test_invalid_persisted_interval_is_declared_in_report` | Superada | El contador mide eventos, no filas únicas |
| F-08 | Media | Firmware sin Secure Boot, cifrado de flash ni NVS | Perfil `sdkconfig.production.defaults` y procedimiento documentado; **no activado** | `firmware/esp32s3/sdkconfig.production.defaults`; `firmware/README.md` | `test_firmware_production_profile_is_documented_but_not_default`; inspección de configuración | Superada solo en preparación documental | **Abierto:** autorización, eFuse y validación física pendientes |
| F-09 | Baja | Fallo de persistencia de sesión ignorado | Se exige guardado correcto; 503 si falla; `persistent=false` si la base no está disponible | `api/security.py:250-285`; `api/main.py` (login) | `test_session_persistence_failure_is_not_hidden` | Superada | Sin prueba de caída real de PostgreSQL |
| F-10 | Baja | Certificado regenerado y permisos no explícitos | Reutiliza certificado si existe y fija clave en `0600` | `api/opcua_secure.py:88-105` | `test_opcua_certificate_survives_restart_and_key_is_private` | Superada | Módulo no integrado en `main.py`; alta de confianza manual |
| F-11 | Baja | Token en la URL del WebSocket | Token por subprotocolo `controlcore`; URL sin secreto | `api/main.py` (`_websocket_credentials`); `ui/src/api.ts`; `useSupervisionRefresh.ts` | `test_websocket_token_is_not_accepted_in_query_string`; suite UI | Superada | Algunos proxies pueden registrar cabeceras |
| F-12 | Baja | Sin CSP ni cabeceras de endurecimiento | CSP, `nosniff`, `DENY`, `Referrer-Policy`, `Permissions-Policy` | `api/main.py:373-397` | `test_security_headers_are_present` | Superada | Sin e2e de navegador |
| F-13 | Baja | Columnas de archivo interpoladas en SQL | Columnas validadas contra `information_schema`; claves desconocidas rechazadas | `api/history_store.py:1790-1850` | `test_restore_column_allowlist_rejects_unknown_identifiers`; prueba PostgreSQL con archivo manipulado | Superada | La ruta del archivo sigue viniendo de la base; compromiso de base fuera de alcance |
| F-14 | Baja | Sin barrera de errores de React | `ErrorBoundary` con mensaje y recarga | `ui/src/ErrorBoundary.tsx`; `ui/src/main.tsx` | `ErrorBoundary.test.tsx` | Superada | Registro solo en consola |
| F-15 | Media | Spool en `/tmp` predecible y sin `O_NOFOLLOW` | Ruta privada por defecto, `O_NOFOLLOW`, archivo `0600` y cuarentena | `api/history_acquisition.py:79-150` | `test_spool_refuses_symlink_and_uses_private_permissions` | Superada | Una ruta configurada por el operador puede seguir siendo compartida |

**Cierre:** 14 hallazgos corregidos y probados; F-08 permanece abierto. Ningún riesgo se cierra por declaración: cada fila enlaza código, prueba y resultado.

## 10. Cierre parcial del alcance software

Se registra un **cierre parcial técnico** del Fundamento VI, limitado al software efectivamente corregido y probado:

- **14/15 hallazgos corregidos y validados:** F-01 a F-07 y F-09 a F-15, con la evidencia de la matriz de la sección 9.
- **F-08 abierto:** perfil de producción preparado y no activado; Secure Boot, cifrado de flash/NVS, eFuse y validación física pendientes de autorización expresa.
- **Fuera de este cierre:** pruebas de penetración, carga sostenida, caos, disco lleno, corte de energía, caída real de PostgreSQL, recuperación entre servidores, navegador real con CSP, hardware, firmware en ejecución y AWS.
- **Estado:** cierre parcial de software, no aceptación integral del Fundamento VI. La aceptación formal y la priorización de riesgos residuales corresponden a makeAutomatic.
- **Preparación para revisión manual vista por vista:** `npx tsc -b` finaliza sin errores, la suite UI está en verde y la matriz identifica los riesgos residuales por vista y componente.

## 11. Conclusión

La incorporación normativa del Fundamento VI queda documentada y 14 de los 15 hallazgos fueron corregidos con pruebas focalizadas. Se registra un cierre parcial de software; F-08 no puede cerrarse sin autorización de makeAutomatic, aprovisionamiento irreversible y validación física. La aceptación integral del fundamento, la priorización de riesgos residuales y cualquier nueva corrección corresponden a makeAutomatic. No se declara seguridad, recuperación ni aptitud industrial.
