# 🏓 Scoreboard Padel / Tenis — Arduino Mega 2560

Marcador electrónico para partidos de **pádel y tenis** con tanteador completo
**tenístico** (points → games → sets → tiebreak), partido al **mejor de 3 sets**,
selector de modalidad (**Estándar** o **Punto de Oro**) y mensaje de ganador en LCD.

Desarrollado con **PlatformIO** y simulable en **Wokwi**.

---

## 🖼️ Simulación en Wokwi

![Simulación del marcador Scoreboard Arduino Padel en Wokwi](images/scoreboard-arduino-padel.jpeg)

> Imagen del circuito simulado en **Wokwi** (displays de 7 segmentos, LCD 1602, pulsadores y switch de modo).

> 🔗 **Sitio oficial del proyecto en Wokwi:** https://wokwi.com/projects/443537059960865793

---

## 📖 Descripción del proyecto

El sistema controla un marcador deportivo que muestra en tiempo real:

- **10 displays de 7 segmentos** con la cantidad de **Sets (S)**, **Games (G)** y **Points (P)** de cada jugador.
- Un **LCD 1602 con interfaz I2C** que indica el **jugador activo**, el mensaje de **ganador del partido** y el **modo de juego** seleccionado.
- **Pulsadores** para sumar Set / Game / Point y para seleccionar el jugador activo.
- Un **switch PLAYMODE** para elegir la modalidad de tanteo.
- **LEDs indicadores** del modo de juego activo.

---

## ✨ Características

- ✅ **Partido al mejor de 3 sets**: el primero que gane **2 sets** gana el partido.
- ✅ Tanteo tenístico por puntos: **0 → 15 → 30 → 40**.
  - **Estándar**: si llegan a 40-40 se juega deuce con ventaja (**AD-40 / 40-AD**).
  - **Punto de Oro**: en 40-40 el display cambia a **PO-PO** y el siguiente punto define el game.
- ✅ **Regla de set completa**: se gana con **6 games y 2 de diferencia**; en **5-5** se juega hasta **7-5 / 5-7**.
- ✅ **Tiebreak en 6-6**: game de desempate hasta **7 puntos con diferencia de 2** (si llega a 6-6, se extiende: 8-6, 9-7…). El ganador del tiebreak gana el set.
- ✅ Suma **manual** de Games y Sets con pulsadores dedicados.
- ✅ **Reinicio** del partido con **doble pulsación** del botón RESET.
- ✅ Indicación del **jugador activo** y mensaje **"WIN!!!"** al finalizar el partido.
- ✅ Muestra la **modalidad de juego** seteada antes de comenzar.
- ✅ Simulación lista para **Wokwi** (`diagram.json`, `wokwi.toml`).

---

## 🧩 Estructura del proyecto

```
Scoreboard Tenis-Padel/
├── src/
│   └── main.cpp              # Firmware principal
├── platformio.ini            # Configuración de PlatformIO (board + librerías)
├── wokwi.toml                # Config del simulador Wokwi (firmware)
├── diagram.json              # Circuito Wokwi (componentes y conexiones)
├── images/
│   └── scoreboard-arduino-padel.jpeg  # Imagen del circuito en Wokwi
├── .gitignore
└── README.md
```

---

## ✅ Requisitos

| Requisito | Detalle |
|-----------|---------|
| **Placa** | Arduino Mega 2560 (ATmega2560) |
| **IDE** | VS Code + extensiones **PlatformIO** y **Wokwi Simulator** |
| **Plataforma** | PlatformIO `platform = atmelavr`, `framework = arduino` |
| **Librería** | `LiquidCrystal_I2C` (se instala automáticamente vía `lib_deps`) |
| **Pantalla** | LCD 1602 con módulo I2C (dirección `0x27`) |
| **Displays** | 10 displays de 7 segmentos **cátodo común** |
---

## 🚀 Instalación y uso

### 1. Build con PlatformIO

Abrir el proyecto en VS Code (con la extensión PlatformIO) y compilar:

```bash
pio run -e megaatmega2560
```

O desde VS Code: paleta de comandos (`Ctrl+Shift+P`) →
**PlatformIO: Build**.

Subir a la placa conectada por USB:

```bash
pio run -e megaatmega2560 -t upload
```

Monitor serie:

```bash
pio device monitor -b 9600
```

### 2. Simulación con Wokwi

> 🔗 **Sitio oficial del proyecto en Wokwi:**
> **https://wokwi.com/projects/443537059960865793**
>
> Es el sitio oficial donde se puede **probar el código de la simulación**
> en línea, sin necesidad de instalar nada ni tener la placa física.

Con la extensión **Wokwi Simulator** instalada:

1. Compilá el firmware primero (**PlatformIO: Build**).
2. Abrí `diagram.json` (o cualquier archivo del proyecto).
3. Ejecutá `Ctrl+Shift+P` → **Wokwi: Start Simulator**.

El simulador carga el firmware desde `.pio\build\megaatmega2560\firmware.hex`
(configurado en `wokwi.toml`).

---

## 🎮 Cómo usar el marcador

### Controles (pulsadores)

| Pulsador | Pin | Función |
|----------|-----|---------|
| **Player 1** | 31 | Selecciona al Jugador 1 como jugador activo |
| **Player 2** | 29 | Selecciona al Jugador 2 como jugador activo |
| **Point** | 27 | Suma 1 punto al jugador activo |
| **Game** | 25 | Suma 1 game (manual) al jugador activo |
| **Set** | 23 | Suma 1 set (manual) al jugador activo |
| **RESET ×2** | 33 | Doble pulsación → reinicia el marcador completo |

