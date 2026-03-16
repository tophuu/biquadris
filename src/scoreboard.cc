export module scoreboard;

export class ScoreBoard {
  int current_{0};
  int high_{0};

public:
  void resetCurrent() { current_ = 0; }
  void addLines(int level, int lines) {
    int delta = (level + lines) * (level + lines);
    current_ += delta;
    updateHigh();
  }
  void addBlockBonus(int spawnLevel) {
    int delta = (spawnLevel + 1) * (spawnLevel + 1);
    current_ += delta;
    updateHigh();
  }

  int current() const { return current_; }
  int high() const { return high_; }

private:
  void updateHigh() {
    if (current_ > high_)
      high_ = current_;
  }
};
