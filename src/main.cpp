#include <Arduino.h>
/*
   Project:       Padel Scoreboard
   Description:   Use to keep score in a padel match.
                  The match is played best of 3 sets: the first player to
                  win 2 sets wins the match. When the match ends, a winner
                  message is shown on the LCD display.
                  To reset the match (start a new one) press the RESET button
                  twice.
                  
                  In a real circuit add 330 ohm resistors on each segment
                  and transistors on each digit! (Wokwi doesn't care...)
                  
                  The gray wires are digits, colored are the segments.

   Creation date: 8/August/26
   Author:        Ariel Dupar

Identificacion de los segmentos display
         Jugador 1            
┌────────┬─────────┬─────────┐
│  Sets  │  Games  │  Points │
│  [0]   │ [1] [2] │ [3] [4] │
└────────┴─────────┴─────────┘
         Jugador 2            
┌────────┬─────────┬─────────┐
│  Sets  │  Games  │  Points │
│  [5]   │ [6] [7] │ [8] [9] │
└────────┴─────────┴─────────┘

*/

#include <LiquidCrystal_I2C.h>

//Mensaje inicial del proyecto para el Display LCD
const char PLAYER_1_NAME[] = {"Padel    "};
const char PLAYER_2_NAME[] = {"Scoreboard      "};

//Definition of Push Buttons
const int SET_PIN = 23;
const int GAME_PIN = 25;
const int POINT_PIN = 27;
const int PLAYER1_PIN = 31;
const int PLAYER2_PIN = 29;
const int RESET_PIN = 33;

// led según modo de juego
const int LED_GOLDEN_PIN =48;
const int LED_STANDARD_PIN =46;

// Pin común del switch va conectado a GND

// El switch conecta el GND con el 34 (estándar) o conecta el GND con el 38 (punto de oro).
const int MODE_PIN_1 = 34;  // Modo ESTÁNDAR (conexión 34-GND): tanteo con ventaja
const int MODE_PIN_2 = 38;  // Modo PUNTO DE ORO (conexión 38-GND): en 40-40 el siguiente punto

// Modalidades de juego
const int MODE_STANDARD = 1;      // Tenis estándar (deuce con ventaja AD-40 / 40-AD)
const int MODE_GOLDEN_POINT = 2;  // Punto de oro (en 40-40, automaticamente debe pasar a PO-PO y el siguiente punto define el game)

// digit pins, 0 - 9
const uint8_t DIGIT_PINS[10] = {8, 9, 10, 11, 12, 3, 4, 5, 6, 7};
// segment pins, A - G
const uint8_t SEG_PINS[7] = {51, 49, 47, 45, 43, 53, 41};
// lookup table, which segments are on for each number/letter,
// 14 entries: 0-9 numbers, 10=P, 11=O, 12=A, 13=D
const uint8_t NUM_SEGS[14][7] = {
  {1, 1, 1, 1, 1, 1, 0}, /* 0 */
  {0, 1, 1, 0, 0, 0, 0}, /* 1 */
  {1, 1, 0, 1, 1, 0, 1}, /* 2 */
  {1, 1, 1, 1, 0, 0, 1}, /* 3 */
  {0, 1, 1, 0, 0, 1, 1}, /* 4 */
  {1, 0, 1, 1, 0, 1, 1}, /* 5 */
  {1, 0, 1, 1, 1, 1, 1}, /* 6 */
  {1, 1, 1, 0, 0, 0, 0}, /* 7 */
  {1, 1, 1, 1, 1, 1, 1}, /* 8 */
  {1, 1, 1, 1, 0, 1, 1}, /* 9 */
  {1, 1, 0, 0, 1, 1, 1}, /* 10 = P */
  {1, 1, 1, 1, 1, 1, 0}, /* 11 = O */
  {1, 1, 1, 0, 1, 1, 1}, /* 12 = A */
  {1, 1, 1, 1, 0, 1, 1}  /* 13 = D */
};

int currentPlayer = 0;
int sets[2] = {0, 0};
int games[2] = {0, 0};
int points[2] = {0, 0};

