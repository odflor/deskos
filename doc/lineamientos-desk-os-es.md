# Lineamientos de DESK-OS

## Arquitectura aprobada del escritorio

Estas decisiones prevalecen sobre el prototipo 0.5 y los planes históricos. El código sigue en transición. La referencia visual combina FoxPro para DOS, GEOS 128, Macintosh clásico y Norton Desktop, con prioridad para la interacción de FoxPro.

### Ejecución y memoria

- Kernel y desktop forman un solo programa residente en banco 0. También residen allí los accesorios pequeños. Banco 1 admite un único CMDP en ejecución. Sin multitarea preventiva. Los CMDP ordinarios cooperan mediante eventos y usan la ABI para la entrada, la salida y el acceso al hardware. El cumplimiento depende también del programa.
- Se requiere una REU o GeoRAM de al menos 512 KiB (524.288 bytes). Sin expansión compatible, mostrar un aviso permanente con el requisito y variación de colores y detener el arranque. El escritorio requiere M: montado para archivos y swap. Si la firma, versión o capacidad del volumen es incompatible, advertir que se perderán los archivos y las sesiones y pedir confirmación. Solo Y autoriza formatear. N o Esc detienen el arranque sin formatear. Ante error de lectura, detenerse sin ofrecer formato. Tras formatear, verificar el montaje antes de continuar.
- Cada instancia conserva contexto, memoria declarada, geometría, desplazamiento y respaldo visual independiente en la expansión. Una superficie completa de 78 × 21 con atributos ocupa 3.276 bytes. Reconstruir las zonas expuestas de ventanas inactivas desde su respaldo.
- Al cambiar entre CMDP mediante puntero, Alt+Tab o selección de sesión, guardar el actual y cargar el destino. Informar del progreso en la barra de estado. Prohibir el intercambio con archivos abiertos en IEC o M:. Si falta espacio, cancelar, avisar y conservar la sesión activa. Al reiniciar, ofrecer las sesiones compatibles solo en Windows para recuperación manual.
- SHELL es una aplicación CMDP. Al lanzar otra aplicación, suspender SHELL, abrir una ventana propia y volver al intérprete cuando termine. Las utilidades son comandos externos exclusivos del Shell. Comparten su consola y no tienen ventana ni barras propias. Excluirlas de Applications y Windows según la cabecera CMDP, independientemente del nombre. Al cerrar la última aplicación, permanecer en el desktop.

### Ventanas e interacción

- Pantalla VDC de 80 × 25. Menú superior y barra de estado inferior pertenecen al CMDP activo o al desktop. El kernel controla Desktop, la hamburguesa y Windows. La barra inferior es informativa, sin botones de sesiones. Área de trabajo de 80 × 23. Ventana maximizada con interior de 78 × 21, igual a la superficie virtual. Desplazamiento integrado en los bordes.
- Ventanas superpuestas libremente y contenidas en el escritorio, sin desplazamiento del propio desktop. Cerrar, minimizar, maximizar, restaurar, mover y redimensionar. Cada programa fija mínimos, máximos y permiso de redimensionamiento. Mostrar el contorno durante el arrastre. Al terminar, reconstruir las zonas afectadas y pedir al CMDP que redibuje incluso tras un movimiento.
- Recortar el contenido a la vista y permitir desplazarse por el resto. COMPOSE mantiene el contenido fijo. EDIT y BASIC adaptan el contenido al tamaño visible. El modelo de eventos incluye entrada, menús, foco, cambio de tamaño, desplazamiento, redibujado, reanudación y cierre.
- Al minimizar, ocultar la ventana y mantenerla en Windows. Un clic en el fondo activa el escritorio conservando las ventanas visibles. «Volver al escritorio» suspende la aplicación activa y oculta las ventanas. Al regresar, recuperar solo la última activa salvo selección explícita de otra sesión.
- Control completo por teclado. Ratón opcional en puerto 1 o joystick en puerto 2, seleccionables desde el panel de control. Sin función para el clic derecho ni menús contextuales por ahora. Fondos de texto y temas configurables, sin iconos en el escritorio.

### Menús, programas y archivos

- La hamburguesa ofrece Calculadora, Notas, reproductor .mus, futuro chat de texto, Puzzle, Calendario, intérprete, Panel de control y Volver al escritorio. Los accesorios pequeños de banco 0 permanecen visibles encima al perder el foco y no requieren swap. Portapapeles global de texto obligatorio.
- Apagar el equipo es la última opción de Sistema. Bloquear el apagado con archivos abiertos. Listar las sesiones suspendidas y permitir cancelar con N o Esc. Al confirmar, o directamente si no hay sesiones suspendidas, detener el sistema con el aviso de apagado seguro. EXIT solo cierra el intérprete.
- Calendario, SHELL, Panel de control y administrador de archivos son CMDP de banco 1. El Panel de control (`control.cmd`) se abre desde Desktop, Applications o el Shell. Desktop reutiliza una instancia suspendida o lo carga desde A:. Save as default guarda la selección de entrada en `A:control.cfg`, que el escritorio lee al arrancar. Todos los CMDP admiten múltiples instancias. Solo el lanzamiento desde la hamburguesa reutiliza una instancia si existe. Windows permite elegir una instancia concreta. La preferencia entre varias al usar un acceso directo sigue abierta.
- Lanzar desde el escritorio mediante menús. Al cambiar de unidad activa, examinar los CMDP del medio y reconstruir Aplicaciones sin catálogo persistente. Considerar el reemplazo de disquetes IEC en la misma unidad. Asociaciones fijas de destino: .TXT → EDIT, .BAS → BASIC, .MUS → reproducción musical, .CMD → cargador. Sin papelera, la eliminación es definitiva.
- Usar nombres Commodore de hasta 16 bytes PETSCII, con espacios y caracteres especiales válidos para el dispositivo. Delimitar con comillas los nombres con espacios en comandos. Las comillas son sintaxis y no forman parte del nombre. Conservar el byte $5F (flecha izquierda). Distinguir nombres literales de patrones y órdenes de disco.
- Juegos CMDP de banco 1 en pantalla completa con acceso directo al hardware y caracteres redefinibles. Sin respaldo visual, suspensión ni swap. Suspender la música al entrar. Exigir una salida mediante ABI que devuelva el control al desktop y restaure las fuentes originales y el entorno. Corregir o excluir los juegos incompatibles.

### Transición de la ABI

