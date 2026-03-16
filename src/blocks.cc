export module blocks;

import types;
import <vector>;
import <memory>;
import <algorithm>;

// LifecycleTag - block metadata information
export struct LifecycleTag {
  int spawnLevel{0}; //level of the block when it was spawned for scoring
  int expiryCounter{0}; //for enhancement
  int id{0};
};

// Block - abstract base class for all tetrominoes
export class Block {
protected:
  BlockType type_;
  std::vector<Position> cells_;
  LifecycleTag lifecycle_;

public:
  Block(BlockType type, std::vector<Position> cells, LifecycleTag lc);
  virtual ~Block() = default;

  BlockType type() const { return type_; }
  const std::vector<Position> &cells() const { return cells_; }
  std::vector<Position> &mutableCells() { return cells_; }
  LifecycleTag lifecycle() const { return lifecycle_; }
  void setLifecycle(LifecycleTag lc) { lifecycle_ = lc; }

  void shift(int dRow, int dCol);
  void rotateCW();
  void rotateCCW();
  std::unique_ptr<Block> clone() const; //cloning the block for collision detection

protected:
  void rotate(Rotation rot);
};

// Concrete Block Types
export class IBlock : public Block {
public:
  explicit IBlock(LifecycleTag lc);
};

export class JBlock : public Block {
public:
  explicit JBlock(LifecycleTag lc);
};

export class LBlock : public Block {
public:
  explicit LBlock(LifecycleTag lc);
};

export class OBlock : public Block {
public:
  explicit OBlock(LifecycleTag lc);
};

export class SBlock : public Block {
public:
  explicit SBlock(LifecycleTag lc);
};

export class ZBlock : public Block {
public:
  explicit ZBlock(LifecycleTag lc);
};

export class TBlock : public Block {
public:
  explicit TBlock(LifecycleTag lc);
};

export class StarBlock : public Block {
public:
  explicit StarBlock(LifecycleTag lc);
};

// Factory function
export std::unique_ptr<Block> makeBlock(BlockType type, LifecycleTag lc);
