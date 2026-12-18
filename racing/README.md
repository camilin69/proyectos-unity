# Mantenimiento Racing

Primer incremento jugable en **C++20 nativo + C++/WebAssembly + OpenGL ES 3/WebGL 2**. El ejecutable C++ sirve la página y mantiene la simulación autoritativa por WebSocket. La interfaz HTML/CSS/JS presenta lobby y HUD; la conducción y todo el render 3D están en C++.

## Ejecutar en Windows

```powershell
./racing/build.ps1
./racing/start.ps1
```

Herramientas: MinGW g++ con C++20, Git y Emscripten **6.0.10** instalado/activado. `build.ps1 -Emsdk C:/ruta/emsdk` permite otra ubicación. Crow **v1.3.3** y Asio **asio-1-36-0** se descargan en `.deps` durante el primer build; se conservan sus licencias en esos paquetes. No se incluyen dependencias ni binarios en Git.

En el anfitrión: `http://localhost:3000`. En otro PC: `http://IP_LAN_DEL_ANFITRION:3000`. Ambos usan el mismo código de sala. El botón de invitación intenta obtener una dirección IPv4 del anfitrión. En equipos con VPN/múltiples adaptadores puede ser necesario sustituirla por la IP de la red de trabajo. El firewall debe permitir TCP 3000 en la red privada. No es necesario instalar el juego en los otros PCs.

## Qué se puede jugar

- Práctica de una persona con cinco rivales automáticos, o salas de 2–8 personas.
- Selección de grúa, tractomula y volqueta, con carrocerías procedurales originales.
- Circuito completo con relieve, bordes, barreras, grúas, contenedores, cantera, balizas, meta y minimapa.
- Carreras de 1–5 vueltas, estado listo, cuenta regresiva, posiciones y resultados.
- Cuatro filas de tres módulos; remaches, campo invencible, impulso, mina y pulso.
- Derrape con carga, boosts cortos, colisiones, rescate, sonido de motor y feedback de interfaz.

### Circuito v2: curvas, desniveles y saltos

El Anillo de la Cantera ahora mide aproximadamente **1,51 km**, con 25 puntos de trazado, eses enlazadas, subida a la cantera y descenso al patio. El ancho pasa gradualmente de 18 m a **10 m** en tres sectores; la parrilla conserva 20 m. La carretera asciende desde 0 hasta aproximadamente 26 m.

Dos rampas señalizadas con franjas amarillas están al 18 % y 62 % del recorrido: ascenso de 16 m, altura añadida de 3,2 m y bajada de 10 m. A más de 8 m/s lanzan el coche con velocidad vertical y gravedad de servidor; a baja velocidad se pueden recorrer sin saltar. Las ruedas y el chasis siguen la inclinación de la carretera; la sombra permanece sobre el suelo durante el vuelo.

Los golpes frontales contra barreras u otros coches provocan un retroceso de 3–9 m/s, proporcional al impacto, con 0,35 s de recuperación antes de recuperar aceleración. Los roces laterales solo reducen velocidad. El vehículo que ya cruzó meta deja de bloquear físicamente a los demás. Las posiciones verticales y el rebote se replican a todos los jugadores.

**Velocidad máxima: 160 km/h** para los tres vehículos. El motor interno usa 44,44 m/s como límite; ni el derrape ni los poderes lo superan. La tractomula acelera un poco más rápido, la grúa gira con más facilidad y la volqueta queda equilibrada. Conviene frenar antes de las curvas y de los tres pasos estrechos. El HUD muestra la velocidad en km/h.

Las pruebas cubren ambas rampas, aterrizaje, pasos estrechos, choque frontal con acelerador sostenido, roce lateral, choque entre dos coches y vuelta completa de los seis bots.

### Karts

Segundo circuito seleccionable en la pantalla inicial y por el anfitrión en el lobby. Se adapta el trazado de la imagen facilitada por el usuario: horquilla superior izquierda, S lateral, curva central alta y diagonal derecha. Tiene aproximadamente 1,75 km, asfalto de 24 m, superficie plana, pianos rojos/blancos, barreras, neumáticos huecos, gradas y boxes. Se conservan cuatro filas de tres poderes. El circuito anterior permanece disponible.

La selección del servidor determina simultáneamente colisión, posiciones de salida, recogibles, malla y minimapa de todos los clientes. Cambiar de circuito cancela el estado listo de los jugadores; durante una carrera no se permite cambiarlo. Los recursos gráficos del circuito anterior se liberan al cambiar de mapa.

La velocidad máxima global es ahora 160 km/h, incluyendo turbo. La aceleración base se reduce de 20–24 a 7,5–8,5 m/s², con resistencia progresiva y una ayuda moderada de turbo de 3 m/s². Sobre terreno despejado, alcanzar el límite lleva aproximadamente 8–11 segundos. La marcha atrás y el rebote se mantienen controlados.

