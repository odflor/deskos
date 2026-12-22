# AGENTS.md — DESK-OS

## 1. Propósito y autoridad de este documento

Este documento transfiere a Codex el contexto de diseño acordado con el propietario del proyecto. No describe necesariamente funcionalidades ya implementadas. Antes de modificar código, inspeccionar el repositorio, su mapa de memoria, configuración de compilación y documentación existente. Informar discrepancias y consultar al propietario antes de alterar decisiones arquitectónicas. Las propuestas pendientes no son requisitos aprobados.

## 2. Identidad del producto — decisiones aprobadas

- DESK-OS es un sistema operativo de escritorio TUI (Text User Interface) para Commodore 128, derivado del código de CMD-OS (https://github.com/odflor/cmdos).
- CMD-OS y DESK-OS son productos independientes. DESK-OS no es un shell ni una aplicación ejecutada sobre CMD-OS. Debe poder evolucionar con su propio kernel, arquitectura y ciclo de versiones, sin depender de CMD-OS en ejecución.
- Reutilizar código de CMD-OS cuando resulte conveniente; no imponer compatibilidad binaria ni sincronización permanente entre proyectos.
- Plataforma objetivo: C128 en modo nativo, CPU 8502, VDC de 80 columnas, aprovechando el KERNAL nativo. Toolchain de referencia: cc65, target c128, Visual Studio Code con Codex.
- Priorizar rendimiento, economía de memoria y soluciones apropiadas para hardware de 8 bits. No intentar reproducir internamente un SO moderno.

## 3. Arquitectura aprobada del escritorio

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

## 4. Arquitectura de memoria — decisiones aprobadas

| Recurso | Responsabilidad |
|---|---|
| Banco 0 | Kernel DESK-OS, desktop y aplicaciones propias del escritorio; reservado al sistema. |
| Banco 1 | Ejecución de aplicaciones externas, incluidos juegos. |
| VRAM VDC | Pantalla, atributos, definiciones de caracteres y posibles buffers. |

No habilitar aplicaciones externas en banco 0. No asumir que los 64 KiB físicos de cada banco están íntegramente disponibles: ROM, I/O, áreas comunes, pila, página cero y reservas del sistema condicionan el mapa efectivo.

Verificar las configuraciones MMU reales, trampolines de llamadas entre bancos, ABI, preservación de registros y contexto, interrupciones, acceso al KERNAL y transferencia de datos. Validar el mapa efectivo y conservar el formato CMDP vigente mientras no se apruebe otra decisión. No inventar direcciones ni asumir que el mapa de CMD-OS sigue siendo válido.

## 5. Servicios y ABI

El protocolo de escritorio amplía la ABI 1 mediante capacidades. Consultar src/kernel/desktop-abi.h y doc/lineamientos-desk-os-es.md. No confundir operaciones reservadas con servicios implementados. El arranque abre el escritorio residente. F7 o Return abre Desktop. SHELL.CMD se carga en banco 1 con vista maximizada, respaldo visual y lotes por instancia. Con M: montado se puede suspender, lanzar un hijo y volver al intérprete. EDIT y BASIC solicitan una ventana centrada de 70 × 18 con bordes (68 × 16 útiles). COMPOSE solicita inicio maximizado y conserva 70 × 18 como tamaño restaurado. Windows ofrece Maximize/Restore (Ctrl+F), Move (Ctrl+L), Resize (Ctrl+E) y Minimize (Ctrl+N). Si también hay sesiones, un separador no seleccionable las distingue de las acciones. Ctrl+Z queda reservado para Deshacer. Las flechas ajustan el contorno, Enter confirma y Esc cancela. La geometría y el desplazamiento se conservan al minimizar. KRNL_WINDOW_SET acepta tamaño interior, límites y estado inicial normal, maximizado o minimizado. KRNL_WINDOW_INFO devuelve la vista y su origen. El área útil no debe superar 79 × 21. Con dos bordes laterales en 80 columnas quedan 78 × 21 celdas. SHELL y las utilidades reservan $B000–$BFFF del banco 1 para compartir la consola.

La barra del escritorio muestra Desktop, Applications, Windows y Help. Help siempre es el último menú del escritorio y de los CMDP. Separar los títulos con dos espacios y alinear F7 Menu a la derecha. El escritorio y todos los CMDP comparten Help → About DESK-OS, con la versión y el crédito «Made by Crazy Retro Boy». En los CMDP, [=] sin etiqueta sustituye a Desktop. Windows permanece disponible aun sin ventanas. Mostrar F7 Menu como único atajo en la barra superior. Reservar la barra de estado para información sin atajos. Las utilidades conservan las barras del Shell. Izquierda y derecha recorren la barra en ambos sentidos. Arriba y abajo recorren las opciones y cambian de página al cruzar el límite. Windows reúne las ventanas y sesiones. Los títulos se resaltan en la barra sin repetirse en los desplegables. Applications solo aparece con el escritorio activo. Escanear .cmd y .prg de BASIC solo al iniciar el escritorio por primera vez y al cambiar de unidad activa. Reutilizar la lista al volver de una aplicación, reabrir el menú o cambiar de página. Mostrar hasta 16 entradas por página. A–D y M cambian de unidad. Al sustituir un disco en la misma unidad, seleccionar otra unidad y volver. F5 no tiene función en el escritorio. Cerrar el directorio antes de ejecutar y validar la cabecera al cargar. Mantener visible la pantalla anterior durante la carga e informar del progreso y los errores en la barra de estado. No introducir planificador preventivo ni temporizadores públicos. Estudiar servicios cooperativos breves y música periódica por IRQ tras validar MMU, contexto y recursos. El protocolo y hardware del futuro chat quedan abiertos.

## 6. VDC y representación visual

- Usar modo texto como base del escritorio y de los juegos tile mode. Referencia inicial: 80 x 25 celdas.
- El VDC admite dos conjuntos de 256 caracteres (512 definiciones seleccionables por celda mediante bit 7 del atributo). Aprovecharlos para texto, iconos, bordes, patrones, controles y tiles.
- En modo texto convencional hay un color de primer plano por celda y fondo global; el atributo de inversión permite efectos adicionales. No diseñar como si existieran dos colores arbitrarios independientes por celda o sprites hardware.
- Presupuesto orientativo con 16 KiB VRAM: 2000 bytes de pantalla + 2000 de atributos + 8192 para 512 definiciones con stride de 16 bytes = 12192 bytes; quedan 4192 bytes teóricos antes de alineación/reservas. Validar disposición real y registros. Considerar también equipos con 64 KiB VRAM, sin exigirlos como base sin aprobación.
- Evaluar copia/relleno de bloques VDC y actualizaciones parciales. Evitar redibujado completo innecesario.
- Puntero: inversión de celda, carácter personalizado o composición dinámica por píxel son alternativas, no decisiones cerradas. El VDC no tiene sprites hardware.
- Los drivers cc65 c128-1351.mou y c128-joy.mou son candidatos a investigar; verificar puertos, versión, IRQ y coordinación con teclado/CIA1 antes de reutilizarlos.

## 7. Juegos — decisiones aprobadas

El propietario quiere juegos tile mode, inspirados en técnicas habituales del VIC-20, aprovechando los 512 caracteres redefinibles del VDC. Los juegos son aplicaciones externas del banco 1. No sustituir esta idea por un motor bitmap o ports de PC por defecto.

Conceptos visuales explorados:
- Side space shooter: desplazamiento lateral, naves, proyectiles, estrellas, estación espacial, explosiones y HUD de puntuación, vidas, energía y armas.
- Carreras tipo Enduro: perspectiva trasera, carretera con curvas, rivales, montañas, árboles y HUD de velocidad, combustible y posición.

Técnicas candidatas: objetos de varias celdas, tiles reutilizables, animación mediante redefinición de caracteres, actualización de regiones, patrones para simular tonos y scroll por tiles. No asumir scroll suave, número de FPS, colisiones o cantidad de objetos hasta medir el rendimiento real. Considerar editor de tiles, fuentes y mapas como herramienta futura, no requisito inmediato.

## 8. Reproductor .mus

Objetivo: reproducción de archivos Commodore .mus (investigar formato y motor compatible, no confundir con MOD ni asumir que todos los SID son .mus). Interfaz conceptual con selección de canciones, reproducción, pausa, parada, anterior/siguiente, volumen y lista de reproducción. Música de fondo como objetivo del producto.

Reutilizar y evaluar el motor existente de PLAY y COMPOSE. Pendiente: integración residente, cadencia IRQ, PAL/NTSC, presupuesto CPU/RAM, almacenamiento de canciones, carga durante reproducción, arbitraje SID y comportamiento con aplicaciones externas. Indicadores de progreso, duración, artista y visualización de actividad de voces dependen de información y capacidades reales; no implementar un ecualizador ficticio como medición real.

## 9. Prototipos visuales discutidos

Se generaron bocetos de escritorio con panel de fondos y temas, patrones de puntos, ladrillos, diagonales y damero; temas azul/cian, verde, ámbar y monocromo; escritorio con chat, calendario y reproductor .mus; reproductor con lista de canciones; y los dos juegos descritos arriba. Los bocetos son referencias de intención estética, no especificaciones pixel-perfect ni demostraciones de viabilidad. Algunos contienen más colores por celda, detalle o filas que el VDC real permite. Adaptar todo a la cuadrícula y atributos reales, manteniendo fuente C128 y estética TUI. No reproducir el marco CRT ni sus efectos como parte de la interfaz.

## 10. Directrices de implementación para Codex

- Mantener `run-vice` sin REU ni GeoRAM para probar el aviso de falta de expansión. Usar `run-vice-reu` para REU y `run-vice-georam` para GeoRAM.

- Leer el código existente antes de proponer refactors; distinguir estado real de objetivos de diseño.
- Mantener DESK-OS independiente de CMD-OS; no modificar el repositorio original como efecto colateral.
- Priorizar reutilización razonada, código compacto y mediciones de tamaño/rendimiento. Utilizar ensamblador donde aporte una ventaja demostrable o sea necesario para hardware/MMU/IRQ.
- No desactivar el KERNAL como solución genérica. Cualquier cambio de mapeo ROM/RAM debe preservar los servicios requeridos.
- Validar compilación, mapa del linker, consumo de memoria y comportamiento en emulador C128 y, cuando sea posible, hardware real. Diferenciar pruebas realizadas de pruebas pendientes.
- No imponer otras expansiones de hardware, protocolos de red, formatos de ejecutable, ABI ni compatibilidad binaria no acordados.
- Consultar al propietario ante decisiones de arquitectura no resueltas. Documentar decisiones nuevas y actualizar este archivo cuando sean aprobadas.

## 11. Próximos pasos sugeridos (no constituyen un plan aprobado)

1. Inventariar el estado actual del repositorio DESK-OS y su divergencia de CMD-OS.
2. Definir el mapa de memoria real y la interfaz entre bancos.
3. Validar inicialización VDC, fuente, tiles, atributos y presupuesto de VRAM.
4. Definir gestor de entrada/eventos y primitives TUI; prototipar desktop y panel de control.
5. Implementar accesorios y estudiar motor .mus, servicios residentes y acceso exclusivo de aplicaciones.
6. Probar aplicaciones externas y juegos tile mode, restauración del escritorio y rendimiento.

Contrastar siempre los objetivos con el código actual y las pruebas disponibles.

### Pruebas automatizadas de VICE

Usar `tools/test-vice.ps1` para las pruebas automatizadas. Ejecutar VICE sin sonido en un escritorio privado de Windows, sin activar ese escritorio ni mostrar capturas en la conversación. Si el aislamiento falla, detener la prueba. Reservar los lanzadores interactivos para solicitudes explícitas del usuario.