El protocolo de escritorio revisión 1 amplía la ABI 1 por el mismo puente y buzón. Ver [contrato C](../src/kernel/desktop-abi.h). Consultar KRNL_DESKTOP_QUERY antes de usar una función. Actualmente hay vista maximizada con recorte, barra de estado, consulta de teclado y portapapeles PETSCII de 512 bytes. Las ventanas inactivas conservan su contenido visible en M:. El puntero admite ratón o joystick. El modo exclusivo de juego sigue pendiente. El arranque abre el escritorio residente. F7 o Return abre Desktop. SHELL.CMD se carga en banco 1 con vista maximizada, respaldo visual y lotes por instancia. Con M: montado se puede suspender, lanzar un hijo y volver al intérprete. EDIT y BASIC solicitan una ventana centrada de 70 × 18 con bordes (68 × 16 útiles). COMPOSE solicita inicio maximizado y conserva 70 × 18 como tamaño restaurado. Windows ofrece Maximize/Restore (Ctrl+F), Move (Ctrl+L), Resize (Ctrl+E) y Minimize (Ctrl+N). Si también hay sesiones, un separador no seleccionable las distingue de las acciones. Ctrl+Z queda reservado para Deshacer. Las flechas ajustan el contorno, Enter confirma y Esc cancela. La geometría y el desplazamiento se conservan al minimizar. KRNL_WINDOW_SET acepta tamaño interior, límites y estado inicial normal, maximizado o minimizado. KRNL_WINDOW_INFO devuelve la vista y su origen. El área útil no debe superar 79 × 21. Con dos bordes laterales en 80 columnas quedan 78 × 21 celdas. SHELL y las utilidades reservan $B000–$BFFF del banco 1 para compartir la consola.

La barra del escritorio muestra Desktop, Applications, Windows y Help. Help siempre es el último menú del escritorio y de los CMDP. Separar los títulos con dos espacios y alinear F7 Menu a la derecha. El escritorio y todos los CMDP comparten Help → About DESK-OS, con la versión y el crédito «Made by Crazy Retro Boy». En los CMDP, [=] sin etiqueta sustituye a Desktop. Windows permanece disponible aun sin ventanas. Mostrar F7 Menu como único atajo en la barra superior. Reservar la barra de estado para información sin atajos. Las utilidades conservan las barras del Shell. Izquierda y derecha recorren la barra en ambos sentidos. Arriba y abajo recorren las opciones y cambian de página al cruzar el límite. Windows reúne las ventanas y sesiones. Los títulos se resaltan en la barra sin repetirse en los desplegables. Applications solo aparece con el escritorio activo. Escanear .cmd y .prg de BASIC solo al iniciar el escritorio por primera vez y al cambiar de unidad activa. Reutilizar la lista al volver de una aplicación, reabrir el menú o cambiar de página. Mostrar hasta 16 entradas por página. A–D y M cambian de unidad. Al sustituir un disco en la misma unidad, seleccionar otra unidad y volver. F5 no tiene función en el escritorio. Cerrar el directorio antes de ejecutar y validar la cabecera al cargar. Mantener visible la pantalla anterior durante la carga e informar del progreso y los errores en la barra de estado.

## Referencia histórica del prototipo 0.5

[English guidelines](lineamientos-desk-os.md) · [README de trabajo](../README.md)

Documento de continuidad del proyecto. Integra los lineamientos del repositorio con las decisiones de diseño de las conversaciones de trabajo. El intérprete se identifica como **DESK-OS 0.5**. Las secciones de arquitectura describen el diseño acordado y los contratos del prototipo se documentan con el código como referencia. El orden de evolución al final es una propuesta.

## Diseño acordado para la próxima etapa

### Validación en una C128 real

Se probó DESK-OS en una C128 real con una 1541 Ultimate II+ emulando una 1571. La prueba de la configuración 1571 se completó satisfactoriamente. Quedan ajustes de asignación de teclas a medida que se reproduzcan los problemas. El swap funciona en hardware real. Queda para más adelante medir y revisar su velocidad con una REU.

### Volumen privado M: y sesiones de Bank 1

El kernel abre un menú centrado con `Alt+Tab` desde el intérprete o desde
el bucle principal de teclado de `EDIT`. `Ctrl+Y` sirve como alternativa en
VICE. El menú ofrece las sesiones suspendidas y, desde `EDIT` o `COMPOSE`, la opción
**Interprete**. Esc vuelve al contexto activo. El intercambio comienza al
seleccionar un destino.

Al cancelar el menú de sesiones con Esc, el intérprete conserva el texto en edición y la posición del cursor. Reanudar la sesión en Windows y cerrar la ventana activa con [X] o Ctrl+W.

- `M:` es un volumen privado del kernel. La suspensión requiere memoria expandida compatible y un volumen montado. Si falta el volumen, el kernel muestra el motivo en un diálogo.
- El intercambio usa el controlador de la expansión detectada. El guardado y la carga de sesiones muestran un cuadro de estado con ambas expansiones. GeoRAM actualiza la barra durante la transferencia. Los `.swp` usan la raíz del ejecutable y un índice, por ejemplo `compose0.swp`. Cada `.swp` ocupa bloques de 512 bytes que el gestor libera al reanudar. Si falla el guardado, se puede volver a la aplicación activa.
- El archivo guarda la longitud declarada por el CMDP, los bytes de Bank 1 desde `$1000` hasta cubrir esa longitud y el contexto de ejecución. El contexto incluye la página cero de CC65, la pila del procesador, el mapa MMU y la unidad de la aplicación. El gestor verifica el CRC antes de restaurar y `EDIT` repinta la pantalla completa al reanudar.
- El cargador cierra su canal antes de transferir el control al CMDP. El gestor bloquea el cambio de sesión si hay un archivo abierto en `M:` o un canal de disco IEC en la tabla de archivos lógicos del KERNAL.
- `EXIT` cierra el intérprete. Power off lista las sesiones suspendidas y pide confirmación. N o Esc cancela.
- Si la memoria expandida conserva el volumen al reiniciar, el arranque anuncia las sesiones cuya cabecera coincide con la ABI, el tamaño de contexto, el idioma y el identificador de compilación. La reanudación comprueba además el CRC y el contexto antes de transferir el control. El swap ya se probó en hardware real. La recuperación de sesiones tras reiniciar se verificó satisfactoriamente en una C128 real con la persistencia de REU de la 1541 Ultimate II+. NeoRAM Remix usa el controlador GeoRAM.

## Plataforma y arranque del prototipo actual

