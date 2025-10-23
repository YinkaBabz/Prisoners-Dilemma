/*
  prisoners_dilemma.cpp
  Console Prisoner's Dilemma: Human vs AI opponents (4 strategies)
  - 10 rounds
  - AI names are not explicit strategy labels
  - Rules and scoring explained before play
  - Final summary shows scores and reveals AI strategy
  - No external libraries required (uses C++ standard library only)
*/

#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include <cctype>
#include <chrono>

// ---------- Types & Constants ----------
enum class Move { Cooperate, Defect };
struct Scores { int human = 0; int ai = 0; };

const int ROUNDS = 10;     // number of rounds to play
// Payoff matrix (human perspective)
const int BOTH_COOPERATE = 3;
const int BOTH_DEFECT = 1;
const int HUMAN_COOP_AI_DEF = 0;  // human cooperates, ai defects
const int HUMAN_DEF_AI_COOP = 5;  // human defects, ai cooperates

// ---------- Utility helpers ----------
std::string moveToText(Move m) {
  return (m == Move::Cooperate) ? "C (Cooperate)" : "D (Defect)";
}
std::string toUpperTrim(const std::string &s) {
  std::string t;
  for (char c : s) if (!std::isspace((unsigned char)c)) t.push_back(std::toupper((unsigned char)c));
  return t;
}

// ---------- AI Strategy Identifiers ----------
enum class AIType { Peacemaker, Rebel, Mirror, Gambler };
struct AIInfo {
  AIType type;
  std::string displayName;   // the mysterious name shown to the player
  std::string revealedName;  // the "true" descriptive name revealed at the end
};

// ---------- AI Strategy Functions ----------
// Each AI function returns the AI's move for the given round.
// For Mirror (Tit-for-Tat), we pass the human's last move (if any).
Move aiPeacemaker() {
  return Move::Cooperate; // always cooperate
}
Move aiRebel() {
  return Move::Defect;    // always defect
}
Move aiMirror(const Move &humanLast) {
  // Tit-for-Tat: first round cooperate (humanLast unused), then copy human's previous.
  return humanLast; // expects humanLast to be initialized to Cooperate for round 1
}
Move aiGambler(std::mt19937 &rng) {
  std::uniform_int_distribution<int> d(0, 1);
  return d(rng) == 0 ? Move::Cooperate : Move::Defect;
}

// ---------- Payoff Calculation ----------
void applyPayoff(Move human, Move ai, Scores &s) {
  if (human == Move::Cooperate && ai == Move::Cooperate) {
    s.human += BOTH_COOPERATE;
    s.ai += BOTH_COOPERATE;
  } else if (human == Move::Cooperate && ai == Move::Defect) {
    s.human += HUMAN_COOP_AI_DEF;
    s.ai += HUMAN_DEF_AI_COOP;
  } else if (human == Move::Defect && ai == Move::Cooperate) {
    s.human += HUMAN_DEF_AI_COOP;
    s.ai += HUMAN_COOP_AI_DEF;
  } else { // both defect
    s.human += BOTH_DEFECT;
    s.ai += BOTH_DEFECT;
  }
}

// ---------- User Input ----------
Move getHumanMove(int round) {
  while (true) {
    std::cout << "Round " << round << " — Enter your move (C = Cooperate, D = Defect): ";
    std::string line;
    if (!std::getline(std::cin, line)) {
      // EOF or read error; treat as defect to continue safely
      return Move::Defect;
    }
    std::string v = toUpperTrim(line);
    if (v == "C" || v == "COOPERATE") return Move::Cooperate;
    if (v == "D" || v == "DEFECT")    return Move::Defect;
    std::cout << "  Invalid input. Please type C or D (or Cooperate/Defect).\n";
  }
}

