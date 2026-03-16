module player;

import types;
import blocks;
import board;
import block_queue;
import level;
import scoreboard;
import effects;
import <memory>;
import <random>;

// Player 
Player::Player(std::shared_ptr<LevelProfile> level)
    : level_{std::move(level)}, queue_{level_} {
  board_.attachTracker(&lifecycle_);
  queue_.refill();
  ensureCurrent();
}

void Player::beginTurn() { effects_.tickTurnBoundary(); }
void Player::endTurn() { effects_.tickTurnBoundary(); }

void Player::enableSequence(SequenceSource source) {
  level_->enableSequence(std::move(source));
  queue_.setLevel(level_);
}

void Player::useRandom() {
  level_->useRandom();
  queue_.setLevel(level_);
}

void Player::setLevel(std::shared_ptr<LevelProfile> lvl) {
  level_ = std::move(lvl);
  queue_.setLevel(level_);
}

void Player::levelUp() {
  setLevel(makeLevel(std::min(levelValue() + 1, 4), static_cast<int>(std::random_device{}())));
}

void Player::levelDown() {
  setLevel(makeLevel(std::max(levelValue() - 1, 0), static_cast<int>(std::random_device{}())));
}

bool Player::move(Direction dir, int steps) {
  bool any = false;
  for (int i = 0; i < steps; ++i) {
    if (board_.translate(dir)) {
      any = true;
    }
  }
  applyPostMoveGravity();
  return any;
}

bool Player::rotate(Rotation rot, int times) {
  bool any = false;
  for (int i = 0; i < times; ++i) {
    any = board_.rotate(rot) || any;
  }
  applyPostMoveGravity();
  return any;
}

DropSummary Player::drop() {
  DropSummary summary = board_.hardDrop();
  if (summary.lost) {
    lost_ = true;
    return summary;
  }
  if (summary.linesCleared > 0) {
    score_.addLines(level_->level(), summary.linesCleared);
  }
  for (int lvl : summary.clearedBlockLevels) {
    score_.addBlockBonus(lvl);
  }
  level_->onBlockPlaced(summary.linesCleared);
  lifecycle_.onAnotherDrop();
  board_.removeBlocks(lifecycle_.expiredBlocks());
  if (level_->shouldDropStar()) {
    auto star = makeBlock(BlockType::Star, LifecycleTag{level_->level(), 0, 0});
    board_.spawn(std::move(star));
    auto starSummary = board_.hardDrop();
    summary.linesCleared += starSummary.linesCleared;
    for (auto lvl : starSummary.clearedBlockLevels) {
      score_.addBlockBonus(lvl);
    }
    if (starSummary.linesCleared > 0) {
      score_.addLines(level_->level(), starSummary.linesCleared);
    }
    score_.addBlockBonus(level_->level());
  }
  effects_.onDrop(board_);
  queue_.refill();
  if (!board_.hasCurrent()) {
    ensureCurrent();
  }
  if (board_.lost())
    lost_ = true;
  return summary;
}

bool Player::force(BlockType type) {
  auto forced = makeBlock(type, LifecycleTag{level_->level(), 0, 0});
  if (!board_.spawn(std::move(forced))) {
    lost_ = true;
    return false;
  }
  queue_.setCurrent(std::unique_ptr<Block>{});
  queue_.refill();
  return true;
}

void Player::applyBlind() { effects_.push(makeBlindEffect()); }
void Player::applyHeavy() { effects_.push(makeHeavyEffect()); }

void Player::reset(bool keepHighScore) {
  (void)keepHighScore;
  board_.reset();
  lifecycle_ = BlockLifecycleTracker{};
  score_.resetCurrent();
  lost_ = false;
  queue_.refill();
  ensureCurrent();
}

const Block *Player::nextBlock() const { return queue_.peekNext(); }

bool Player::ensureCurrent() {
  if (board_.hasCurrent())
    return true;
  queue_.refill();
  auto blk = queue_.take();
  if (!blk) {
    lost_ = true;
    return false;
  }
  if (!board_.spawn(std::move(blk))) {
    lost_ = true;
    return false;
  }
  return true;
}

void Player::applyPostMoveGravity() {
  int extra = level_->isHeavy() ? 1 : 0;
  extra += effects_.onMove(board_);
  if (extra > 0) {
    if (!board_.softDrop(extra)) {
      drop();
    }
  }
}

// TurnManager 
void TurnManager::nextTurn() { active_ = 1 - active_; }

void TurnManager::onDropResult(const DropSummary &info) {
  if (info.linesCleared >= 2) {
    pendingSpecial_ = true;
  } else {
    nextTurn();
  }
}

void TurnManager::resolveSpecial() {
  pendingSpecial_ = false;
  nextTurn();
}