int resetcounter=0;

// Deuce / advantage state (traditional tennis scoring)
bool deuceActive = false;   // true while the game is at 40-40 or in advantage
int advantagePlayer = -1;   // -1 = 40-40 (no one with advantage), 0 = Player 1 advantage, 1 = Player 2 advantage

// Match state (best of 3 sets: first player to win 2 sets wins the match)
bool matchOver = false;     // true when a player wins 2 sets (match finished)
int matchWinner = -1;       // 0 = Player 1 won the match, 1 = Player 2 won the match

// Conteo crudo de puntos del game en curso / tiebreak, y estado del tiebreak
int pointsTotalOne = 0;     // puntos crudos ganados por el Jugador 1 (game o tiebreak)
int pointsTotalTwo = 0;     // puntos crudos ganados por el Jugador 2 (game o tiebreak)
bool tiebreakActive = false;// true cuando el set llega a 6-6 y se juega tiebreak

// Declara variable gameMode
int gameMode; // se usaran los siguiente valores -> 1 = estándar, 2 = punto de oro

// Declaración readModeGame
int readModeGame();

LiquidCrystal_I2C lcd(0x27, 16, 2);



/**
 * @brief Escribe un valor (número o letra) en un display de 7 segmentos.
 * @description Activa los 7 segmentos según la tabla NUM_SEGS para representar el valor
 *              indicado y luego enciende (activándolo por LOW) el dígito seleccionado del
 *              conjunto multiplexado, volviéndolo a apagar al final (multiplexado).
 * @param digit  Índice del display a encender (0 a 9). Define qué dígito se ilumina.
 * @param number Valor a mostrar (0-13): 0-9 = números 0-9, 10=P, 11=O, 12=A, 13=D.
 * @return Ninguno (void).
 */
void writeDigit(int digit, int number) {
  // set up the segments
  for (int segment = 0; segment < 7; segment++) {
    digitalWrite(SEG_PINS[segment], NUM_SEGS[number][segment]);
  }
  // turn digit on
  digitalWrite(DIGIT_PINS[digit], LOW);
  // turn digit off
  digitalWrite(DIGIT_PINS[digit], HIGH);
}

/**
 * @brief Suma un set al jugador actual al pulsar el botón SET.
 * @description Lee el pin SET_PIN con antirrebote (detecta el flanco de bajada). Cuando se
 *              pulsa, incrementa el contador de sets del jugador actual; si supera 9, vuelve a 0.
 * @param No recibe parámetros (usa la variable global currentPlayer).
 * @return No devuelve nada (void).
 */
void checkSet() {
  static int oldSetState = HIGH;

  int setState = digitalRead(SET_PIN);
  if (setState != oldSetState) {
    if (setState == LOW)  {
      if (currentPlayer == 0) {
        sets[0] = sets[0] + 1;
        if (sets[0] > 9) sets[0] = 0;
      } else {
        sets[1] = sets[1] + 1;
        if (sets[1] > 9) sets[1] = 0;
      }
    }
    oldSetState = setState;
  }
  delay(20); // debounce
}

/**
 * @brief Suma un game al jugador indicado y aplica la lógica de set / tiebreak.
 * @description Incrementa los games del jugador y resuelve el fin del set según el
 *              reglamento (en ambos modos de juego): 6 games con 2 de diferencia, o
 *              7-5 / 5-7 desde la igualdad en 5-5. Si ambos llegan a 6-6 se activa el
 *              tiebreak (set por puntos hasta 7 con diferencia de 2).
 * @param player Jugador que ganó el game (0 o 1).
 * @return No devuelve nada (void).
 */