// ---------- Game Flow ----------
int main() {
  // Seed RNG
  std::mt19937 rng(static_cast<unsigned int>(
    std::chrono::high_resolution_clock::now().time_since_epoch().count()));

  // AI roster (mysterious names shown to user)
  std::vector<AIInfo> ais = {
    { AIType::Peacemaker, "The Peacemaker", "Always Cooperate" },
    { AIType::Rebel,      "The Rebel",      "Always Defect" },
    { AIType::Mirror,     "The Mirror",     "Tit-for-Tat (Mirror)" },
    { AIType::Gambler,    "The Gambler",    "Random" }
  };

  // Welcome + short definition
  std::cout << "========== Prisoner's Dilemma — Console Demo ==========\n\n";
  std::cout << "Quick definition:\n";
  std::cout << "  The Prisoner's Dilemma is a classic game theory problem where two players\n"
               "  independently choose to Cooperate (C) or Defect (D). Payoffs depend on\n"
               "  both players' choices. Individual rationality can produce a worse\n"
               "  collective outcome than if both cooperated.\n\n";

  // Show rules and scoring
  std::cout << "Rules & Scoring (each round):\n";
  std::cout << "  Both cooperate    : You +3, AI +3\n";
  std::cout << "  You cooperate, AI defects : You +0, AI +5\n";
  std::cout << "  You defect, AI cooperates : You +5, AI +0\n";
  std::cout << "  Both defect       : You +1, AI +1\n\n";

  // Choose opponent
  std::cout << "Choose your opponent (pick the number). Names are intentionally vague:\n";
  for (size_t i = 0; i < ais.size(); ++i) {
    std::cout << "  " << (i+1) << ". " << ais[i].displayName << "\n";
  }
  std::cout << "Enter 1-" << ais.size() << ": ";
  int choice = 0;
  while (true) {
    std::string line;
    if (!std::getline(std::cin, line)) { std::cout << "\nInput error. Exiting.\n"; return 0; }
    try {
      choice = std::stoi(line);
    } catch (...) { choice = 0; }
    if (choice >= 1 && choice <= static_cast<int>(ais.size())) break;
    std::cout << "Please enter a valid opponent number (1-" << ais.size() << "): ";
  }
  AIInfo opponent = ais[choice - 1];

  // Match intro
  std::cout << "\nYou are matched against: " << opponent.displayName << "\n";
  std::cout << "Match length: " << ROUNDS << " rounds.\n";
  std::cout << "Remember: choose C (Cooperate) or D (Defect) each round.\n\n";
  std::cout << "Press Enter to begin...";
  std::string dummy;
  std::getline(std::cin, dummy);

  // Prepare variables for iterated play
  Scores total{0, 0};
  Move humanLast = Move::Cooperate; // for Tit-for-Tat seeding: start with Cooperate
  Move aiLast    = Move::Cooperate; 

  // Per-round log 
  std::vector<std::pair<Move, Move>> history;
  history.reserve(ROUNDS);

  // Play rounds
  for (int r = 1; r <= ROUNDS; ++r) {
    std::cout << "\n---------- Round " << r << " of " << ROUNDS << " ----------\n";
    // Get human move
    Move human = getHumanMove(r);

    // Decide AI move depending on strategy
    Move aiMove = Move::Cooperate;
    switch (opponent.type) {
      case AIType::Peacemaker:
        aiMove = aiPeacemaker();
        break;
      case AIType::Rebel:
        aiMove = aiRebel();
        break;
      case AIType::Mirror:
        // In round 1 humanLast is initialized to Cooperate (Tit-for-Tat starts by cooperating)
        aiMove = aiMirror(humanLast);
        break;
      case AIType::Gambler:
        aiMove = aiGambler(rng);
        break;
    }

    // Apply payoff
    Scores roundScores{0, 0};
    applyPayoff(human, aiMove, roundScores);
    total.human += roundScores.human;
    total.ai    += roundScores.ai;

    // Log and update last moves
    history.emplace_back(human, aiMove);
    humanLast = human;
    aiLast    = aiMove;

    // Round summary
    std::cout << "You chose: " << moveToText(human) << "   |   " << opponent.displayName << " chose: " << moveToText(aiMove) << "\n";
    std::cout << "Round result: You +" << roundScores.human << "   |   " << opponent.displayName << " +" << roundScores.ai << "\n";
    std::cout << "Running total: You = " << total.human << "   |   " << opponent.displayName << " = " << total.ai << "\n";
  }

  // Final summary
  std::cout << "\n========== Match Finished ==========\n";
  std::cout << "Final score: You = " << total.human << "   |   " << opponent.displayName << " = " << total.ai << "\n";
  if (total.human > total.ai) {
    std::cout << "Result: You WIN! Great job.\n";
  } else if (total.human < total.ai) {
    std::cout << "Result: You LOSE. Try another strategy.\n";
  } else {
    std::cout << "Result: DRAW. Well matched!\n";
  }

  // Reveal AI's true strategy
  std::cout << "\nOpponent reveal: " << opponent.displayName << "  ->  " << opponent.revealedName << "\n";

  // Show per-round log for reflection
  std::cout << "\nPer-round moves (You | Opponent):\n";
  for (size_t i = 0; i < history.size(); ++i) {
    std::cout << "  Round " << (i+1) << ": " << (history[i].first == Move::Cooperate ? "C" : "D")
              << " | " << (history[i].second == Move::Cooperate ? "C" : "D") << "\n";
  }

  std::cout << "\nThanks for playing! Press Enter to exit.";
  std::getline(std::cin, dummy);
  return 0;
}