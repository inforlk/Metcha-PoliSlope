# Metcha PoliSlope: Manual

[English](MANUAL.md) · [Volver al README](../README.md)

Metcha PoliSlope es un generador de funciones de 8 canales para VCV Rack 2. Cada
canal hace una **función**: una subida y una bajada con curva variable. Debajo de
cada función puede haber una **oscilación** a la que la función da forma. Los ocho
canales comparten un solo juego de mandos; **Span** decide qué canales se disparan,
**Spread** los hace distintos entre sí y **Cycle** los hace repetirse.

## 1. Canales y funciones

* Un canal empieza su función cuando se **activa**: sube desde su nivel actual hasta
  arriba en el tiempo de RISE y baja a 0 en el tiempo de FALL.
* Activar un canal mientras sube no hace nada. Activarlo mientras baja empieza una
  subida nueva desde el nivel al que ha llegado (sin saltos).
* **RISE / FALL:** de 1 ms (todo a la izquierda) a 20 s (todo a la derecha),
  exponencial. La CV se suma al mando: 8 V recorren todo el rango y pueden pasar
  de él en los dos sentidos.
* **CURVE:** logarítmica (izquierda), lineal (12:00), exponencial (derecha). La
  misma curva para todos los canales. CV: 5 V = de las 12:00 al final. Actúa al
  momento en todos los canales.
* **STRENGTH:** nivel de todas las salidas, de −9 V a +9 V. A la izquierda de las
  12:00 la función se invierte. CV (a través de su atenuador): 5 V = de las 12:00
  al final. Cuando la CV (o Spread) lleva STRENGTH más allá del final del mando y
  la submezcla está apagada, se suma un desplazamiento de DC y la función se
  encoge hasta que solo queda DC (pasado el extremo izquierdo: función invertida
  sobre DC positiva).
* Las salidas **1 … 8** llevan los ocho canales. Las ventanas verdes / rojas de
  cada canal muestran el voltaje de su salida.

## 2. Modos de Span

Pulsa **MODE** para pasar por los cuatro modos. La ventana SPAN muestra el modo.
Cada cambio de modo reinicia la cuenta y el cursor.

### Channel Index (blanco)

SPAN apunta a un canal: 12:00 ninguno, girando a la derecha canales 1 → 8, a la
izquierda canales 8 → 1. El canal elegido se ve con un cursor blanco.

* Sin nada en ACTIVATE, apuntar a un canal lo dispara, así que barrer SPAN (o una
  CV en SPAN) toca los canales.
* Con un cable en ACTIVATE, el canal elegido se dispara con cada trigger.
* RESET vuelve a disparar el canal elegido.
* La CV de SPAN es de 0,5 V por canal con su atenuador todo a la derecha, así que
  la salida INDEX de otro PoliSlope elige aquí el mismo canal. La ventana SPAN se
  pone en **blanco intenso** cuando el módulo está listo para eso: atenuador de
  SPAN todo a la derecha, SPAN a las 12:00 y nada en ACTIVATE, ACCUMULATE ni RESET.

### Round (amarillo / lima)

Cada trigger en ACTIVATE dispara el canal que está bajo el cursor y mueve el
cursor los pasos que marca SPAN: 1 paso toca todos los canales por turno, 2 pasos
uno sí y uno no, hasta 7. A la derecha de las 12:00 (amarillo) el cursor va hacia
la derecha, a la izquierda (lima) hacia la izquierda; a las 12:00 se queda en el
mismo canal. RESET devuelve el cursor al canal 1.

### Parallel (azul)

Un divisor de reloj. Cada trigger en ACTIVATE dispara los canales a los que les
toca según su división. A las 12:00 todos van a /1. Girando a la derecha el canal 8
tiene la división mayor (hasta /16 con el mando) y menores hacia el canal 1; a la
izquierda igual, con el canal 1 como el mayor. La CV puede llevar SPAN más lejos
(hasta /31). RESET reinicia todos los divisores.

### Binary Counter (magenta)

Cada trigger en ACTIVATE suma 1 a un contador binario. Cada canal tiene un bit del
contador y se dispara en cada trigger mientras su bit vale 1, así que cada canal
está activo la mitad del tiempo, cada uno a su ritmo. SPAN elige el canal del bit
más rápido (12:00 o la primera posición: canal 1, contando hacia la derecha; un
canal más a la derecha hace que los bits cuenten hacia los dos lados desde él;
girando a la izquierda empieza en el canal 8). Los canales más alejados tienen
rachas más largas encendidos y apagados. RESET pone el contador a cero.

## 3. Accumulate

Con un cable en ACCUMULATE, las activaciones de ACTIVATE se guardan en vez de
dispararse: los canales guardados se encienden en naranja. Un trigger en
ACCUMULATE dispara todos los guardados a la vez. Mientras la puerta de ACCUMULATE
está alta, las activaciones pasan directamente. Truco: un reloj dividido por 2 en
ACCUMULATE toca las notas por parejas en Round o Channel Index.

## 4. Cycle

* Pulsa **CYCLE** para empezar o parar el ciclo. Mantenlo 1 s para cambiar entre
  los dos modos. El rayo de CYCLE se enciende mientras cicla: morado para Cycle ALL,
  rosa para Follow the Leader.
* **Cycle ALL:** cada canal vuelve a dispararse al acabar su bajada: ocho LFO.
  Al empezar el ciclo en este modo arrancan los ocho canales a la vez.