void addGame(int player) {
  games[player]++;

  // Durante un tiebreak no se suman más games: el contador queda en 6-6
  // hasta que los puntos del tiebreak definen el set.
  if (tiebreakActive) {
    return;
  }

  int opponent = 1 - player;

  // Regla de set (válida para estándar y punto de oro):
  //  - 6 games y 2 de diferencia => set ganado.
  //  - Desde 5-5 el set continúa hasta 7-5 / 5-7.
  //  - Iguales 6-6 => se juega tiebreak.
  if (games[player] >= 6 && (games[player] - games[opponent]) >= 2) {
    // Set ganado (ej: 6-4, 7-5)
    sets[player]++;
    games[0] = 0;
    games[1] = 0;
    tiebreakActive = false;
  } else if (games[player] == 6 && games[opponent] == 6) {
    // Iguales 6-6: se activa el tiebreak para definir el set
    tiebreakActive = true;
    pointsTotalOne = 0;
    pointsTotalTwo = 0;
    points[0] = 0;
    points[1] = 0;
    deuceActive = false;
    advantagePlayer = -1;
  }
}

/**
 * @brief Suma un game al jugador actual al pulsar el botón GAME.
 * @description Lee el pin GAME_PIN con antirrebote (detecta el flanco de bajada). Al pulsar,
 *              suma un game al jugador actual mediante addGame() (regla de set/tiebreak).
 * @param No recibe parámetros (usa la variable global currentPlayer).
 * @return No devuelve nada (void).
 */
void checkGame()  {
  static int oldGameState = HIGH;

  int gameState = digitalRead(GAME_PIN);
  if (gameState != oldGameState) {
    if (gameState == LOW)  {
      addGame(currentPlayer);  // suma el game y aplica la lógica de set/tiebreak
    }
    oldGameState = gameState;
  }
  delay(20); // debounce
}

/**
 * @brief Suma un game al jugador actual y, si corresponde, también un set.
 * @description Incrementa el contador de games del jugador activo; cuando supera cierto
 *              límite lo reinicia a 0 y suma +1 set. Se usa cuando un jugador gana un game
 *              por puntos ganados.
 * @param No recibe parámetros (usa la variable global currentPlayer).
 * @return No devuelve nada (void).
 */
void AddGame() {
  // Suma un game al jugador actual aplicando la regla de set/tiebreak
  addGame(currentPlayer);
}


/**
 * @brief Convierte el conteo de puntos de tenis en su marcador visible.
 * @description Traduce el número de puntos ganados en el game (0,1,2,3...) al valor de
 *              marcador tenístico: 0 -> 0, 1 -> 15, 2 -> 30, 3 o más -> 40.
 * @param count Cantidad de puntos ganados por el jugador en el game actual (int).
 * @return Valor de marcador correspondiente: 0, 15, 30 o 40 (int).
 */
int scoreValue(int count) {
  if (count <= 0) return 0;
  if (count == 1) return 15;
  if (count == 2) return 30;
  return 40; // count >= 3
}

/**
 * @brief Gestiona la suma de puntos según la modalidad de juego (estándar o punto de oro).
 * @description Lee el pin POINT_PIN con antirrebote y otorga el punto al jugador actual.
 *              En estándar se gana con >=4 puntos y 2 de ventaja, con deuce/ventaja (AD-40/40-AD).
 *              En punto de oro, al llegar a 40-40 el siguiente punto define el game.
 * @param No recibe parámetros (usa las variables globales del juego).
 * @return No devuelve nada (void).
 */
