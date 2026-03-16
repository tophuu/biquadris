export module level;

import types;
import blocks;
import <vector>;
import <string>;
import <fstream>;
import <sstream>;
import <random>;
import <memory>;
import <optional>;

// SequenceSource - reads block sequence from file
export class SequenceSource {
  std::vector<BlockType> sequence_;
  size_t idx_{0};

public:
  SequenceSource() = default;
  explicit SequenceSource(std::string const &file);

  bool load(std::string const &file);
  bool valid() const { return !sequence_.empty(); }
  BlockType next();
  static std::optional<BlockType> parseType(std::string const &t);
};

// LevelProfile - abstract base for level policies
export class LevelProfile {
protected:
  int level_{0};
  std::mt19937 rng_;
  bool useRandom_{true};
  SequenceSource sequence_;
  bool enhancedMode_{false};
  int expiryBlocks_{10}; // blocks expire after N drops in enhanced mode

public:
  LevelProfile(int level, int seed);
  virtual ~LevelProfile() = default;

  int level() const { return level_; }
  std::unique_ptr<Block> nextBlock(int spawnLevel);
  virtual bool isHeavy() const { return false; }
  virtual void onBlockPlaced(int) {}
  virtual void enableSequence(SequenceSource source);
  virtual void useRandom() { useRandom_ = true; }
  virtual bool shouldDropStar() { return false; }
  
  // Enhanced mode: enables block expiry after N drops
  void setEnhanced(bool enabled, int expiryBlocks = 10) { 
    enhancedMode_ = enabled; 
    expiryBlocks_ = expiryBlocks;
  }
  bool isEnhanced() const { return enhancedMode_; }

protected:
  virtual BlockType pickType();
  virtual int expiryFor(BlockType) const;
};

// Concrete Level Profiles - declarations
class Level0Profile : public LevelProfile {
public:
  Level0Profile(int seed);
  BlockType pickType() override;
};

class Level1Profile : public LevelProfile {
public:
  Level1Profile(int seed);
  BlockType pickType() override;
};

class Level2Profile : public LevelProfile {
public:
  Level2Profile(int seed);
  BlockType pickType() override;
};

class Level3Profile : public LevelProfile {
public:
  Level3Profile(int seed);
  BlockType pickType() override;
  bool isHeavy() const override { return true; }
};

class Level4Profile : public Level3Profile {
  int noClearCount_{0};

public:
  Level4Profile(int seed);
  void onBlockPlaced(int clearedLines) override;
  bool shouldDropStar() override;
};

// Factory function
export std::shared_ptr<LevelProfile> makeLevel(int level, int seed);