- Desarrollar para Commodore 128 en modo nativo, con CC65 (`-t c128`), C para el intérprete y ca65 para el arranque de aplicaciones. La consola usa el VDC de 80 columnas y las rutinas de pantalla, teclado y disco de CC65/KERNAL.
- El artefacto principal es `build/desk-os.d71` para la 1571 del dispositivo 8. `build.ps1` empaqueta `boot`, `kernel`, `shell`, `ramprobe`, `reu.drv`, `geo.drv`, `hello.cmd`, `mem.cmd`, `copy.cmd`, `chkdsk.cmd`, `help.cmd`, `run128.cmd`, `run64.cmd`, `control.cmd`, `edit.cmd`, `compose.cmd` y `play.cmd` con `c1541`. `tools/make-boot-sector.ps1` instala y reserva la pista 1, sector 0. El sector carga `BOOT` mediante el KERNAL y salta a `$B380`. `BOOT` muestra en el VDC un logo cian centrado con caracteres PETSCII de medio bloque y una barra centrada de 46 caracteres en la línea 22, con ocho colores en tramos de tres caracteres, en orden blanco, gris claro, gris oscuro, azul claro, azul oscuro, rojo claro, rojo oscuro y amarillo. Carga `KERNEL` en `$1400`. El kernel invoca al cargador para leer el primer `SHELL` sin interrumpir la animación. El arranque prescinde de BASIC 7.0.
- La MMU deja visible la RAM en `$4000–$BFFF` y conserva el KERNAL, el editor de pantalla y la E/S. DESK-OS selecciona el VDC de 80 columnas, desactiva la salida de 40 columnas y activa el modo de 2 MHz.
- Los lanzadores usan dos unidades 1571 y el segundo SID en `$D420`. `run-vice` desactiva ambas expansiones. Las variantes `-reu` y `-georam` habilitan la expansión correspondiente. `boot.cmd` arranca con el lanzador normal.

En Windows, los lanzadores `build.cmd`, `run-vice.cmd`, `download-changes.cmd` y `upload-changes.cmd` se pueden invocar desde PowerShell. Llaman al script correspondiente con `-NoProfile -ExecutionPolicy Bypass` para ese proceso.

## Consola y discos

| Entrada | Contrato actual |
| --- | --- |
| `A:`, `B:`, `C:`, `D:` | Seleccionan los dispositivos IEC 8, 9, 10 y 11. La consola inicia en `DESK-OS A:>`. |
| `DIR [unidad:][patrón] [/B] [/W] [/P]` | Lista otra unidad sin seleccionarla y admite filtros. `/B` muestra nombres, `/W` columnas y `/P` pagina. En el listado detallado, IEC y M: comparten columnas de bloques, KiB entre paréntesis y alineados a la derecha, tipo y nombre. IEC calcula 254 bytes útiles por bloque. M: muestra los bloques de 512 bytes asignados y el tamaño real en KiB. |
| `RUN nombre` o `nombre` | Busca un nombre sin extensión como `.bat`, luego `.cmd` y finalmente `.prg` en la unidad indicada. Un PRG con cabecera de DESK-OS BASIC se ejecuta mediante BASRUN. Los argumentos conservan sus caracteres originales. |
| `[unidad:]nombre[.cmd\|.prg]` | Los comandos internos tienen prioridad. El prefijo selecciona la unidad del ejecutable y conserva la unidad activa. |
| `HELP` o tecla HELP | Carga `help.cmd` desde la unidad 8. La aplicación en el banco 1 explica los comandos de la consola. |
| `CLS` | Limpia la pantalla y vuelve al prompt en la esquina superior izquierda. |
| F3 | Recupera la última línea enviada desde el intérprete para editarla antes de pulsar Enter. El historial se conserva al volver de una aplicación. |
| `VER` | Muestra la versión. |
| `EXIT` | Enumera las sesiones suspendidas y pide confirmación si las hay. Después indica que se puede apagar. |
| `M:` | Selecciona el volumen de memoria expandida montado. |
| `FORMAT M: [/F]` | Inicializa el volumen tras pedir confirmación. `/F` permite reformatear un volumen montado y borrar sus archivos y sesiones suspendidas. |
| `COPY origen [destino]` | Copia PRG, SEQ o USR usando la unidad activa cuando se omite. Si el destino solo indica unidad, conserva el nombre de origen. Mantiene los destinos existentes. |
| `CHKDSK unidad:` | Mantenimiento de disco desde el banco 1. Acepta `A:` a `D:`, `M:` montada y `.` o `.:` para la unidad activa. Devuelve error si la revisión queda incompleta o persisten errores de lectura. |
| `REN origen destino` | Renombra dentro de la misma unidad, con patrones como `REN M:*.txt *.bak`. |
| `DEL [unidad:]patrón [/P]` | Borra los archivos seleccionados. `ERASE` es un alias. `/P` pide confirmación individual. `*` y `*.*` piden confirmación general. |
| `STATUS` | Muestra el último código de salida CMDP. |

`.` identifica la unidad activa donde se acepta una unidad sola. Por ejemplo, `dir .` lista esa unidad y `copy b:tema.mus .` copia el archivo allí con el mismo nombre. Usá `.:nombre` para indicar un archivo o patrón en la unidad activa.

Los patrones de archivo admiten `*` y `?`. `COPY`, `REN` y `DEL` enumeran los nombres coincidentes y cierran el canal de directorio antes de operar sobre ellos. La comparación de comandos ignora diferencias entre las letras ASCII minúsculas y mayúsculas. Mantener el flujo de vuelta al prompt tras cada operación, incluidos los errores de disco o formato. Conservar el tratamiento PETSCII al imprimir nombres del disco y `\r\n` en las salidas de la consola.

## Arquitectura de memoria y servicios del kernel

El **kernel de DESK-OS reside en Bank 0**. Carga el binario independiente `shell` desde la unidad 8. El intérprete lee y presenta comandos mediante la ABI 1. Le entrega al kernel las solicitudes de ejecución y devuelve el control antes de que arranque un CMDP. La unidad activa y el último código de salida quedan en el kernel.

Cada CMDP se ejecuta en el banco 1. El intérprete se carga al arrancar y permanece en el banco 0. M: comparte su espacio entre archivos y sesiones.

La ABI sigue en versión 1. Recompilar juntos el kernel, el intérprete y los CMDP cuando cambie el contrato. Cada programa que usa TUI enlaza estáticamente los módulos que necesita de `src/lib/`. Su código y datos se cargan y se intercambian con el CMDP. Los menús leen directamente las definiciones en el banco 1. La biblioteca devuelve el índice elegido o cero al cancelar. Cada grupo debe caber en pantalla.

El kernel conserva las primitivas de consola y su propio selector de sesiones. Alt+Tab funciona desde el intérprete y desde los CMDP que usan el servicio de teclado, aunque carezcan de TUI.