void checkPoint() {
  static int oldPointState = HIGH;

  int pointState = digitalRead(POINT_PIN);
  if (pointState != oldPointState) {
    if (pointState == LOW)  {
      // 1) Award the point to the current player
      if (currentPlayer == 0) {
        pointsTotalOne++;
      } else {
        pointsTotalTwo++;
      }

      // 2) MODO TIEBREAK (set igualado 6-6): se juega hasta 7 puntos con diferencia de 2
      if (tiebreakActive) {
        // Mostrar los puntos del tiebreak (números puros, no la escala 15/30/40)
        points[0] = pointsTotalOne;
        points[1] = pointsTotalTwo;

        // El tiebreak se gana con >=7 puntos y 2 de diferencia (si llega a 6-6 se continúa)
        bool tbWon =
          (pointsTotalOne >= 7 && (pointsTotalOne - pointsTotalTwo) >= 2) ||
          (pointsTotalTwo >= 7 && (pointsTotalTwo - pointsTotalOne) >= 2);

        if (tbWon) {
          // El ganador del tiebreak gana el set en juego (+1 set)
          points[0] = 0;
          points[1] = 0;
          pointsTotalOne = 0;
          pointsTotalTwo = 0;
          tiebreakActive = false;
          deuceActive = false;
          advantagePlayer = -1;
          sets[currentPlayer]++;   // +1 set al ganador del tiebreak
          games[0] = 0;
          games[1] = 0;
        }
      }
      // 3) MODO PUNTO DE ORO: en iguales 40-40 el siguiente punto define el game
      else if (gameMode == MODE_GOLDEN_POINT && deuceActive) {
        // El jugador que gana el punto de oro se lleva el game directamente
        points[0] = 0;
        points[1] = 0;
        pointsTotalOne = 0;
        pointsTotalTwo = 0;
        deuceActive = false;
        advantagePlayer = -1;
        AddGame();
      }
      // 3) MODO ESTÁNDAR: deuce con ventaja (AD-40 / 40-AD)
      else if (gameMode == MODE_STANDARD && deuceActive) {
        if (currentPlayer == advantagePlayer) {
          // El que tenía la ventaja gana el punto -> gana el game
          points[0] = 0;
          points[1] = 0;
          pointsTotalOne = 0;
          pointsTotalTwo = 0;
          deuceActive = false;
          advantagePlayer = -1;
          AddGame();
        } else if (advantagePlayer == -1) {
          // Iguales 40-40 -> el que gana toma la ventaja (AD-40 / 40-AD)
          advantagePlayer = currentPlayer;
        } else {
          // El oponente tenía la ventaja y la pierde -> vuelve a 40-40
          advantagePlayer = -1;
        }
      }
      // 4) Tanteo normal (0, 15, 30, 40): igual en ambas modalidades
      else {
        // Se gana el game con >=4 puntos y 2 de ventaja (regla de tenis)
        bool gameWon =
          (pointsTotalOne >= 4 && (pointsTotalOne - pointsTotalTwo) >= 2) ||
          (pointsTotalTwo >= 4 && (pointsTotalTwo - pointsTotalOne) >= 2);

        if (gameWon) {
          // El jugador que anotó el punto ganador suma +1 Game
          points[0] = 0;
          points[1] = 0;
          pointsTotalOne = 0;
          pointsTotalTwo = 0;
          deuceActive = false;
          advantagePlayer = -1;
          AddGame();
        } else {
          // Actualizar el marcador visible (0, 15, 30, 40)
          points[0] = scoreValue(pointsTotalOne);
          points[1] = scoreValue(pointsTotalTwo);

          // Al llegar ambos a 40 (>=3 puntos cada uno) se entra en 40-40 / deuce
          if (pointsTotalOne >= 3 && pointsTotalTwo >= 3) {
            deuceActive = true;
            advantagePlayer = -1;  // 40-40 (la ventaja se define con el siguiente punto en estándar)
          }
        }
      }
    }
    oldPointState = pointState;
  }
  delay(20); // debounce
}

/**
 * @brief Selecciona el jugador activo mediante los pulsadores.
 * @description Lee los pines PLAYER1_PIN y PLAYER2_PIN. Si se pulsa uno de ellos, asigna
 *              currentPlayer (0 o 1) y reinicia el contador de reset a 0.
 * @param No recibe parámetros.
 * @return No devuelve nada (void).
 */
void checkPlayer()  {
  if (digitalRead(PLAYER1_PIN) == LOW) {currentPlayer = 0;resetcounter=0;}
  if (digitalRead(PLAYER2_PIN) == LOW) {currentPlayer = 1;resetcounter=0;}
}

/**
 * @brief Actualiza los displays de 7 segmentos con los sets de ambos jugadores.
 * @description Escribe sets[0] en el dígito 0 y sets[1] en el dígito 5.
 * @param No recibe parámetros (usa el array global sets[]).
 * @return No devuelve nada (void).
 */
