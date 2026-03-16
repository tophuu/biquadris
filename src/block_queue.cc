export module block_queue;

import types;
import blocks;
import level;
import <memory>;

export class BlockQueue {
  std::shared_ptr<LevelProfile> level_;
  std::unique_ptr<Block> current_;
  std::unique_ptr<Block> next_;
  int ownerLevel_{0};

public:
  BlockQueue(std::shared_ptr<LevelProfile> lvl) : level_{std::move(lvl)} {
    ownerLevel_ = level_->level();
  }

  void setLevel(std::shared_ptr<LevelProfile> lvl) {
    level_ = std::move(lvl);
    ownerLevel_ = level_->level();
    next_.reset(); // refresh next block using the new level policy
    refill();
  }

  //check if its ready to be used in game
  bool ready() const { return static_cast<bool>(current_); }

  Block *current() const { return current_.get(); }

  std::unique_ptr<Block> take() { return std::move(current_); }

 //for force effect
  void setCurrent(std::unique_ptr<Block> blk) { current_ = std::move(blk); }

  //refill the queue with the next block
  void refill() {
    ownerLevel_ = level_->level();
    if (!next_)
      next_ = level_->nextBlock(ownerLevel_);
    if (!current_) {
      current_ = std::move(next_);
      next_ = level_->nextBlock(ownerLevel_);
    }
  }

  const Block *peekNext() const { return next_.get(); }
};