### Bank 1 y la API TUI

| Rango | Uso |
| --- | --- |
| `$0000–$0FFF` | RAM común temporal durante carga y ejecución. El puente empieza en `$0E00` y el buzón en `$0F70`. DESK-OS conserva y restaura la zona de sprites que usa el puente. |
| `$1000–$BFFF` | Ventana de 44 KiB para el CMDP, incluida su pila y sus datos de trabajo. |

La ABI 1 usa un buzón común con un búfer de 128 bytes. El puente guarda la página cero de cc65, cambia al banco 0 y ejecuta el servicio en la pila de C del kernel con IRQ habilitadas. Al volver restaura el contexto y el mapa del CMDP. La ABI ofrece primitivas de consola, teclado, archivos, directorios, memoria expandida, argumentos y solicitudes del intérprete.

La paleta de `src/kernel/deskosk-abi.h` usa texto cian sobre negro y amarillo para menús y cuadros de diálogo. F7 abre Archivo, Edición y Ayuda. HELP y **Ayuda → Ayuda** muestran los atajos en un recuadro amarillo. **Help → About DESK-OS** usa el mismo diálogo del kernel en todos los programas.

`VER` muestra el logo del arranque junto a la versión, el equipo, CPU, VDC y VRAM, capacidad de M: y unidad activa. La paleta queda debajo de los datos y el intérprete recupera el cian al terminar. La versión y el logo se definen en `src/runtime/deskos-branding.h`.

Los CMDP con ventana se cierran con **[X]**. **Ctrl+W** activa el mismo botón. Los menús de aplicación omiten Cerrar y Salir. Si hay cambios sin guardar, se pide confirmación.

Los menús muestran sus opciones dentro de un marco amarillo. Los cuadros de diálogo tienen marco amarillo y título en video reverso a todo el ancho de la primera fila interior. Dejar al menos un espacio entre el texto del título y cada borde lateral. Cuando admiten teclas, las muestran en un pie en video normal con una fila en blanco encima.

`EDIT` ofrece F1/F3 para abrir y guardar, F2/F4 para inicio y fin del documento, F6/F8 para inicio y fin de la fila y Ctrl+U/Ctrl+D para cambiar de página. Tab inserta cuatro espacios. F5 marca el inicio de la selección. El texto entre la marca y el cursor se muestra en video inverso y el resaltado se actualiza al mover el cursor. Esc cancela la selección. Ctrl+C, Ctrl+X y Ctrl+V usan un portapapeles de 512 bytes. El límite del documento es de 28 KiB. Los menús muestran los atajos de sus opciones. Copiar, Cortar y Pegar muestran `Ctrl+C`, `Ctrl+X` y `Ctrl+V`. Dos líneas PETSCII conectadas a ambos bordes delimitan esas opciones en el menú Edición. Guardar como se elige desde Archivo.

### API de disco multicanal

Hay dos canales simultáneos compartidos entre IEC y `M:`. Cada canal conserva su unidad, modo y posición. `EDIT` usa el buzón de la ABI y `COPY` usa las mismas rutinas residentes para abrir el origen y el destino a la vez.

`CHKDSK` ejecuta el `VALIDATE` nativo en discos IEC para reconstruir el BAM y vuelve a reservar la pista 1, sector 0 si contiene un sector de arranque del C128. DOS puede descartar archivos que quedaron abiertos. Después lee los PRG, SEQ y USR con nombres válidos en DESK-OS y compara lo leído con la cantidad de bloques del directorio. Los demás archivos reciben la validación nativa de DOS.

En `M:` montada, `CHKDSK` revisa las entradas del directorio y las cadenas de la FAT. Corta ciclos y cadenas sobrantes, recupera bloques huérfanos y conserva la parte alcanzable de un archivo dañado. Si dos archivos comparten un bloque, lo conserva el primero según el orden del directorio. Los nombres inválidos o duplicados reciben un nombre libre `lost-N.chk`. El kernel descarta la posición de cadena y el puntero de asignación que tenía en caché. La reparación requiere que se pueda montar la cabecera del volumen.

| Operación | Campos de entrada | Resultado |
| --- | --- | --- |
| `KRNL_DISK_READ_OPEN`, `KRNL_DISK_WRITE_OPEN` | Unidad en `y` (0 para `M:`, 8 a 11 para IEC), tipo PRG, SEQ o USR en `style` y nombre terminado en NUL en `data`. | `x` contiene el identificador del canal, 1 o 2. Si falla, `x` vale 0 y `result` indica el error. |
| `KRNL_DISK_READ` | Identificador en `x` y cantidad solicitada en `count`, hasta 128 bytes. | Los bytes se devuelven en `data`. `result` indica cuántos se leyeron, 0 al terminar o `KRNL_DISK_ERROR` si falla. |
| `KRNL_DISK_WRITE` | Identificador en `x`, cantidad en `count` y bytes en `data`. | `result` vale 0 si se escribieron todos los bytes. |
| `KRNL_DISK_CLOSE` | Identificador en `x`. Usar `count = 0` para completar la escritura o un valor distinto de cero para abortarla. | Libera el canal. En `M:`, una escritura abortada queda sin publicar. En IEC, el cierre puede dejar un archivo parcial y el programa que abrió el destino se ocupa de limpiarlo. |

El gestor bloquea el intercambio de sesiones mientras haya un canal de la API abierto o un canal de disco IEC registrado por el KERNAL.

### Regla general de los diálogos de archivo

Los nombres de archivo distinguen mayúsculas de minúsculas. DESK-OS usa minúsculas en los nombres que genera y conserva las mayúsculas que escribe el operador. Cada nombre admite hasta 16 caracteres PETSCII y solo puede contener letras de A a Z, dígitos, guiones y guiones bajos. Un único punto opcional separa el nombre de la extensión, con texto a ambos lados. Los espacios y las comillas se rechazan. En `RUN` y al ejecutar un CMDP por su nombre, el primer espacio separa el nombre del programa de sus argumentos. Si se omite la extensión, se agrega `.cmd` en minúsculas.

Hasta nuevo aviso, en todo DESK-OS, Enter con el nombre vacío abre el selector de la unidad activa, filtrado al tipo que corresponda a la operación. Las flechas arriba y abajo recorren la lista y Enter elige el archivo. Esc cancela desde el campo de nombre, el selector o un diálogo de confirmación. Un nombre ya escrito o sugerido se acepta con Enter. El editor utiliza el selector de la biblioteca TUI con el filtro SEQ. Al elegir un archivo distinto del actual como destino de guardado, el editor pide confirmar su reemplazo.