**Controles:** WASD o flechas; Espacio mantener derrape y soltar para turbo; F usar poder; R rescate si vas despacio; Esc menú. No se necesita pointer lock. El sonido se activa desde el botón superior.

## Alcance real y siguientes etapas

Esta entrega usa un modelo físico arcade propio de paso fijo, con chasis simplificado y proyección sobre spline; aún no integra Jolt. El transporte HTTP/WebSocket usa Crow/Asio en vez de Boost.Beast. Ambas decisiones están separadas del núcleo para sustituirse después. El cliente interpola snapshots del servidor; predicción y reconciliación avanzada siguen pendientes.

El arte es procedural de primera versión, con ruedas animadas y sombra de contacto; faltan modelos Blender/GLB finales, texturas pintadas y suspensión. Tampoco están terminados reconexión con token, espectadores, remapeo de controles, C de cámara trasera, penalización/retención de R, siete puertas explícitas de checkpoint ni calibración competitiva de los poderes. Las vueltas actuales se cuentan con progreso continuo sobre la spline. Al desconectarse, el jugador sale de la carrera; si era anfitrión se reasigna el rol. Los bots son para práctica, no una IA competitiva final.

La referencia de UX fue [n64decomp/mk64](https://github.com/n64decomp/mk64), especialmente sus [menús](https://github.com/n64decomp/mk64/blob/master/src/menus.c). Se tomó como guía la separación selección/carrera/resultados, la lectura de posición/vuelta y la presentación de época. No se incluyeron ROMs, texturas, música ni código de ese juego.

## Pruebas

### Actualización: nueve circuitos y conducción fluida

Hay once mapas seleccionables: el industrial original, Karts, Rusia, China, España, Estados Unidos, Canadá, Italia, Mónaco, Alemania y Australia. Los nueve nuevos adaptan las siluetas de la imagen de referencia; no son levantamientos oficiales. Son planos, con calzada de 14 m, barreras continuas, pianos, gradas y decoración por color. Comparten las reglas multijugador, poderes y límite de 160 km/h. El anfitrión selecciona el mismo trazado para todos los clientes.

Al rozar lateralmente una pared el coche redirige su movimiento y conserva impulso. Un choque frontal devuelve el coche hacia atrás con el 55 % de su velocidad de impacto; no lo inmoviliza. Soltar el acelerador usa resistencia suave (coeficiente 0,06/s): en plano, 108 km/h bajan aproximadamente a 96 km/h en dos segundos. El freno sigue siendo independiente. Las limitaciones de terreno se aplican gradualmente.

Optimizaciones implementadas: actualización del roster únicamente cuando cambia, textos del HUD sin escrituras redundantes, plano del minimapa precalculado, caché de trazados, reutilización de mallas de vehículos, proyección de pista con una sola interpolación final, menor trabajo en pistas planas, menú a 30 FPS, suspensión del dibujo en pestañas ocultas y resolución interna adaptativa entre 0,7 y 1,15 según la cadencia observada. La carrera conserva su bucle de renderizado y simulación autoritativa de paso fijo. Estas medidas reducen trabajo; no garantizan ausencia de lag en cualquier equipo o red.

La prueba de recorribilidad deja que seis bots terminen cada uno de los once circuitos, aislándola del cierre normal 30 segundos después del primer ganador. En partidas reales ese cierre sigue vigente y los rezagados pueden quedar DNF; los bots no tienen garantizado terminar dentro de la ventana competitiva.

`build.ps1` ejecuta `tests/core_test.cpp`: continuidad de pista, salida bloqueada, movimiento, límites, consumos de poder, inmunidad y carrera completa con seis coches.

Con el servidor en marcha, `node racing/tests/network.mjs` comprueba dos clientes WebSocket, lobby, permisos del anfitrión, vueltas configuradas, movimiento, aislamiento entre salas y desconexión.

Para repetir el recorrido visual automatizado:

```powershell
npx --yes --package @playwright/cli playwright-cli -s=racing open http://localhost:3000/
npx --yes --package @playwright/cli playwright-cli -s=racing run-code --filename=racing/tests/browser-check.js
```

Comprueba selección, lobby de dos pestañas, cambio de vehículo, preparación, inicio, aceleración, controles de derrape, menú de carrera, salida y práctica con seis coches. Guarda capturas en `output/playwright/`. Las pruebas locales pasaron; no sustituyen una prueba en dos PCs físicos ni un perfil de rendimiento en el hardware de tus compañeros.

El documento maestro contiene la visión completa. Esta carpeta informa el estado real implementado; el taller Unity anterior es independiente y no condiciona Mantenimiento Racing.