void updateSet()  {
  writeDigit(0, sets[0]);
  writeDigit(5, sets[1]);
}

/**
 * @brief Actualiza los displays de 7 segmentos con los games de ambos jugadores.
 * @description Separa decenas y unidades de cada game y los muestra en los dígitos
 *              1-2 (jugador 1) y 6-7 (jugador 2).
 * @param No recibe parámetros (usa el array global games[]).
 * @return No devuelve nada (void).
 */
void updateGame() {
  int gameHi[2] = {0, 0};
  int gameLo[2] = {0, 0};
  
  gameHi[0] = (games[0] % 100) / 10;   // tens
  gameHi[1] = (games[1] % 100) / 10;   // tens
  gameLo[0] = games[0] % 10;           // ones
  gameLo[1] = games[1] % 10;           // ones
  
  writeDigit(1, gameHi[0]);
  writeDigit(2, gameLo[0]);
  writeDigit(6, gameHi[1]);
  writeDigit(7, gameLo[1]);
}

/**
 * @brief Actualiza los displays de puntos de ambos jugadores.
 * @description En tiebreak (set 6-6) muestra los puntos puros (0 a 7+). En punto de oro
 *              con 40-40 muestra "PO-PO". En estándar con deuce/ventaja muestra AD-40,
 *              40-AD o 40-40. En caso contrario muestra el marcador normal (0,15,30,40)
 *              en los dígitos 3-4 (jugador 1) y 8-9 (jugador 2).
 * @param No recibe parámetros (usa points[], deuceActive, advantagePlayer, gameMode y tiebreakActive).
 * @return No devuelve nada (void).
 */
void updatePoint()  {
  // --- MODO TIEBREAK (set 6-6): muestra los puntos puros del tiebreak (0 a 7+) ---
  if (tiebreakActive) {
    int tbHi[2] = {0, 0};
    int tbLo[2] = {0, 0};
    tbHi[0] = (points[0] % 100) / 10;   // decenas
    tbHi[1] = (points[1] % 100) / 10;   // decenas
    tbLo[0] = points[0] % 10;           // unidades
    tbLo[1] = points[1] % 10;           // unidades
    writeDigit(3, tbHi[0]);
    writeDigit(4, tbLo[0]);
    writeDigit(8, tbHi[1]);
    writeDigit(9, tbLo[1]);
    return;
  }

  // --- MODO PUNTO DE ORO en 40-40: mostrar "PO-PO" ---
  if (gameMode == MODE_GOLDEN_POINT && deuceActive) {
    writeDigit(3, 10);  // P
    writeDigit(4, 11);  // O
    writeDigit(8, 10);  // P
    writeDigit(9, 11);  // O
    return;
  }

  // --- Deuce / advantage (estándar): AD-40, 40-AD or 40-40 ---
  if (deuceActive) {
    if (advantagePlayer == 0) {       // Player 1 in advantage: AD-40
      writeDigit(3, 12);  // A
      writeDigit(4, 13);  // D
      writeDigit(8, 4);   // 4
      writeDigit(9, 0);   // 0
    } else if (advantagePlayer == 1) { // Player 2 in advantage: 40-AD
      writeDigit(3, 4);   // 4
      writeDigit(4, 0);   // 0
      writeDigit(8, 12);  // A
      writeDigit(9, 13);  // D
    } else {                           // back to 40-40
      writeDigit(3, 4);   // 4
      writeDigit(4, 0);   // 0
      writeDigit(8, 4);   // 4
      writeDigit(9, 0);   // 0
    }
    return;
  }

  // --- Normal scoring (0, 15, 30, 40) ---
  int pointHi[2] = {0, 0};
  int pointLo[2] = {0, 0};
  pointHi[0] = (points[0] % 100) / 10;   // tens
  pointHi[1] = (points[1] % 100) / 10;   // tens
  pointLo[0] = points[0] % 10;           // ones
  pointLo[1] = points[1] % 10;           // ones
  writeDigit(3, pointHi[0]);
  writeDigit(4, pointLo[0]);
  writeDigit(8, pointHi[1]);
  writeDigit(9, pointLo[1]);
}