El editor lee archivos SEQ de la unidad elegida, acepta finales CR, LF o CRLF y guarda en PETSCII con final CR. El límite de 28 KiB se aplica después de normalizar los saltos de línea. El diálogo de guardado propone el nombre y la unidad del documento. En EDIT y COMPOSE, F2 recorre las unidades disponibles y F1 lista los archivos de la unidad elegida. Enter con el nombre vacío también abre la lista. Los diálogos de apertura y guardado usan la barra multicolor compartida. Al recibir un nombre por parámetro o en los diálogos de apertura y guardado, `EDIT` agrega `.txt` si el nombre carece de extensión. El nombre completo debe caber en 16 caracteres. Las extensiones explícitas y los nombres elegidos en el selector se conservan. Para reemplazarlo, el editor escribe y cierra `deskos-edit.tmp`, conserva el original como `deskos-edit.bak` durante el cambio de nombre y limpia el respaldo después de confirmar la operación. La unidad debe tener espacio para el temporal. El editor redibuja solo los caracteres que cambiaron y, en las ediciones que conservan el ajuste de línea, evita recorrer todo el documento visible.

## Aplicaciones externas

### Filosofía de uso de la memoria

`src/deskos.c` conserva el estado del intérprete, incluida la unidad activa, mientras `RUN` presta a una aplicación una zona temporal de RAM. El cargador lee primero la cabecera, comprueba los requisitos y copia el ejecutable directamente a su dirección de enlace. Cierra los canales antes de llamar a la entrada del programa. La ejecución es síncrona para el kernel, que vuelve a invocar el intérprete cuando la aplicación retorna. Cada binario se enlaza para su ubicación y el formato actual carece de un mecanismo de reubicación. La bandera declara compatibilidad y no modifica las direcciones del binario.

### Música SID y karaoke

`COMPOSE` se ejecuta en el banco 1 y `PLAY` también se ejecuta en el banco 1. Ambos enlazan el mismo motor y usan la ABI del kernel para pantalla, teclado y archivos. `KRNL_KEY_POLL` lee una tecla sin bloquear durante la reproducción. El motor usa el raster del VIC para temporizar las filas y ajusta el cálculo al reloj PAL o NTSC. Mono usa `$D400`. La reproducción estéreo requiere elegir la dirección del segundo SID y asigna tres pistas a cada chip.

COMPOSE escribe PRG en el formato histórico. `.mus` y `.str` guardan tres voces cada uno, con dirección de carga, longitudes de voz y comandos SIDPlayer. `.wds` guarda texto PETSCII sincronizado con los comandos de letra del `.mus`. El importador histórico adapta la música a la grilla del tracker. COMPOSE dispone de 512 filas y un búfer de 12,75 KiB para los tres archivos. Si el tema excede la grilla, importa las primeras 512 filas y reproduce el original con F5 hasta que se edite. PLAY admite hasta 33 KiB. El decodificador implementa parte de los comandos históricos y el importador de grilla simplifica el timbre. Quedan pendientes la equivalencia de audio con Enhanced Sidplayer y el WDS gráfico.

F7 abre los menús de COMPOSE. Se mantienen los atajos análogos de EDIT y se reservan los mensajes y el nombre para la barra de estado. PLAY muestra barras de actividad con un color distinto por voz y una línea de karaoke. PLAY aloja su código, estado de reproducción y búfer de música en la ventana CMDP del banco 1. La cabecera CMDP activa el bit `$04` para que el kernel conserve la salida de la consola al volver. Ver el [manual de COMPOSE y PLAY](compose-play.md).

En VICE se comprobaron la importación a la grilla, la escritura del conjunto `.mus`/`.str`/`.wds`, la reproducción de la exportación, y las barras y la letra al reproducir con dos SID.

### Compilador y ejecutor de BASIC

Un prefijo como `A:` en `A:COMPOSE musica` selecciona la unidad del ejecutable y conserva la unidad activa para sus argumentos. `RUN` reconoce la cabecera completa de p-code y delega la ejecución a `BASRUN` del disco del sistema. En `RUN nombre` la extensión `.cmd` tiene prioridad y `.prg` sirve como alternativa.

`BASIC` se construye a partir del código de EDIT con un búfer de fuente de 9 KiB. El compilador lee directamente el búfer del editor y resuelve los destinos de salto antes de publicar el programa. Las fuentes son archivos SEQ con extensión `.bas`. El resultado es un archivo PRG con dirección de carga, cabecera de p-code versionada e instrucciones compiladas. `BASRUN` carga hasta 8 KiB y ejecuta el p-code con pilas propias para operandos y retornos. Los dos comandos se ejecutan por separado en el banco 1 y usan los servicios residentes de consola, teclado y disco por la ABI del kernel.

`BASIC` también puede ejecutar el contenido actual desde el menú Run después de compilarlo y guardar el PRG. El editor y `BASRUN` comparten la máquina de p-code. Dentro del editor, la compilación y la ejecución reutilizan la misma memoria del banco 1 para las etiquetas de salto y hasta siete arreglos. El búfer de código fuente permite volver al punto de edición. Los discos incluyen las fuentes de los juegos originales `circuit.bas` y `sky-arc.bas`. Consulta el [manual de BASIC](basic.md).

### Lotes y ejecución nativa

El intérprete ejecuta archivos SEQ con extensión `.bat`. Admite `ECHO`, `@`, `REM`, `GOTO`, `IF [NOT]` con `ERRORLEVEL`, `EXIST` o comparación de texto, `CALL`, `SHIFT`, `PAUSE` y `%0` a `%9`. El kernel conserva los estados del lote mientras el intérprete cede el control. Cada línea admite 79 caracteres y la profundidad máxima es de tres lotes activos. El canal se cierra antes de ejecutar cada comando. En VICE se verificó un lote que alterna CMDP de ambos bancos, comprueba sus códigos de salida y vuelve de un `CALL`, en inglés y español. `FOR`, las tuberías y la redirección quedan por implementar.

`RUN128` y `RUN64` validan el PRG en una unidad IEC A: a D: y pasan por la comprobación de sesiones de `EXIT`. `RUN128` restaura el entorno nativo con BASIC 7 y 1 MHz. `RUN64` usa el cambio de modo del KERNAL, inicializa el entorno C64 y continúa en BASIC V2 o entrega el control al programa en código máquina. Ambos aceptan `BASIC` o una dirección decimal opcional. Por defecto, las cabeceras `$1C01` y `$0801` se tratan como BASIC en sus modos respectivos. En VICE se verificaron BASIC, código máquina en IEC 9 y la cancelación con una sesión suspendida para ambos comandos. En una C128 real, el usuario confirmó que `RUN64` funciona para el uso previsto. La prueba de `RUN128` en hardware real sigue pendiente.

