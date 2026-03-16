module blocks;

import types;
import <vector>;
import <memory>;
import <algorithm>;

// Block with MIL constructor
Block::Block(BlockType type, std::vector<Position> cells, LifecycleTag lc)
    : type_{type}, cells_{std::move(cells)}, lifecycle_{lc} {}

void Block::shift(int dRow, int dCol) {
  for (auto &p : cells_) {
    p.row += dRow;
    p.col += dCol;
  }
}

//public rotate functions, internally calls rotate(Rotation rot)
void Block::rotateCW() { rotate(Rotation::Clockwise); }
void Block::rotateCCW() { rotate(Rotation::CounterClockwise); }

std::unique_ptr<Block> Block::clone() const {
  return std::make_unique<Block>(type_, cells_, lifecycle_);
}

//private rotate function, rotates the block by the given rotation
void Block::rotate(Rotation rot) {
  if (cells_.empty())
    return;
  int minRow = cells_[0].row, maxRow = cells_[0].row;
  int minCol = cells_[0].col, maxCol = cells_[0].col;
  for (auto const &c : cells_) {
    minRow = std::min(minRow, c.row);
    maxRow = std::max(maxRow, c.row);
    minCol = std::min(minCol, c.col);
    maxCol = std::max(maxCol, c.col);
  }
  int height = maxRow - minRow + 1;
  int width = maxCol - minCol + 1;

  for (auto &c : cells_) {
    int x = c.col - minCol;
    int y = maxRow - c.row;
    int nx = 0;
    int ny = 0;
    if (rot == Rotation::Clockwise) {
      nx = y;
      ny = width - 1 - x;
    } else {
      nx = height - 1 - y;
      ny = x;
    }
    c.col = minCol + nx;
    c.row = maxRow - ny;
  }
}

// Concrete Block constructors, initializes the block with the given type and lifecycle
IBlock::IBlock(LifecycleTag lc)
    : Block{BlockType::I, {{0, 0}, {0, 1}, {0, 2}, {0, 3}}, lc} {}

JBlock::JBlock(LifecycleTag lc)
    : Block{BlockType::J, {{0, 0}, {1, 0}, {1, 1}, {1, 2}}, lc} {}

LBlock::LBlock(LifecycleTag lc)
    : Block{BlockType::L, {{0, 2}, {1, 0}, {1, 1}, {1, 2}}, lc} {}

OBlock::OBlock(LifecycleTag lc)
    : Block{BlockType::O, {{0, 0}, {0, 1}, {1, 0}, {1, 1}}, lc} {}

SBlock::SBlock(LifecycleTag lc)
    : Block{BlockType::S, {{0, 1}, {0, 2}, {1, 0}, {1, 1}}, lc} {}

ZBlock::ZBlock(LifecycleTag lc)
    : Block{BlockType::Z, {{0, 0}, {0, 1}, {1, 1}, {1, 2}}, lc} {}

TBlock::TBlock(LifecycleTag lc)
    : Block{BlockType::T, {{0, 0}, {0, 1}, {0, 2}, {1, 1}}, lc} {}

StarBlock::StarBlock(LifecycleTag lc)
    : Block{BlockType::Star, {{0, 0}}, lc} {}

// Factory function, creates a new block of the given type and lifecycle
std::unique_ptr<Block> makeBlock(BlockType type, LifecycleTag lc) {
  switch (type) {
  case BlockType::I:
    return std::make_unique<IBlock>(lc);
  case BlockType::J:
    return std::make_unique<JBlock>(lc);
  case BlockType::L:
    return std::make_unique<LBlock>(lc);
  case BlockType::O:
    return std::make_unique<OBlock>(lc);
  case BlockType::S:
    return std::make_unique<SBlock>(lc);
  case BlockType::Z:
    return std::make_unique<ZBlock>(lc);
  case BlockType::T:
    return std::make_unique<TBlock>(lc);
  case BlockType::Star:
  default:
    return std::make_unique<StarBlock>(lc);
  }
}