/**
 * @brief Actualiza el indicador del jugador activo en el LCD 1602.
 * @description Cuando cambia el jugador activo, limpia el LCD y muestra "Player 1" o
 *              "Player 2" junto a un marcador "(*)" para indicar quién está sumando puntos.
 * @param No recibe parámetros (usa la variable global currentPlayer).
 * @return No devuelve nada (void).
 */
void updatePlayer() {
  static int lastPlayer = -1;

  if (currentPlayer != lastPlayer)  {
    
    lastPlayer = currentPlayer;
    
    lcd.clear(); //LCD Clear

    if (currentPlayer == 0)  {
      lcd.setCursor(0, 0);
      lcd.print("Player 1");
      lcd.setCursor(13, 0);
    } else {
      
      lcd.setCursor(0, 1);
      lcd.print("Player 2");
      lcd.setCursor(13, 1);
    }
    lcd.print("(*)");
  }
}

/**
 * @brief Reinicia por completo el tanteador del partido.
 * @description Limpia el LCD y pone a 0 los puntos, games y sets de ambos jugadores,
 *              además de reiniciar el estado de deuce/ventaja.
 * @param No recibe parámetros.
 * @return No devuelve nada (void).
 */
void ResetScore(){
  //Clean all Variables
  lcd.clear();

  //Points on 0 values
  points[0] = 0; 
  points[1] = 0;

  //Games on 0 values
  games[0] = 0;
  games[1] = 0;

  //Sets on 0 values
  sets[0] = 0;
  sets[1] = 0;

  //Deuce / advantage state reset
  deuceActive = false;
  advantagePlayer = -1;

  //Match state reset (reactiva el tanteador para un nuevo partido)
  matchOver = false;
  matchWinner = -1;

  //Conteo de puntos del game / tiebreak reset
  pointsTotalOne = 0;
  pointsTotalTwo = 0;
  tiebreakActive = false;

  //Releer la modalidad de juego del switch PLAYMODE (el cambio se aplica al reiniciar)
  gameMode = readModeGame();

}


/**
 * @brief Controla el botón RESET con confirmación de doble pulsación.
 * @description Lee el pin RESET_PIN con antirrebote y cuenta las pulsaciones. Al llegar a 2,
 *              muestra "RESETING...", espera 5 s y llama a ResetScore() para borrar el marcador.
 * @param No recibe parámetros.
 * @return No devuelve nada (void).
 */
void CheckResetScore() {
  static int oldResetState = HIGH;
  int ResetState = digitalRead(RESET_PIN);
   
  if (ResetState != oldResetState ){

    resetcounter++;
    //Serial.println(" ");Serial.print("Resetcounter: ");Serial.println(resetcounter);
    lcd.clear();
    lcd.setCursor(currentPlayer,0);
    lcd.print ("2 times-> RESET");
    
    if (resetcounter ==2){//Two times on RESET... clean Scoreboard
      //Serial.println(" ");Serial.print("Resetcounter: ");Serial.println(resetcounter);
      lcd.clear();
      lcd.setCursor(currentPlayer,0);
      lcd.print ("RESETING...");
      delay(5000);    
      resetcounter = 0; ResetScore();

      delay(5000);
      lcd.clear(); //LCD Clear
      // Mostrar la modalidad de partido seteada antes de comenzar
      lcd.setCursor(0, 0);
      lcd.print("MODO:");
      lcd.setCursor(0, 1);

      pinMode(LED_STANDARD_PIN,OUTPUT);
      // Revision del modo de juego al momento de hacer Reset
      if (gameMode == MODE_GOLDEN_POINT) {
        lcd.print("PUNTO DE ORO");digitalWrite(LED_GOLDEN_PIN, HIGH);digitalWrite(LED_STANDARD_PIN, LOW);
      } else {
        lcd.print("ESTANDAR");digitalWrite(LED_STANDARD_PIN, HIGH);digitalWrite(LED_GOLDEN_PIN, LOW);
      }
      delay(3000);
      lcd.clear(); //LCD Clear

      // niciar partida, setea nuevamente el display player 1 (*)
      currentPlayer = 0;
      delay(3000);

    }
  
  }

}