Solo `RUN128` y `RUN64` usan las reglas de nombres literales de CBM DOS para abrir PRG nativos. Admiten espacios y otros caracteres PETSCII válidos, con un máximo de 16 caracteres. Las comillas delimitan el nombre y la unidad va por fuera, como en `RUN64 B:"mi juego!.prg"`. El analizador rechaza `"`, `*`, `?`, `:` y `,`, y también un `$` inicial porque solicita el directorio. Un `$` dentro del nombre sí se admite. `RUN`, la ejecución implícita de CMDP, el editor y los demás comandos mantienen las reglas generales de DESK-OS. Queda por verificar de extremo a extremo el arranque de PRG con esos nombres en ambos comandos.

Elegir el intérprete desde un archivo de configuración queda como ampliación.

`src/apps/hello.c` obtiene los argumentos con `KRNL_ARGS`, escribe con `utility_write` y devuelve el control al Shell.

El runtime del intérprete (`src/runtime/deskos-app-crt0.s`) selecciona el mapa CC65 de Bank 0, guarda la página cero usada por CC65 e inicializa la BSS y su propia pila de C antes de llamar a `main`. Al salir, restaura esa porción de página cero (incluido el puntero a la pila de C del kernel), el puntero de la pila del procesador, `INIT_STATUS` y el mapa MMU. Escribe el valor de salida en `STATUS` y vuelve con `RTS`. El kernel conserva el resultado y el intérprete lo muestra con `STATUS`. Es un contrato de ejecución cooperativa de código nativo. La página cero se reutiliza por turnos, la pila de C de la aplicación tiene su propio espacio y la pila del procesador conserva la cadena de llamadas.

### Mapa efectivo y límites de Bank 0

BOOT ejecuta `ramprobe` en la dirección del intérprete. El detector comprueba REU y GeoRAM y restaura los bytes usados en la prueba. BOOT carga el controlador que corresponde en `$1300–$13FF`. MEM muestra los 256 bytes de esa reserva aun sin expansión. El intérprete ocupa después la zona del detector. GeoRAM transfiere por la ventana en `$DE00` con selectores en `$DFFE` y `$DFFF`.

| Rango | Uso |
| --- | --- |
| `$0002–$001B` | Página cero de cc65. |
| `$0400–$05F6` | Respaldo del área común en memoria del VIC-II. |
| `$1300–$13FF` | Ventana para el controlador opcional de M:. |
| Desde `$1400` hasta el fin de la BSS | Kernel residente. |
| Después de la BSS | Intérprete de 17 KiB, historial de 80 bytes y pila de C del kernel, en ese orden. |
| Después de la pila hasta `$BFFF` | Un solo tramo de RAM sin asignar, incluido el espacio que libera BOOT. |

La compilación lee las etiquetas del kernel para ubicar el detector y el intérprete y generar el mapa de MEM. Para cada CMDP, `__APP_STACK_TOP__` determina la reserva de RAM dentro de `$1000–$BFFF` del banco 1.

MEM separa los bancos con una línea y muestra la RAM común del banco 0 aparte del total del banco 1. Cuando se llena la pantalla, Enter continúa y Esc vuelve al intérprete. En VICE se verificó que el tramo libre termina en `$BFFF` en ambas ediciones. La RAM de color se informa por separado.

### Estado confirmado de M: y memoria

El arranque informa la VRAM del VDC y la capacidad de la memoria expandida. `M:` usa el formato v3, con directorio, tabla de asignación y bloques encadenados de 512 bytes. Los archivos y las sesiones comparten la misma asignación. Un archivo puede tener hasta 65.535 bytes. `DIR` muestra los tamaños lógicos y los totales de espacio asignado y libre. Las REU de 128 KiB y 16 MiB tienen 126,5 KiB y 16.312 KiB útiles, respectivamente. El volumen anterior se inicializa con `FORMAT M:`.

### Cabecera CMDP v1

La cabecera ocupa 16 bytes, seguida por el ejecutable crudo sin dirección PRG ni stub BASIC. Los campos de dos bytes se guardan en orden little-endian.

Comparar la firma como bytes fijos. Los literales de caracteres de CC65 para C128 pueden tener valores PETSCII distintos de los bytes binarios de la cabecera. Mantener en minúsculas los nombres grabados en la imagen y conservar el nombre recibido por `RUN`.

| Offset hexadecimal | Campo | Comportamiento actual |
| --- | --- | --- |
| `00–03` | Firma | Bytes `43 4D 44 50` (`CMDP`). |
| `04` | Versión del formato | `01`. |
| `05` | Banco y consola | `02` aplicación, `06` aplicación que conserva su salida, `0A` utilidad del Shell. Todas usan el banco 1. |
| `06–07` | Dirección de carga | `$1000` en el banco 1. |
| `08–09` | Desplazamiento de entrada | Relativo a la dirección de carga. El empaquetador escribe cero. El cargador exige que esté dentro del contenido. |
| `0A–0B` | Tamaño del ejecutable en disco | Cantidad de bytes que se leen y se copian a partir de la dirección de carga. |
| `0C` | Versión de API solicitada | El cargador exige `1` en ambos bancos. Recompilar los CMDP al cambiar la interfaz durante el desarrollo. |
| `0D–0E` | Reserva total en RAM | Bytes contiguos desde la dirección de carga, incluidos código, datos, BSS, pila y memoria de trabajo. Debe cubrir el ejecutable y caber en los 44 KiB del banco 1. |
| `0F` | Idioma del CMDP | `0` neutral, `1` inglés. El cargador exige el idioma activo o neutral. |

La pila de C usa `$0400` bytes por defecto dentro de la ventana declarada. El swap copia y restaura el rango declarado de Bank 1. Los ejecutables con cabeceras anteriores se recompilan y las sesiones con el formato anterior de `.swp` quedan incompatibles.

## Material de referencia del repositorio

