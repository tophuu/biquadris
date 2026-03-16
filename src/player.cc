export module player;

import types;
import blocks;
import board;
import block_queue;
import level;
import scoreboard;
import effects;
import <memory>;
import <random>;

// Player - represents a player in the game
export class Player {
  Board board_;
  ScoreBoard score_;
  BlockLifecycleTracker lifecycle_;
  std::shared_ptr<LevelProfile> level_;
  BlockQueue queue_;
  EffectPipeline effects_;
  bool lost_{false};

public:
  Player(std::shared_ptr<LevelProfile> level);

  Board &board() { return board_; }
  Board const &board() const { return board_; }
  ScoreBoard &score() { return score_; }
  ScoreBoard const &score() const { return score_; }
  EffectPipeline &effects() { return effects_; }
  EffectPipeline const &effects() const { return effects_; }
  int levelValue() const { return level_->level(); }
  bool isLost() const { return lost_; }

  void beginTurn();
  void endTurn();
  void enableSequence(SequenceSource source);
  void useRandom();
  void setLevel(std::shared_ptr<LevelProfile> lvl);
  void levelUp();
  void levelDown();
  bool move(Direction dir, int steps);
  bool rotate(Rotation rot, int times);
  DropSummary drop();
  bool force(BlockType type);
  void applyBlind();
  void applyHeavy();
  void reset(bool keepHighScore = true);
  const Block *nextBlock() const;

private:
  bool ensureCurrent();
  void applyPostMoveGravity();
};

// TurnManager - manages turn alternation between players
export class TurnManager {
  int active_{0};
  bool pendingSpecial_{false};

public:
  int activePlayer() const { return active_; }
  int opponent() const { return 1 - active_; }
  void nextTurn();
  void onDropResult(const DropSummary &info);
  bool needsSpecialAction() const { return pendingSpecial_; }
  void resolveSpecial();
};
