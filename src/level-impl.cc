module level;

import types;
import blocks;
import <vector>;
import <string>;
import <fstream>;
import <sstream>;
import <random>;
import <memory>;
import <optional>;

// SequenceSource
SequenceSource::SequenceSource(std::string const &file) { load(file); }

bool SequenceSource::load(std::string const &file) {
  sequence_.clear();
  idx_ = 0;
  std::ifstream in{file};
  if (!in)
    return false;
  std::string token;
  while (in >> token) {
    auto type = parseType(token);
    if (type)
      sequence_.push_back(*type);
  }
  return !sequence_.empty();
}

BlockType SequenceSource::next() {
  if (sequence_.empty())
    return BlockType::I;
  BlockType t = sequence_[idx_];
  idx_ = (idx_ + 1) % sequence_.size();
  return t;
}

std::optional<BlockType> SequenceSource::parseType(std::string const &t) {
  if (t == "I") return BlockType::I;
  if (t == "J") return BlockType::J;
  if (t == "L") return BlockType::L;
  if (t == "O") return BlockType::O;
  if (t == "S") return BlockType::S;
  if (t == "Z") return BlockType::Z;
  if (t == "T") return BlockType::T;
  if (t == "Star" || t == "*") return BlockType::Star;
  return std::nullopt;
}

// LevelProfile
LevelProfile::LevelProfile(int level, int seed) : level_{level}, rng_{static_cast<unsigned>(seed)} {}

std::unique_ptr<Block> LevelProfile::nextBlock(int spawnLevel) {
  BlockType type = pickType();
  return makeBlock(type, LifecycleTag{spawnLevel, expiryFor(type), 0});
}

void LevelProfile::enableSequence(SequenceSource source) {
  sequence_ = std::move(source);
  useRandom_ = !sequence_.valid();
}

BlockType LevelProfile::pickType() {
  if (!useRandom_) {
    return sequence_.next();
  }
  return BlockType::I;
}

int LevelProfile::expiryFor(BlockType) const {
  // In enhanced mode, blocks expire after expiryBlocks_ more drops
  return enhancedMode_ ? expiryBlocks_ : 0;
}

// Level0Profile
Level0Profile::Level0Profile(int seed) : LevelProfile{0, seed} { useRandom_ = false; }

BlockType Level0Profile::pickType() { return sequence_.next(); }

// Level1Profile
Level1Profile::Level1Profile(int seed) : LevelProfile{1, seed} {}

BlockType Level1Profile::pickType() {
  if (!useRandom_)
    return sequence_.next();
  // S/Z = 1/12 each, others = 1/6 each (weights: others=2, S/Z=1)
  std::discrete_distribution<int> dist{2, 2, 2, 2, 1, 1, 2};
  int idx = dist(rng_);
  return static_cast<BlockType>(idx);
}

// Level2Profile
Level2Profile::Level2Profile(int seed) : LevelProfile{2, seed} {}

BlockType Level2Profile::pickType() {
  if (!useRandom_)
    return sequence_.next();
  std::uniform_int_distribution<int> dist{0, 6};
  int idx = dist(rng_);
  return static_cast<BlockType>(idx);
}

// Level3Profile
Level3Profile::Level3Profile(int seed) : LevelProfile{3, seed} {}

BlockType Level3Profile::pickType() {
  if (!useRandom_)
    return sequence_.next();
  // s/Z = 2/9 each, others = 1/9 each (weights: s/Z=2, others=1)
  std::discrete_distribution<int> dist{1, 1, 1, 1, 2, 2, 1};
  int idx = dist(rng_);
  return static_cast<BlockType>(idx);
}

// Level4Profile
Level4Profile::Level4Profile(int seed) : Level3Profile{seed} { level_ = 4; }

void Level4Profile::onBlockPlaced(int clearedLines) {
  if (clearedLines == 0) {
    ++noClearCount_;
  } else {
    noClearCount_ = 0;
  }
}

bool Level4Profile::shouldDropStar() {
  if (noClearCount_ > 0 && noClearCount_ % 5 == 0) {
    noClearCount_ = 0;
    return true;
  }
  return false;
}

// Factory function
std::shared_ptr<LevelProfile> makeLevel(int level, int seed) {
  switch (level) {
  case 0: return std::make_shared<Level0Profile>(seed);
  case 1: return std::make_shared<Level1Profile>(seed);
  case 2: return std::make_shared<Level2Profile>(seed);
  case 3: return std::make_shared<Level3Profile>(seed);
  default: return std::make_shared<Level4Profile>(seed);
  }
}