- `examples/` contiene demostraciones independientes en C y sus `.prg` de VDC. `lorem128` y `vdc_real_40_columns` ensayan 40 columnas con el VDC. `spotlight128` desplaza una vista de 40 columnas. `vdc_blink`, `vdc_blink2` y `vdc_random_art` trabajan con atributos y VRAM. `mandala128` genera patrones de texto. Los `.bat` disponibles compilan ejemplos individuales.
- [`examples/example.c`](../examples/example.c) es una demostración en C de la consola VDC de 80 columnas. Se puede compilar por separado con `cl65 -t c128 -O -o example-vdc.prg examples/example.c`.
- `examples/` conserva material de referencia en programas `.prg`, imágenes de disco y archivos comprimidos. Entre los binarios está [`examples/KeystoneKapers.prg`](../examples/KeystoneKapers.prg).
- `examples/crazy-lander/`, `examples/lander-c128/` y `examples/quad/` se compilan por separado. `examples/common/` contiene rutinas de texto VDC para los ejemplos. El build de DESK-OS toma sus fuentes de `src/`.
- `examples/c128 bootsect.7z` contiene `bootsect.128`, de 256 bytes. El proceso de compilación genera su propio sector.
- `LICENSE` contiene la licencia GNU GPL v3 del repositorio. `.gitignore` excluye `build/` y los `.o`. Los scripts requieren la rama local `main` y sincronizan exclusivamente con `origin/main`. `download-changes.cmd` descarga y aplica los cambios con rebase. `upload-changes.cmd "Mensaje"` agrega todos los cambios, crea un commit si corresponde y publica la rama sin forzar.

## Historial de trabajo

1. Los commits `3c6e15a` y `aa08ad1` establecieron el arranque desde D64, la consola VDC de 80 columnas y la ejecución de aplicaciones externas CMDP. `92c5b9b` consolidó los fuentes del repositorio.
2. Se confirmó la arquitectura del proyecto. El kernel y el intérprete quedan residentes en Bank 0. Las aplicaciones pequeñas usan una reserva temporal en Bank 0 y las grandes usarán Bank 1. Ambos bancos deben poder llamar a la misma API del kernel. `RUN` ejecuta una aplicación por vez y retoma el intérprete al terminar.
3. Se detectó un solapamiento entre la ventana CMDP inicial y la pila de C del intérprete. Al probar `mem.cmd` en VICE también se encontró que la primera reserva de pila de la aplicación quedaba bajo ROM con el mapa activo de CC65. El mapa actual coloca las dos pilas en RAM visible, en reservas distintas.
4. Se incorporó `mem.cmd`, generado a partir del mapa de enlace de `boot.prg`. Muestra los rangos inclusivos, el tamaño en KiB de cada segmento, el total asignado y la RAM libre sin asignar dentro del mapa de DESK-OS.
5. Se corrigió la cabecera de `DIR` para mostrar el nombre, el ID y el tipo DOS. En VICE se verificó `"desk-os" co 2a`, junto con el listado de archivos.
6. Se amplió el área CMDP a 24 KiB (`$5000–$AFFF`). Se recompilaron `hello.cmd` y `mem.cmd` para la nueva dirección. La pila CMDP quedó en `$B000–$B7FF` y la del intérprete en `$B800–$BFFF`. En VICE ambas aplicaciones se ejecutaron y volvieron al prompt. El último listado revisado mostró 36,44 KiB asignados y 4,70 KiB libres para ampliar DESK-OS (`$3D32–$4FFF`). Estas cifras se recalculan en cada compilación.
7. Se añadió `edit.cmd` como primer programa de Bank 1, junto con el puente MMU y los servicios TUI residentes. En VICE se abrió un SEQ de 33.792 bytes, se añadió un carácter al final y se verificaron los 33.793 bytes de la copia guardada. Al salir, el intérprete retomó el control y `dir` mostró ambos archivos.
8. Se adoptó el color de texto del arranque de BASIC 7.0 en el VDC, se agregaron bordes simples y menús desplegables, y se movió el nombre del documento a la barra de estado. El guardado propone el nombre actual y usa un temporal y un respaldo al reemplazar un archivo. Se redujo el redibujado al editar.
9. Se amplió el área de edición a las 80 columnas del VDC y a 21 filas visibles, desde la primera fila debajo del menú. Las líneas largas se ajustan visualmente a la siguiente fila sin agregar un salto al archivo.
10. F7 abre el menú. **Archivo → Nuevo** vuelve a un documento en blanco y sin nombre. **[X]** cierra la ventana. Ambas opciones piden confirmación si hay cambios sin guardar.
11. El intérprete conserva `RUN` y permite iniciar un CMDP escribiendo solo su nombre, con o sin `.cmd`. Los comandos internos tienen prioridad.
12. Se incorporó un selector de archivos reutilizable en el kernel. El editor lista los SEQ de la unidad activa cuando se presiona Enter con el nombre vacío. Se adoptó esta regla para los futuros diálogos de archivo de DESK-OS y se actualizó el resumen ejecutivo del README.

13. Se verificaron en VICE el autoboot D71 con una 1571, el prompt en VDC a 2 MHz, la carga de HELLO, MEM y EDIT y el aviso de apagado de EXIT. MEM informa ambos bancos con los dos totales en una fila por banco. DIR muestra los KiB por archivo y los totales utilizado y libre. El intérprete omite los avisos de ejecución y finalización al lanzar un CMDP.

14. Se separó el intérprete por ABI 1, se unificaron las ventanas CMDP y se agregó la reserva de RAM declarada a la cabecera v1. El swap guarda ese rango y se probó en VICE con texto sin guardar.
15. `M:` pasó a bloques de 512 bytes. En una REU de 128 KiB se probaron diez archivos y una sesión suspendida. También se verificó la capacidad útil de 16 MiB y la recuperación de bloques con `DEL`.
16. Se incorporaron patrones y opciones a `COPY`, `REN`, `DEL` y `DIR`. Se verificaron en VICE los atajos de edición y navegación, el portapapeles, los cuadros de Ayuda y Acerca de, y las tres pantallas de `HELP`.

17. Se retiró la edición en español. Solo se traducen los lineamientos.

18. Se amplió la ventana de Bank 1 a 44 KiB y la de Bank 0 a 17,25 KiB, con inicio alineado a página en `$7300`. En VICE se abrió y reanudó un documento de 31 KiB, se comprobó el nuevo mapa de Bank 0 en `MEM` y se verificó el video inverso de la selección de `EDIT`.

18. Se separaron `BOOT`, `KERNEL` y `SHELL`. En VICE se comprobó el logo, el avance de la barra hasta cargar el intérprete y el sondeo de IEC 8–11. El arranque muestra la VRAM de 16 o 64 KB y la REU en KB por debajo de 1 MB o en MB a partir de 1 MB. También se verificó la alineación de `DIR` en IEC y M:.

## Idiomas de DESK-OS