> 💡 El jugador activo se indica en el LCD con `(*)`. Siempre seleccioná al
> jugador que va a sumar el punto/game/set antes de pulsar su botón.

### Secuencia de inicio

1. Pantalla de bienvenida (`Padel / Scoreboard`) → 5 s.
2. `Start in 5 secs` → 5 s.
3. **`MODO:` + `ESTANDAR` o `PUNTO DE ORO`** según la posición del switch → 3 s.
4. Comienza el partido. El **LED** confirma el modo.

### Switch PLAYMODE

Estado del switch (pin común a **GND**):

| Conexión | Modo | LED |
|----------|------|-----|
| **34 - GND** | 🎾 **Estándar** (tenis con deuce/ventaja) | LED estándar (pin 46) |
| **38 - GND** | 🥇 **Punto de Oro** (pádel) | LED punto de oro (pin 48) |

> ⚠️ Si se cambia el switch durante el partido, hay que **reiniciar** (RESET ×2)
> para que se aplique el nuevo formato.
---

## 🎾 Reglas implementadas

### Points (el game)

- Secuencia: **0 → 15 → 30 → 40**.
- Un game se gana con **4 puntos y 2 de diferencia** (40-0, 40-15, 40-30).
- En **40-40**:
  - **Estándar:** deuce → **AD-40 / 40-AD**; si pierde la ventaja vuelve a 40-40.
  - **Punto de Oro:** el display muestra **PO-PO** y el siguiente punto gana el game.

### Games y Sets

- **Set:** se gana con **6 games y 2 de diferencia** (6-0 … 6-4).
- En **5-5** el set continúa hasta **7-5 / 5-7**.
- Los games pueden llegar hasta 7 (los displays los muestran con decenas/unidades).

### Tiebreak (set igualado 6-6)

- Se activa **automáticamente** al llegar los games a **6-6**.
- El conteo de points cambia a **números puros de 0 a 7+** (en vez de 15/30/40).
- Gana el tiebreak el **primero en llegar a 7 puntos con 2 de diferencia**.
- Si el tiebreak llega a **6-6**, continúa hasta lograr **diferencia de 2** (7-5, 8-6, 9-7…).
- El **ganador del tiebreak gana el set** (+1 set) y se reinician games y points a **00-00**.

### Partido

- Al **mejor de 3 sets**: gana el primero en alcanzar **2 sets**.
- Al terminar, el LCD muestra **`Player 1 (*)` / `Player 2 (*)`** + **`WIN!!!`**
  y los contadores se **congelan**.
- Para jugar de nuevo: **RESET ×2**.

---

## 🔌 Conexiones (pinout)

### Pulsadores y switch

| Señal | Pin | Señal | Pin |
|-------|-----|-------|-----|
| SET | 23 | PLAYER2 | 29 |
| GAME | 25 | RESET | 33 |
| POINT | 27 | MODE_PIN_1 (Estándar→GND) | 34 |
| PLAYER1 | 31 | MODE_PIN_2 (Punto de Oro→GND) | 38 |

### Displays de 7 segmentos

| Señal | Pines |
|-------|-------|
| **Dígitos 0–9** | 8, 9, 10, 11, 12, 3, 4, 5, 6, 7 |
| **Segmentos A–G** | 51, 49, 47, 45, 43, 53, 41 |

Disposición de los dígitos:

```
      Jugador 1                    Jugador 2
┌──────┬────────┬────────┐  ┌──────┬────────┬────────┐
│ Sets │ Games  │ Points │  │ Sets │ Games  │ Points │
│ [0]  │ [1][2] │ [3][4] │  │ [5]  │ [6][7] │ [8][9] │
└──────┴────────┴────────┘  └──────┴────────┴────────┘
```

### LCD y LEDs

| Señal | Pin / Dirección |
|-------|-----------------|
| **LCD 1602 I2C** | dirección `0x27` (SDA/SCL del Mega, pines 20 y 21) |
| **LED modo estándar** | 46 |
| **LED modo punto de oro** | 48 |
---

## 🛠️ Notas de hardware

> ⚠️ En un circuito **real** (fuera de Wokwi):
> - Agregar **resistencias de 330 Ω** en cada segmento de los displays.
> - Usar **transistores** para la activación (multiplexado) de cada dígito.
> - Los pulsadores usan `INPUT_PULLUP` (se conectan a **GND** al pulsar).

---

## 🐛 Solución de problemas

| Problema | Posible causa / solución |
|----------|--------------------------|
| `fatal error: LiquidCrystal_I2C.h: No such file or directory` | Falta `lib_deps` en `platformio.ini`; ejecutar **PlatformIO: Build** para descargar la librería. |
| En 40-40 no aparece **PO-PO** (aparece AD) | El switch no detecta **38-GND**; revisar cableado del switch y que el **común vaya a GND**. |
| Al llegar a **5-5 / 6-6** el conteo se rompe | Recompilar con la última versión del código (lógica de set/tiebreak implementada). |
| Wokwi no arranca | Compilar antes (`pio run`) para generar `firmware.hex` dentro de `.pio/build`. |
| El LCD no muestra nada | Probar la dirección I2C (`0x27` o `0x3F`) y las conexiones SDA/SCL. |

---

## 📚 Documentación relacionada

El repositorio original incluye documentación detallada en la carpeta `docs/`
(componentes, librerías, funciones, displays y pulsadores).

---

## 👤 Autor

**Ariel Dupar** — Creación: 8/August/2026

---

*Proyecto de marcador electrónico para pádel y tenis con Arduino Mega 2560,
PlatformIO y Wokwi.*