* **Follow the Leader:** el final de la bajada de un canal dispara el siguiente a
  su derecha (del 8 vuelve al 1). Dispara un canal para empezar una cadena;
  dispara más para tener varias. Redisparar un canal antes de que acabe su bajada
  retrasa la cadena.
* **Entrada CYCLE:** cicla mientras la puerta está a 1 V o más. Se ignora mientras
  el botón tiene el ciclo activado.

## 5. Oscilación

* **OSC:** cuánta oscilación va debajo de cada función. Todo a la izquierda: solo
  la función. Todo a la derecha: toda la oscilación, con la forma de la función.
  CV: 8 V = todo el mando.
* **RATE:** de 0,25 Hz (4 s por ciclo) a 4 kHz. Con el atenuador de RATE todo a la
  derecha, la CV de RATE sigue 1 V/oct.
* **SHAPE:** sierra de bajada (izquierda), triángulo (12:00), rampa de subida
  (derecha). CV: 10 V = todo el mando; pasado el extremo izquierdo la onda se
  convierte en ruido y pasado el derecho en cuadrada. Actúa al momento en todos
  los canales.
* **Bias** (mantén MODE 1 s; el rayo de MODE se pone naranja en bipolar): unipolar
  (por defecto) para trémolo y modulación de amplitud; bipolar centra la
  oscilación en 0 V y la hace ir 2 octavas más rápido, para vibrato, FM y audio.
* La fase de la oscilación vuelve a empezar cuando un canal se dispara desde reposo.

## 6. Spread y diseminación de la modulación

* **SPREAD** hace distintos los canales. A las 12:00 todos son iguales. Girando a
  la derecha reparte más hacia el canal 8; a la izquierda, hacia el canal 1.
  Mientras giras SPREAD las ventanas de los canales muestran el reparto en azul
  durante 1,5 s.
* Los atenuadores de RISE, FALL, STRENGTH y OSC deciden cuánto reparto le llega a
  cada uno de esos parámetros, siempre que su entrada de CV esté vacía. SHAPE
  también se reparte (su CV no). RATE no se reparte.
* **CV de SPREAD:** escala SPREAD al momento: 5 V = el mando tal como está, 0 V =
  sin reparto. Se puede modular a frecuencia de audio.
* **Diseminación de la modulación:** con una CV en RISE, FALL, STRENGTH, RATE u
  OSC, ese parámetro deja de repartirse. En su lugar cada canal lee la CV en el
  momento en que se dispara y se queda con ese valor hasta que vuelve a
  dispararse. Un LFO lento en FALL en modo Round da a cada nota su propia caída.

## 7. Submezcla

Mantén **CYCLE + MODE** durante 1 s. Los dos rayos parpadean tres veces: verde =
submezcla activada, rojo = desactivada (por defecto). Con la submezcla activada,
cada salida conectada lleva también la suma de los canales sin conectar a su
izquierda (hasta la salida conectada anterior). Conecta solo la salida 8 para oír
los ocho canales por un solo cable. Las sumas que pasan de ±10 V se pliegan en
modo unipolar y se saturan suavemente en modo bipolar.

## 8. Salida INDEX

0,5 V por canal del último canal que se ha disparado (canal 1 = 0,5 V, canal 8 =
4 V). Vuelve a 0 V cuando acaba la función de ese canal. Redisparar el mismo canal
la baja a 0 V durante 1 ms para que otro módulo vea un índice nuevo. Cuando se
disparan varios canales a la vez se envían uno tras otro, separados 5 ms, y se
queda el último.

## 9. Luces

| Ventana | Luz |
|---|---|
| SPAN | Modo: blanco, blanco intenso (listo para recibir un índice), amarillo / lima, azul, magenta |
| Rayo de CYCLE | Morado (Cycle ALL) o rosa (Follow the Leader) mientras cicla |
| Rayo de MODE | Naranja en modo bipolar |
| Los dos rayos | Tres parpadeos al cambiar la submezcla: verde activada, rojo desactivada |
| Canales 1 … 8 | Verde salida positiva / rojo negativa (el brillo sigue al voltaje), cursor blanco, naranja guardado, azul reparto |

Al añadir el módulo o cargar el patch, el rayo de MODE y los canales 2, 3, 4, 7 y 8
parpadean en rojo durante 0,6 s, como el arranque del hardware.

## 10. Menú

Clic derecho en el módulo:

* **Span mode** y **Cycle mode:** lo mismo que los botones.
* **Bipolar oscillation** y **Submixing:** lo mismo que mantener los botones.
* **Output 8: polyphonic:** la salida 8 lleva los ocho canales en un cable
  polifónico (canal 1 = canal polifónico 1, y así sucesivamente).

Todos los modos, el botón de ciclo y el cursor de Round se guardan con el patch.

## 11. Rangos

| | |
|---|---|
| Rise / Fall | De 1 ms a 20 s con el mando |
| Rate | De 0,25 Hz a 4 kHz (bipolar: 2 octavas más rápido), 1 V/oct |
| Salidas | De −9 V a +9 V por canal (más con la DC de Strength o la submezcla; límite de ±10 V en las sumas) |
| INDEX | 0,5 V por canal |
| Entradas de trigger | Flanco de subida por encima de 1 V |
| CPU | Alrededor del 0,35 % de un núcleo a 48 kHz con los ocho canales oscilando |