- DESK-OS se distribuye únicamente en inglés. Solo los lineamientos se mantienen en inglés y español para comodidad del autor.
- La interfaz, las ayudas, el README y los manuales se escriben en inglés. Los textos están en `src/locale/en.h` y `src/locale/help-en.h`.
- `build.cmd` genera `build/desk-os.d71` y `build/music.d71`.
- El cargador admite programas CMDP en inglés o neutrales.

## Retomar el proyecto en otra máquina

Mantener sincronizadas las dos versiones de los lineamientos. Registrar las decisiones, el estado comprobado y el siguiente paso.

Usar este documento versionado para trasladar el contexto entre máquinas. En la otra máquina, clonar el repositorio o actualizar la copia existente con `git pull --ff-only origin main` desde `main`. Abrir esa carpeta en Codex y empezar con este mensaje:

> Lee `doc/lineamientos-desk-os-es.md` y usa su historial como contexto. Revisa el estado del repositorio y retomemos DESK-OS desde allí.

La imagen D71 y los demás resultados compilados se regeneran con `build.ps1`, porque `build/` está excluido de Git. Con las rutas predeterminadas de la máquina actual se usa:

```powershell
.\build.ps1
.\run-vice.ps1
```

Adaptar las rutas a la instalación de cada equipo. Para comprobar la compilación, usar `DIR`, `HELP`, `MEM` y `BASIC circuit.bas`. Compilar el ejemplo, salir de BASIC y ejecutar `circuit` desde el prompt o desde un lote SEQ. Probar `PLAY B:canon-in-d D420` con el disco musical montado en B:. Escribir los nombres como figuran en el disco. La ejecución de PRG admite ambas grafías PETSCII de las letras.

## Estado de la publicación del 7 de diciembre de 2026

- BASIC y BASRUN se ejecutan en el banco 1. BASIC comparte el editor de código de EDIT y guarda p-code versionado en PRG. En el menú **Run**, Compilar y Ejecutar usan el mismo flujo de guardado. BASIC reemplaza un PRG existente después de escribir el nuevo y, al cerrar un aviso de compilación, lleva el cursor a la línea con error. Los discos del sistema incluyen los ejemplos originales `circuit.bas` y `sky-arc.bas`.
- El intérprete busca los nombres sin extensión como `.bat`, `.cmd` y `.prg`. Un prefijo como `A:COMPOSE` conserva la unidad activa y los PRG de BASIC se ejecutan mediante BASRUN. RUN128 y RUN64 siguen lanzando programas nativos. DEL muestra cada nombre coincidente y su resultado. La etiqueta de M: es **Expanded Memory**.
- HELP tiene siete páginas temáticas en ambos idiomas. PLAY pasó al banco 1 con un búfer de 33 KiB y conserva la salida al volver. Se verificaron en VICE las barras mono y estéreo, la compilación y ejecución de BASIC, la continuación de lotes, los prefijos de unidad, el borrado con comodines y la navegación de HELP.
- Queda pendiente probar RUN128 en una C128 real, verificar de extremo a extremo los nombres nativos entre comillas, comparar la temporización y modulación del SID con reproductores históricos y definir el préstamo de recursos entre bancos.

## Versionado del prototipo

Los componentes de DESK-OS se mantienen como un conjunto de la misma versión. DESK-OS no da soporte a la retrocompatibilidad entre versiones de sus componentes. La ABI, las cabeceras CMDP, los controladores y los formatos internos, incluidas las sesiones de swap, pueden cambiar sin incorporar adaptadores ni rutas de migración.

Para ejecutar, adaptar o consultar un componente de una versión anterior, usar el release correspondiente y su código fuente. [Releases de DESK-OS en GitHub](https://github.com/odflor/deskos/releases)

**DESK-OS 0.5** es un prototipo. La versión del prototipo identifica al siguiente conjunto de componentes.

- El kernel de DESK-OS.
- La ABI entre el kernel y las aplicaciones.
- El formato del disco M:.
- Las cabeceras de los ejecutables CMDP.
- Las cabeceras de los programas compilados de DESK-OS BASIC.

La numeración de la ABI y de los formatos sigue su propio contrato.

## DESK-OS 0.5 y pendientes

- La versión 0.5 incluye CHKDSK para IEC y M:, los controladores opcionales de REU y GeoRAM y los tres lanzadores de VICE. DESK-OS arranca sin cargar controladores de expansión cuando no responde hardware compatible.
- En VICE se verificaron el controlador elegido por cada lanzador, el formato de M:, la copia de ida y vuelta de un archivo comprobada por hash y CHKDSK en ambas expansiones emuladas. Sigue pendiente la prueba física con NeoRAM Remix.
- Los lanzadores GeoRAM usan 4 MiB por defecto y los de REU usan 16 MiB. Ambos montan el disco musical en B: y habilitan el segundo SID en `$D420`.
- VICE verificó F7 y la recuperación de un documento sin guardar mediante Alt+Tab con la TUI enlazada estáticamente.
- CLR/HOME salta al inicio en EDIT, BASIC y COMPOSE. Ctrl+U y Ctrl+D aparecen en los tres menús. COMPOSE permite saltar de página entre patrones. En EDIT y BASIC, Marcar F5 encabeza el grupo de Copiar, Cortar y Pegar.
- En BASIC, Ctrl+R compila, guarda y ejecuta inmediatamente si se generó el PRG. Ctrl+B conserva el aviso de éxito. `PRINT` vuelve a la columna 0 al cambiar de fila. Un punto y coma al final conserva la posición para la próxima impresión.
- El [manual ilustrado](DESK-OS_0.5_User_Manual.pdf) se mantiene en inglés con su fuente HTML y capturas de VICE.

### Orden de evolución propuesto

1. Corregir las asignaciones de teclas que presenten problemas en la C128 real.
2. Evaluar qué otras funciones podrían enlazarse como bibliotecas de CMDP.
3. Probar los lotes con más aplicaciones de banco 1 antes de optimizarlos.
4. Revisar más adelante la velocidad del swap con REU.
5. Verificar la detección de NeoRAM Remix y el funcionamiento de M: en una C128 física. En VICE se probaron los dos idiomas sin expansión, con GeoRAM de 512 KiB y 2 MiB, y con REU de 128 KiB y 16 MiB.
6. Probar RUN128 en una C128 real y verificar RUN128 y RUN64 con nombres entre comillas que contengan espacios y otros caracteres admitidos.
7. Comparar los eventos y escrituras al SID de PLAY con un reproductor histórico. Usar los ejemplos para detectar diferencias de ritmo y timbre. Conservar el original durante la vista previa y documentar la simplificación de la exportación desde la grilla.
