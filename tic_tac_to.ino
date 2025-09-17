#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

// TFT Display pins for Arduino Nano
#define TFT_CS     10
#define TFT_RST    8
#define TFT_DC     9

// Potentiometer pin
#define POT_PIN    A0

// Colors
#define BLACK    0x0000
#define BLUE     0x001F
#define RED      0xF800
#define GREEN    0x07E0
#define CYAN     0x07FF
#define MAGENTA  0xF81F
#define YELLOW   0xFFE0
#define WHITE    0xFFFF
#define ORANGE   0xFD20
#define PURPLE   0x8010

// Initialize display (128x160)
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// Game variables
enum GameState {
  START_SCREEN,
  PLAYING,
  WINNING_ANIMATION,
  GAME_OVER
};

GameState gameState = START_SCREEN;
int board[3][3];  // 0 = empty, 1 = X (Human), 2 = O (AI)
int currentPlayer = 1;  // 1 = Human (X), 2 = AI (O)
int selectedPosition = 0;  // 0-8 for the 9 positions
int lastSelectedPosition = -1;
int lastPotValue = -1;
unsigned long lastMoveTime = 0;
const unsigned long MOVE_DELAY = 2000;  // 2 seconds
int winner = 0;  // 0 = no winner, 1 = X wins, 2 = O wins, 3 = draw
int humanWins = 0, aiWins = 0, draws = 0;
unsigned long animationStart = 0;

// Display constants for 128x160
const int GRID_START_X = 14;
const int GRID_START_Y = 25;
const int CELL_SIZE = 33;

void setup() {
  Serial.begin(9600);
  
  // Initialize TFT for 128x160
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);  // Portrait orientation for 128x160
  tft.fillScreen(BLACK);
  
  // Initialize game
  initializeBoard();
  showAtariStartScreen();
}

void loop() {
  int potValue = analogRead(POT_PIN);
  
  // Reduce potentiometer fluctuations
  if (abs(potValue - lastPotValue) < 15) {
    potValue = lastPotValue;
  } else {
    lastPotValue = potValue;
  }
  
  switch (gameState) {
    case START_SCREEN:
      handleStartScreen(potValue);
      break;
      
    case PLAYING:
      if (currentPlayer == 1) {  // Human turn
        handleHumanTurn(potValue);
      } else {  // AI turn
        handleAITurn();
      }
      break;
      
    case WINNING_ANIMATION:
      handleWinningAnimation();
      break;
      
    case GAME_OVER:
      handleGameOver(potValue);
      break;
  }
  
  delay(50);  // Small delay for stability
}

void showAtariStartScreen() {
  tft.fillScreen(BLACK);
  
  // Retro border
  tft.drawRect(2, 2, 124, 156, WHITE);
  tft.drawRect(3, 3, 122, 154, CYAN);
  
  // Title with retro styling
  tft.setTextColor(YELLOW);
  tft.setTextSize(2);
  tft.setCursor(15, 15);
  tft.println("TIC-TAC");
  tft.setCursor(30, 35);
  tft.println("-TOE-");
  
  // Subtitle
  tft.setTextColor(MAGENTA);
  tft.setTextSize(1);
  tft.setCursor(25, 55);
  tft.println("ATARI STYLE");
  
  // VS Computer
  tft.setTextColor(GREEN);
  tft.setTextSize(1);
  tft.setCursor(35, 75);
  tft.println("VS COMPUTER");
  
  // Instructions box
  tft.drawRect(10, 90, 108, 45, WHITE);
  tft.setTextColor(WHITE);
  tft.setTextSize(1);
  tft.setCursor(15, 95);
  tft.println("INSTRUCTIONS:");
  tft.setCursor(15, 105);
  tft.println("Turn pot to select");
  tft.setCursor(15, 115);
  tft.println("Wait 2sec = move");
  tft.setCursor(15, 125);
  tft.println("You=X, Computer=O");
  
  // Flashing start text
  static bool flashState = false;
  static unsigned long flashTime = 0;
  if (millis() - flashTime > 500) {
    flashState = !flashState;
    flashTime = millis();
    
    tft.fillRect(10, 140, 108, 15, BLACK);
    if (flashState) {
      tft.setTextColor(RED);
      tft.setTextSize(1);
      tft.setCursor(20, 145);
      tft.println(">>> TURN POT <<<");
    }
  }
}