/**
 * @brief Prueba todos los displays de 7 segmentos.
 * @description Enciende cada dígito (0 a 9) mostrando los números 0 a 9 respectivamente.
 *              Pensada para verificar el cableado; normalmente se llama comentada desde el loop.
 * @param No recibe parámetros.
 * @return No devuelve nada (void).
 */
void testDisplay()  {
  writeDigit(0, 0);
  writeDigit(1, 1);
  writeDigit(2, 2);
  writeDigit(3, 3);
  writeDigit(4, 4);
  writeDigit(5, 5);
  writeDigit(6, 6);
  writeDigit(7, 7);
  writeDigit(8, 8);
  writeDigit(9, 9);
}

// Declaración de showWinner()
void showWinner();

/**
 * @brief Comprueba si un jugador ha ganado el partido (llega a 2 sets).
 * @description Si algún jugador alcanza 2 sets, marca el partido como terminado, guarda al
 *              ganador y llama a showWinner() para mostrar el mensaje de victoria en el LCD.
 * @param No recibe parámetros (usa el array global sets[]).
 * @return No devuelve nada (void).
 */
void checkMatchWinner() {
  if (matchOver) return;                 // el partido ya terminó, no repetir
  if (sets[0] >= 2) {
    matchOver = true;
    matchWinner = 0;                     // Player 1 gana el partido
  } else if (sets[1] >= 2) {
    matchOver = true;
    matchWinner = 1;                     // Player 2 gana el partido
  }
  if (matchOver) {
    showWinner();                        // mostrar el ganador en el LCD
  }
}

/**
 * @brief Muestra el mensaje de ganador del partido en el LCD 1602.
 * @description Limpia el LCD y muestra "Player 1 (*)" o "Player 2 (*)" junto a "WIN!!!"
 *              según el valor de matchWinner.
 * @param No recibe parámetros (usa la variable global matchWinner).
 * @return No devuelve nada (void).
 */
void showWinner() {
  lcd.clear();
  if (matchWinner == 0) {                // Ganó Player 1, en caso de que matchWinner = 0
    lcd.setCursor(0, 0);
    lcd.print("Player 1");
    lcd.setCursor(13, 0);
    lcd.print("(*)");
    lcd.setCursor(4, 1);
    lcd.print("WIN!!!");
  } else {                               // Ganó Player 2, en caso de que matchWinner = 1
    lcd.setCursor(0, 1);
    lcd.print("Player 2");
    lcd.setCursor(13, 1);
    lcd.print("(*)");
    lcd.setCursor(4, 0);
    lcd.print("WIN!!!");
  }
}

/**
 * @brief Lee el switch PLAYMODE y devuelve la modalidad de juego seleccionada.
 * @description Según la conexión de los pines 34-GND (estándar) o 38-GND (punto de oro)
 *              determina la modalidad vigente. Siempre debe existir una sola opción;
 *              si por error se detectan ambas o ninguna, se mantiene la modalidad actual
 *              para que nunca queden los dos modos activos a la vez.
 * @param No recibe parámetros (usa los pines MODE_PIN_1 y MODE_PIN_2).
 * @return int: MODE_STANDARD o MODE_GOLDEN_POINT.
 */
int readModeGame() {
  bool standardSel = (digitalRead(MODE_PIN_1) == LOW); // conexión 34-GND
  bool goldenSel   = (digitalRead(MODE_PIN_2) == LOW); // conexión 38-GND

  if (standardSel && !goldenSel) return MODE_STANDARD;      // solo estándar
  if (goldenSel && !standardSel) return MODE_GOLDEN_POINT;  // solo punto de oro
  return gameMode;  // inválido/ambiguo: mantiene el modo previo
}


