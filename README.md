

---

# 🎮 Tic Tac Toe with Arduino Nano + TFT Display

This project implements the classic **Tic Tac Toe (3x3 game)** on an **Arduino Nano** using a **1.8" TFT ST7735 display**.
The Arduino plays against the human player using the **Minimax Algorithm**, making it **impossible to beat**.
A **potentiometer** connected to **A0** is used to navigate the board and select positions.

---

## 🧠 How the Minimax Algorithm Works (Deep Explanation)

The **Minimax Algorithm** is a recursive strategy used in decision-making and game theory.
It ensures that the AI always chooses the best possible move, assuming the opponent also plays optimally.

### Step 1 — Represent the Game Tree

* Each **node** in the tree is a possible state of the Tic Tac Toe board.
* From the current state, all **possible moves** are generated (AI or human).

### Step 2 — Assign Scores to Terminal States

* If the AI **wins** → **+10**
* If the human **wins** → **-10**
* If it’s a **draw** → **0**

### Step 3 — Recursive Evaluation

* If it’s the AI’s turn → it tries to **maximize** the score.
* If it’s the human’s turn → it tries to **minimize** the score.

This recursion continues until a **terminal state** (win/lose/draw) is reached.

### Step 4 — Backtracking the Best Move

* After all outcomes are simulated, the AI chooses the **move with the best guaranteed score**.
* This ensures the AI cannot lose, because it always accounts for the opponent’s best possible response.

📌 In practice: The Minimax algorithm explores all possibilities, backtracks with scores, and ensures the **AI always makes the optimal move**.

---

## 🎲 How the Game Works (User Interaction)

1. **Starting the Game**

   * The TFT shows a 3×3 grid.
   * The player uses the **potentiometer** to move a selection cursor between the 9 cells.

2. **Selecting a Box**

   * The cursor moves continuously as the potentiometer value changes.
   * Once the potentiometer is positioned over the desired cell, the player must **hold it steady**.

3. **Move Validation**

   * If the potentiometer position remains unchanged for **2 seconds**, the Arduino validates the choice and places the player’s symbol (❌).
   * If the chosen cell is already occupied, the move is ignored, and the cursor can be moved again.

4. **AI’s Turn**

   * The Arduino calculates the **best move using Minimax** and places its symbol (⭕).

5. **Winning Condition**

   * First player to align 3 symbols (row, column, or diagonal) wins.
   * If all cells are filled without a winner → **Draw**.

6. **End of Game**

   * A message is displayed on the TFT:

     * `"You Win 🎉"`
     * `"AI Wins 🤖"`
     * `"Draw ⚖️"`

---

## 🔌 Hardware Connections

### Components

* **Arduino Nano**
* **TFT 1.8" ST7735 display**
* **10kΩ Potentiometer**

### Wiring Table

| Arduino Nano Pin | TFT ST7735 Pin |
| ---------------- | -------------- |
| D10              | CS             |
| D9               | DC             |
| D8               | RST            |
| D11 (MOSI)       | SDA            |
| D13 (SCK)        | SCL            |
| 5V               | VCC            |
| GND              | GND            |

**Potentiometer → Arduino Nano**

* Middle pin → **A0**
* One side → **5V**
* Other side → **GND**

---

##  Wiring Diagram

![Tic Tac Toe Arduino Nano Wiring](https://thesolaruniverse.wordpress.com/wp-content/uploads/2019/12/056_fig_02_96.jpg
)

---

## ▶️ How to Use

1. Connect Arduino Nano, TFT, and potentiometer as described.
2. Upload the provided sketch.
3. Use the potentiometer to move the cursor.
4. Hold the potentiometer steady for **2 seconds** to confirm your move.
5. Play against the AI — it uses **Minimax**, so it will never lose!

---

## 📂 Project Files

* `tic_tac_toe.ino` → Main Arduino sketch
* `README.md` → Project documentation
* `wiring.png` → Connection diagram

---

## 📜 License

This project is open-source under the MIT License.

---