void handleStartScreen(int potValue) {
  static bool hasMovedPot = false;
  static unsigned long lastUpdate = 0;
  
  // Update flashing text
  if (millis() - lastUpdate > 2000) {
    showAtariStartScreen();
    lastUpdate = millis();
  }
  
  if (potValue > 100) {  // Pot has been moved
    hasMovedPot = true;
  }
  
  if (hasMovedPot && potValue < 50) {  // Pot returned to start position
    gameState = PLAYING;
    initializeBoard();
    drawFullGame();
    lastMoveTime = millis();
  }
}

void initializeBoard() {
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      board[i][j] = 0;
    }
  }
  currentPlayer = 1;  // Human starts
  selectedPosition = 0;
  lastSelectedPosition = -1;
  winner = 0;
}

void handleHumanTurn(int potValue) {
  // Map potentiometer value to position (0-8)
  int newPosition = map(potValue, 0, 1023, 0, 9);
  newPosition = constrain(newPosition, 0, 9);
  
  // Check if position changed
  if (newPosition != selectedPosition) {
    // Clear old highlight
    if (lastSelectedPosition != -1) {
      clearHighlight(lastSelectedPosition);
    }
    
    selectedPosition = newPosition;
    lastMoveTime = millis();
    
    // Draw new highlight
    highlightPosition(selectedPosition);
    lastSelectedPosition = selectedPosition;
  }
  
  // Check if 2 seconds have passed without changing position
  if (millis() - lastMoveTime >= MOVE_DELAY) {
    makeHumanMove();
  }
}

void makeHumanMove() {
  int row = selectedPosition / 3;
  int col = selectedPosition % 3;
  
  // Check if position is empty
  if (board[row][col] == 0) {
    board[row][col] = 1;  // Human is X
    
    // Clear highlight and draw X
    clearHighlight(selectedPosition);
    drawPiece(row, col, 1);
    
    // Check for winner
    winner = checkWinner();
    
    if (winner != 0) {
      updateScore();
      gameState = WINNING_ANIMATION;
      animationStart = millis();
      return;
    }
    
    // Switch to AI
    currentPlayer = 2;
    updateTurnDisplay();
    
    // Small delay before AI move
    delay(500);
  }
  
  // Reset timer
  lastMoveTime = millis();
}

void handleAITurn() {
  // AI makes move using minimax
  int bestMove = getBestMove();
  
  if (bestMove != -1) {
    int row = bestMove / 3;
    int col = bestMove % 3;
    
    board[row][col] = 2;  // AI is O
    drawPiece(row, col, 2);
    
    // Check for winner
    winner = checkWinner();
    
    if (winner != 0) {
      updateScore();
      gameState = WINNING_ANIMATION;
      animationStart = millis();
      return;
    }
    
    // Switch back to human
    currentPlayer = 1;
    updateTurnDisplay();
  }
  
  lastMoveTime = millis();
}

void handleWinningAnimation() {
  unsigned long elapsed = millis() - animationStart;
  
  if (elapsed < 3000) {  // 3 second animation
    // Flashing winner announcement
    static bool flashState = false;
    static unsigned long flashTime = 0;
    
    if (millis() - flashTime > 300) {
      flashState = !flashState;
      flashTime = millis();
      
      // Clear announcement area
      tft.fillRect(0, 125, 128, 25, BLACK);
      
      if (flashState) {
        tft.setTextSize(1);
        tft.setCursor(25, 130);
        
        if (winner == 1) {
          tft.setTextColor(GREEN);
          tft.println("PLAYER WINS!");
          
          // Animate counting up
          static int countingUp = 0;
          if (countingUp < humanWins) {
            countingUp++;
            updateScoreDisplay();
          }
        } else if (winner == 2) {
          tft.setTextColor(RED);
          tft.println("AI WINS!");
          
          // Animate counting up
          static int countingUp = 0;
          if (countingUp < aiWins) {
            countingUp++;
            updateScoreDisplay();
          }
        } else if (winner == 3) {
          tft.setTextColor(YELLOW);
          tft.println("DRAW!");
        }
        
        tft.setTextColor(WHITE);
        tft.setCursor(15, 140);
        tft.println("Move pot to continue");
      }
    }
  } else {
    gameState = GAME_OVER;
  }
}

