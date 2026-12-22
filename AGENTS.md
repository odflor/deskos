# AGENTS.md — DESK-OS

## 1. Propósito y autoridad de este documento

Este documento transfiere a Codex el contexto de diseño acordado con el propietario del proyecto. No describe necesariamente funcionalidades ya implementadas. Antes de modificar código, inspeccionar el repositorio, su mapa de memoria, configuración de compilación y documentación existente. Informar discrepancias y consultar al propietario antes de alterar decisiones arquitectónicas. Las propuestas pendientes no son requisitos aprobados.

## 2. Identidad del producto — decisiones aprobadas

- DESK-OS es un sistema operativo de escritorio TUI (Text User Interface) para Commodore 128, derivado del código de CMD-OS (https://github.com/odflor/cmdos).
- CMD-OS y DESK-OS son productos independientes. DESK-OS no es un shell ni una aplicación ejecutada sobre CMD-OS. Debe poder evolucionar con su propio kernel, arquitectura y ciclo de versiones, sin depender de CMD-OS en ejecución.
- Reutilizar código de CMD-OS cuando resulte conveniente; no imponer compatibilidad binaria ni sincronización permanente entre proyectos.
- Plataforma objetivo: C128 en modo nativo, CPU 8502, VDC de 80 columnas, aprovechando el KERNAL nativo. Toolchain de referencia: cc65, target c128, Visual Studio Code con Codex.
- Priorizar rendimiento, economía de memoria y soluciones apropiadas para hardware de 8 bits. No intentar reproducir internamente un SO moderno.

## 3. Experiencia de usuario — decisiones aprobadas

La identidad visual combina Macintosh clásico (metáfora de escritorio), FoxPro para DOS (UX y controles TUI) y Norton Desktop (organización de aplicaciones y archivos). La interacción debe inspirarse principalmente en FoxPro para DOS.

- Interfaz nativa de texto de 80 columnas; usar como referencia la fuente original del C128 en modo 80 columnas, redefiniendo caracteres cuando corresponda.
- Ratón en puerto físico 1; joystick en puerto físico 2. El panel de control permite seleccionar cuál controla el puntero sin intercambiar conexiones.
- Fondos de escritorio configurables y temas de colores seleccionables.
- Accesorios propios: calendario, calculadora, notas, reproductor musical de archivos .mus; chat contemplado como posible accesorio.
- La reproducción musical de fondo y el chat son funcionalidades que encajan en DESK-OS, no objetivos que deban trasladarse a CMD-OS.

### Propuestas de UX pendientes de aprobación detallada

Barra de menús superior, ventanas superpuestas, iconos de varias celdas, cuadros de diálogo, botones, listas, campos de edición, barras de desplazamiento, sombras, navegación completa por teclado, TAB/ALT/ESC/ENTER, indicadores de mensajes y música, administrador de archivos, papelera, panel de control. Evaluar atajos y comportamiento exacto con el propietario. No asumir que existe un gestor de ventanas implementado.

## 4. Arquitectura de memoria — decisiones aprobadas

| Recurso | Responsabilidad |
|---|---|
| Banco 0 | Kernel DESK-OS, desktop y aplicaciones propias del escritorio; reservado al sistema. |
| Banco 1 | Ejecución de aplicaciones externas, incluidos juegos. |
| VRAM VDC | Pantalla, atributos, definiciones de caracteres y posibles buffers. |

No habilitar aplicaciones externas en banco 0. No asumir que los 64 KiB físicos de cada banco están íntegramente disponibles: ROM, I/O, áreas comunes, pila, página cero y reservas del sistema condicionan el mapa efectivo.

Verificar las configuraciones MMU reales, trampolines de llamadas entre bancos, ABI, preservación de registros y contexto, interrupciones, acceso al KERNAL y transferencia de datos. El mapa definitivo, direcciones, tamaños y formato ejecutable están pendientes de validación contra el código. No inventar direcciones ni asumir que el mapa de CMD-OS sigue siendo válido.

## 5. Modelo de ejecución y servicios residentes

No se ha aprobado multitarea general preventiva. La separación de bancos permite estudiar accesorios residentes y servicios de fondo sin convertir DESK-OS en un sistema multitarea de propósito general. Priorizar una aplicación externa activa y servicios acotados; el mecanismo exacto de ejecución/suspensión queda por definir.

Propuesta técnica: ciclo de eventos del escritorio, servicios cooperativos de corta duración y reproducción musical periódica mediante IRQ si resulta viable. Separar el motor de música de su interfaz; cerrar la ventana no debería necesariamente detener la música. Para chat, considerar recepción en buffers y notificaciones, con protocolo y hardware todavía sin definir. No asumir que los servicios pueden seguir ejecutándose durante cualquier aplicación externa: depende de la MMU, IRQ, acceso a recursos y cooperación de la aplicación.

Evaluar acceso exclusivo de juegos al SID, VDC y joystick, con restauración del estado al regresar al escritorio. No introducir scheduler general, temporizadores públicos, swap o multitarea preventiva sin aprobación. Un portapapeles de texto a nivel de sistema es una posibilidad; para datos no textuales se ha considerado en CMD-OS un archivo temporal IEC o M:, pero no está aprobado como requisito de DESK-OS.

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

Pendiente: motor, cadencia IRQ, PAL/NTSC, presupuesto CPU/RAM, almacenamiento de canciones, carga durante reproducción, arbitraje SID y comportamiento con aplicaciones externas. Indicadores de progreso, duración, artista y visualización de actividad de voces dependen de información y capacidades reales; no implementar un ecualizador ficticio como medición real.

## 9. Prototipos visuales discutidos

Se generaron bocetos de escritorio con panel de fondos y temas, patrones de puntos, ladrillos, diagonales y damero; temas azul/cian, verde, ámbar y monocromo; escritorio con chat, calendario y reproductor .mus; reproductor con lista de canciones; y los dos juegos descritos arriba. Los bocetos son referencias de intención estética, no especificaciones pixel-perfect ni demostraciones de viabilidad. Algunos contienen más colores por celda, detalle o filas que el VDC real permite. Adaptar todo a la cuadrícula y atributos reales, manteniendo fuente C128 y estética TUI. No reproducir el marco CRT ni sus efectos como parte de la interfaz.

## 10. Directrices de implementación para Codex

- Leer el código existente antes de proponer refactors; distinguir estado real de objetivos de diseño.
- Mantener DESK-OS independiente de CMD-OS; no modificar el repositorio original como efecto colateral.
- Priorizar reutilización razonada, código compacto y mediciones de tamaño/rendimiento. Utilizar ensamblador donde aporte una ventaja demostrable o sea necesario para hardware/MMU/IRQ.
- No desactivar el KERNAL como solución genérica. Cualquier cambio de mapeo ROM/RAM debe preservar los servicios requeridos.
- Validar compilación, mapa del linker, consumo de memoria y comportamiento en emulador C128 y, cuando sea posible, hardware real. Diferenciar pruebas realizadas de pruebas pendientes.
- No imponer expansiones de hardware, protocolos de red, formatos de ejecutable, ABI ni compatibilidad binaria no acordados.
- Consultar al propietario ante decisiones de arquitectura no resueltas. Documentar decisiones nuevas y actualizar este archivo cuando sean aprobadas.

## 11. Próximos pasos sugeridos (no constituyen un plan aprobado)

1. Inventariar el estado actual del repositorio DESK-OS y su divergencia de CMD-OS.
2. Definir el mapa de memoria real y la interfaz entre bancos.
3. Validar inicialización VDC, fuente, tiles, atributos y presupuesto de VRAM.
4. Definir gestor de entrada/eventos y primitives TUI; prototipar desktop y panel de control.
5. Implementar accesorios y estudiar motor .mus, servicios residentes y acceso exclusivo de aplicaciones.
6. Probar aplicaciones externas y juegos tile mode, restauración del escritorio y rendimiento.

No se han inspeccionado los archivos del repositorio actual al preparar este documento. Ninguna funcionalidad aquí descrita debe darse por implementada únicamente por aparecer en este archivo.