/**
 * @brief Configuración inicial del microcontrolador; se ejecuta una sola vez al encender.
 * @description Inicializa el LCD I2C, configura los pines de los pulsadores como entradas
 *              con pull-up y los de dígitos/segmentos como salidas, muestra la pantalla de
 *              inicio y arranca la comunicación Serial.
 * @param No recibe parámetros.
 * @return No devuelve nada (void).
 */
void setup() {
  lcd.init();
  // Declaracion de los pines del Arduino
  pinMode(SET_PIN, INPUT_PULLUP);
  pinMode(GAME_PIN, INPUT_PULLUP);
  pinMode(POINT_PIN, INPUT_PULLUP);
  pinMode(PLAYER1_PIN, INPUT_PULLUP);
  pinMode(PLAYER2_PIN, INPUT_PULLUP);
  pinMode(RESET_PIN, INPUT_PULLUP);
  
  pinMode(MODE_PIN_1, INPUT_PULLUP);
  pinMode(MODE_PIN_2, INPUT_PULLUP);

  pinMode(LED_GOLDEN_PIN,OUTPUT);
  pinMode(LED_STANDARD_PIN,OUTPUT);
  // (El pin común del switch va conectado a GND)

  for (int i = 0; i < 10; i++) {
    pinMode(DIGIT_PINS[i], OUTPUT);
    digitalWrite(DIGIT_PINS[i], HIGH);
  }
  for (int i = 0; i < 7; i++) {
    pinMode(SEG_PINS[i], OUTPUT);
    digitalWrite(SEG_PINS[i], LOW);
  }
  lcd.backlight();
  lcd.setCursor(0, 0);

  // Determinar la modalidad de juego según el switch PLAYMODE (34-GND o 38-GND)
  gameMode = readModeGame();

  //StartUp
  lcd.print(PLAYER_1_NAME);
  lcd.setCursor(0, 1);
  lcd.print(PLAYER_2_NAME);
  delay(5000);

  lcd.clear(); //LCD Clear
  lcd.setCursor(0, 0);
  lcd.print("Start in 5 secs");
  delay(5000);
  lcd.clear(); //LCD Clear

  // Mostrar la modalidad de partido seteada antes de comenzar
  lcd.setCursor(0, 0);
  lcd.print("MODO:");
  lcd.setCursor(0, 1);
  if (gameMode == MODE_GOLDEN_POINT) {
    lcd.print("PUNTO DE ORO");digitalWrite(LED_GOLDEN_PIN, HIGH);digitalWrite(LED_STANDARD_PIN, LOW);
  } else {
    lcd.print("ESTANDAR");digitalWrite(LED_STANDARD_PIN, HIGH);digitalWrite(LED_GOLDEN_PIN, LOW);
  }
  delay(3000);
  lcd.clear(); //LCD Clear
  Serial.begin(9600);  // Serial for debuggin, should be off on final to avoid delays
}

/**
 * @brief Bucle principal que se ejecuta de forma continua.
 * @description Revisa el reset y los pulsadores, y actualiza los displays de 7 segmentos
 *              y el LCD con el marcador actual en cada iteración.
 * @param No recibe parámetros.
 * @return No devuelve nada (void).
 */
void loop() {
  //testDisplay(); //To test ALL (8) segment displays
  CheckResetScore();    // Check Reset of Scoreboard

  // Mientras el partido no haya terminado, se siguen contando los puntos
  if (!matchOver) {
    checkPlayer();
    checkSet();         // lee botón SET  → modifica sets[]
    checkGame();        // lee botón GAME → addGame() → modifica games[]
    checkPoint();       // lee botón POINT → AddGame() / puntos → games[], sets[], tiebreak
    checkMatchWinner(); // Detecta si un jugador llegó a 2 sets (fin del partido)
  }

  // Si no hay ganador aún, se actualiza el marcador en los displays
  if (!matchOver) {
    updatePlayer();  // LCD
    updateSet();     // pinta digito 0 y 5
    updateGame();    // pinta digitos 1,2 y 6,7
    updatePoint();   // pinta digitos 3,4 y 8,9
  }
  // Si matchOver es true, showWinner() ya mostró el mensaje y los contadores quedan congelados
}