int getBestMove() {
  int bestScore = -1000;
  int bestMove = -1;
  
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (board[i][j] == 0) {
        board[i][j] = 2;  // AI move
        int score = minimax(false, 5);
        board[i][j] = 0;  // Undo move
        
        if (score > bestScore) {
          bestScore = score;
          bestMove = i * 3 + j;
        }
      }
    }
  }
  
  return bestMove;
}

int minimax(bool isMaximizing, int depth) {
  int result = checkWinner();
  
  if (result == 2) return 10 - depth;  // AI wins
  if (result == 1) return depth - 10;  // Human wins
  if (result == 3) return 0;           // Draw
  
  if (isMaximizing) {
    int bestScore = -1000;
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 3; j++) {
        if (board[i][j] == 0) {
          board[i][j] = 2;
          int score = minimax(false, depth + 1);
          board[i][j] = 0;
          bestScore = max(score, bestScore);
        }
      }
    }
    return bestScore;
  } else {
    int bestScore = 1000;
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 3; j++) {
        if (board[i][j] == 0) {
          board[i][j] = 1;
          int score = minimax(true, depth + 1);
          board[i][j] = 0;
          bestScore = min(score, bestScore);
        }
      }
    }
    return bestScore;
  }
}

void drawFullGame() {
  tft.fillScreen(BLACK);
  
  // Draw grid with position numbers
  drawGridWithNumbers();
  
  // Draw all pieces
  drawAllPieces();
  
  // Draw turn and score info
  drawGameInfo();
}

void drawGridWithNumbers() {
  // Draw outer border
  tft.drawRect(GRID_START_X - 1, GRID_START_Y - 1, CELL_SIZE * 3 + 2, CELL_SIZE * 3 + 2, WHITE);
  
  // Draw grid lines
  for (int i = 0; i <= 3; i++) {
    // Vertical lines
    tft.drawLine(GRID_START_X + i * CELL_SIZE, GRID_START_Y, 
                 GRID_START_X + i * CELL_SIZE, GRID_START_Y + CELL_SIZE * 3, WHITE);
    // Horizontal lines
    tft.drawLine(GRID_START_X, GRID_START_Y + i * CELL_SIZE, 
                 GRID_START_X + CELL_SIZE * 3, GRID_START_Y + i * CELL_SIZE, WHITE);
  }
  
  // Draw position numbers in empty cells
  tft.setTextSize(1);
  tft.setTextColor(CYAN);
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (board[i][j] == 0) {
        int x = GRID_START_X + j * CELL_SIZE + 3;
        int y = GRID_START_Y + i * CELL_SIZE + 3;
        tft.setCursor(x, y);
        tft.print(i * 3 + j);
      }
    }
  }
}

void drawAllPieces() {
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (board[i][j] != 0) {
        drawPiece(i, j, board[i][j]);
      }
    }
  }
}

void drawPiece(int row, int col, int player) {
  int centerX = GRID_START_X + col * CELL_SIZE + CELL_SIZE / 2;
  int centerY = GRID_START_Y + row * CELL_SIZE + CELL_SIZE / 2;
  
  // Clear the cell first
  tft.fillRect(GRID_START_X + col * CELL_SIZE + 1, GRID_START_Y + row * CELL_SIZE + 1, 
               CELL_SIZE - 2, CELL_SIZE - 2, BLACK);
  
  if (player == 1) {  // X
    drawX(centerX, centerY, 12, GREEN);
  } else if (player == 2) {  // O
    drawO(centerX, centerY, 10, YELLOW);
  }
}

void drawX(int centerX, int centerY, int size, uint16_t color) {
  for (int i = 0; i < 3; i++) {
    tft.drawLine(centerX - size + i, centerY - size, centerX + size + i, centerY + size, color);
    tft.drawLine(centerX + size - i, centerY - size, centerX - size - i, centerY + size, color);
  }
}

void drawO(int centerX, int centerY, int radius, uint16_t color) {
  for (int i = 0; i < 3; i++) {
    tft.drawCircle(centerX, centerY, radius + i, color);
  }
}

void highlightPosition(int pos) {
  int row = pos / 3;
  int col = pos % 3;
  
  if (board[row][col] == 0) {  // Only highlight empty cells
    int x = GRID_START_X + col * CELL_SIZE;
    int y = GRID_START_Y + row * CELL_SIZE;
    
    // Draw highlight border
    tft.drawRect(x + 1, y + 1, CELL_SIZE - 2, CELL_SIZE - 2, MAGENTA);
    tft.drawRect(x + 2, y + 2, CELL_SIZE - 4, CELL_SIZE - 4, MAGENTA);
  }
}

void clearHighlight(int pos) {
  int row = pos / 3;
  int col = pos % 3;
  
  if (board[row][col] == 0) {  // Only clear empty cells
    int x = GRID_START_X + col * CELL_SIZE;
    int y = GRID_START_Y + row * CELL_SIZE;
    
    // Clear highlight and redraw cell
    tft.fillRect(x + 1, y + 1, CELL_SIZE - 2, CELL_SIZE - 2, BLACK);
    
    // Redraw position number
    tft.setTextSize(1);
    tft.setTextColor(CYAN);
    tft.setCursor(x + 3, y + 3);
    tft.print(pos);
  }
}

void drawGameInfo() {
  // Turn info
  updateTurnDisplay();
  
  // Score info with better layout
  updateScoreDisplay();
}

void updateTurnDisplay() {
  // Clear turn area
  tft.fillRect(0, 5, 128, 15, BLACK);
  
  tft.setTextSize(1);
  tft.setCursor(5, 8);
  tft.setTextColor(WHITE);
  tft.print("Turn: ");
  
  if (currentPlayer == 1) {
    tft.setTextColor(GREEN);
    tft.print("PLAYER (X)");
  } else {
    tft.setTextColor(YELLOW);
    tft.print("AI (O)");
  }
}

void updateScoreDisplay() {
  // Clear score area
  tft.fillRect(0, 150, 128, 10, BLACK);
  
  tft.setTextSize(1);
  tft.setTextColor(WHITE);
  tft.setCursor(5, 152);
  tft.print("P:");
  tft.setTextColor(GREEN);
  tft.print(humanWins);
  
  tft.setTextColor(WHITE);
  tft.print(" AI:");
  tft.setTextColor(YELLOW);
  tft.print(aiWins);
  
  tft.setTextColor(WHITE);
  tft.print(" D:");
  tft.setTextColor(CYAN);
  tft.print(draws);
}

int checkWinner() {
  // Check rows
  for (int i = 0; i < 3; i++) {
    if (board[i][0] != 0 && board[i][0] == board[i][1] && board[i][1] == board[i][2]) {
      return board[i][0];
    }
  }
  
  // Check columns
  for (int j = 0; j < 3; j++) {
    if (board[0][j] != 0 && board[0][j] == board[1][j] && board[1][j] == board[2][j]) {
      return board[0][j];
    }
  }
  
  // Check diagonals
  if (board[0][0] != 0 && board[0][0] == board[1][1] && board[1][1] == board[2][2]) {
    return board[0][0];
  }
  
  if (board[0][2] != 0 && board[0][2] == board[1][1] && board[1][1] == board[2][0]) {
    return board[0][2];
  }
  
  // Check for draw
  bool boardFull = true;
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (board[i][j] == 0) {
        boardFull = false;
        break;
      }
    }
    if (!boardFull) break;
  }
  
  if (boardFull) {
    return 3;  // Draw
  }
  
  return 0;  // No winner yet
}

void updateScore() {
  if (winner == 1) {
    humanWins++;
  } else if (winner == 2) {
    aiWins++;
  } else if (winner == 3) {
    draws++;
  }
}

void handleGameOver(int potValue) {
  static unsigned long gameOverTime = millis();
  static bool hasMovedPot = false;
  
  if (potValue > 100) {  // Pot has been moved
    hasMovedPot = true;
  }
  
  // Wait at least 1 second before allowing restart
  if (millis() - gameOverTime > 1000 && hasMovedPot && potValue < 50) {
    gameState = PLAYING;
    initializeBoard();
    drawFullGame();
    hasMovedPot = false;
    gameOverTime = millis();
    lastMoveTime = millis();
  }
}