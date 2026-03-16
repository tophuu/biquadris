module board;

import types;
import blocks;
import <vector>;
import <optional>;
import <map>;
import <tuple>;
import <algorithm>;
import <utility>;
import <memory>;
import <string>;

// BlockLifecycleTracker 
void BlockLifecycleTracker::recordSpawn(int id, int expiresAfter) {
  if (expiresAfter == 0)
    return;
  items_.push_back({id, expiresAfter});
}

void BlockLifecycleTracker::onAnotherDrop() {
  for (auto &i : items_) {
    if (i.remaining > 0)
      --i.remaining;
  }
}

std::vector<int> BlockLifecycleTracker::expiredBlocks() {
  std::vector<int> out;
  std::vector<Item> keep;
  for (auto &i : items_) {
    if (i.remaining == 0) {
      out.push_back(i.id);
    } else {
      keep.push_back(i);
    }
  }
  items_.swap(keep);
  return out;
}

// Board constructor, initializes the grid with nullopt for each cell
Board::Board() : grid_(Rows, std::vector<std::optional<Cell>>(Cols, std::nullopt)) {}

BlockType Board::currentType() const {
  return current_ ? current_->type() : BlockType::I;
}

bool Board::spawn(std::unique_ptr<Block> block) {
  auto &cells = block->mutableCells();
  auto [minRow, maxRow, minCol] = bounding(cells);
  int height = maxRow - minRow + 1;
  int rowOffset = 3 - (height - 1);
  int colOffset = -minCol;
  if (block->type() == BlockType::Star) {
    colOffset = 5 - minCol;
  }
  for (auto &c : cells) {
    c.row += rowOffset;
    c.col += colOffset;
  }
  if (!canPlace(cells))
    return false;
  block->setLifecycle(assignLifecycle(block->lifecycle()));
  current_ = std::move(block);
  return true;
}

bool Board::translate(Direction dir) {
  if (!current_)
    return false;
  int dr = 0, dc = 0;
  if (dir == Direction::Left)
    dc = -1;
  else if (dir == Direction::Right)
    dc = 1;
  else
    dr = 1;
  std::vector<Position> moved = current_->cells();
  for (auto &c : moved) {
    c.row += dr;
    c.col += dc;
  }
  if (!canPlace(moved))
    return false;
  current_->shift(dr, dc);
  return true;
}

bool Board::rotate(Rotation rot) {
  if (!current_)
    return false;
  auto rotated = current_->clone();
  if (rot == Rotation::Clockwise)
    rotated->rotateCW();
  else
    rotated->rotateCCW();
  if (!canPlace(rotated->cells()))
    return false;
  current_ = std::move(rotated);
  return true;
}

DropSummary Board::hardDrop() {
  DropSummary summary;
  if (!current_) {
    return summary;
  }
  while (translate(Direction::Down))
    ;
  auto lc = current_->lifecycle();
  auto cells = current_->cells();
  for (auto const &c : cells) {
    if (!inBounds(c.row, c.col)) {
      summary.lost = true;
      return summary;
    }
    grid_[c.row][c.col] = Cell{current_->type(), lc.spawnLevel, lc.id};
  }
  summary.placedType = current_->type();
  summary.cellsPlaced = static_cast<int>(cells.size());
  auto clearResult = clearFullRows();
  summary.clearedBlockLevels = std::move(clearResult.second);
  summary.linesCleared = clearResult.first;
  current_.reset();
  return summary;
}

bool Board::softDrop(int steps) {
  for (int i = 0; i < steps; ++i) {
    if (!translate(Direction::Down))
      return false;
  }
  return true;
}

bool Board::lost() const {
  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < Cols; ++c) {
      if (grid_[r][c].has_value())
        return true;
    }
  }
  return false;
}

void Board::reset() {
  for (auto &row : grid_)
    for (auto &cell : row)
      cell.reset();
  current_.reset();
  nextBlockId_ = 1;
}

void Board::removeBlocks(const std::vector<int> &ids) {
  if (ids.empty())
    return;
  for (auto &row : grid_) {
    for (auto &cell : row) {
      if (cell && std::find(ids.begin(), ids.end(), cell->blockId) != ids.end()) {
        cell.reset();
      }
    }
  }
}

std::vector<std::string> Board::render(bool blind) const {
  std::vector<std::string> out;
  out.reserve(Rows);
  auto overlay = grid_;
  if (current_) {
    for (auto const &c : current_->cells()) {
      if (inBounds(c.row, c.col)) {
        overlay[c.row][c.col] = Cell{current_->type(), current_->lifecycle().spawnLevel, current_->lifecycle().id};
      }
    }
  }
  for (int r = 0; r < Rows; ++r) {
    std::string line;
    for (int c = 0; c < Cols; ++c) {
      char ch = ' ';
      if (overlay[r][c].has_value()) {
        ch = renderChar(overlay[r][c]->type);
      }
      if (blind && r >= 3 && r <= 12 && c >= 2 && c <= 8) {
        ch = '?';
      }
      line.push_back(ch);
    }
    out.push_back(std::move(line));
  }
  return out;
}

char Board::renderChar(BlockType t) {
  switch (t) {
  case BlockType::I: return 'I';
  case BlockType::J: return 'J';
  case BlockType::L: return 'L';
  case BlockType::O: return 'O';
  case BlockType::S: return 'S';
  case BlockType::Z: return 'Z';
  case BlockType::T: return 'T';
  case BlockType::Star:
  default: return '*';
  }
}

bool Board::inBounds(int row, int col) {
  return row >= 0 && row < Rows && col >= 0 && col < Cols;
}

bool Board::canPlace(std::vector<Position> const &cells) const {
  for (auto const &c : cells) {
    if (!inBounds(c.row, c.col))
      return false;
    if (grid_[c.row][c.col].has_value())
      return false;
  }
  return true;
}

LifecycleTag Board::assignLifecycle(LifecycleTag lc) {
  lc.id = nextBlockId_++;
  if (lifecycle_) {
    lifecycle_->recordSpawn(lc.id, lc.expiryCounter);
  }
  return lc;
}

std::tuple<int, int, int> Board::bounding(std::vector<Position> const &cells) const {
  int minRow = cells[0].row, maxRow = cells[0].row, minCol = cells[0].col;
  for (auto const &c : cells) {
    minRow = std::min(minRow, c.row);
    maxRow = std::max(maxRow, c.row);
    minCol = std::min(minCol, c.col);
  }
  return {minRow, maxRow, minCol};
}

std::pair<int, std::vector<int>> Board::clearFullRows() {
  std::vector<int> clearedBlockLevels;
  int rowsCleared = 0;
  for (int r = Rows - 1; r >= 0; --r) {
    bool full = true;
    for (int c = 0; c < Cols; ++c) {
      if (!grid_[r][c].has_value()) {
        full = false;
        break;
      }
    }
    if (!full)
      continue;
    std::map<int, int> idToLevel;
    for (int c = 0; c < Cols; ++c) {
      if (grid_[r][c]) {
        idToLevel[grid_[r][c]->blockId] = grid_[r][c]->spawnLevel;
      }
    }
    for (int c = 0; c < Cols; ++c) {
      grid_[r][c].reset();
    }
    for (int row = r - 1; row >= 0; --row) {
      for (int c = 0; c < Cols; ++c) {
        grid_[row + 1][c] = grid_[row][c];
      }
    }
    for (int c = 0; c < Cols; ++c) {
      grid_[0][c].reset();
    }
    ++r;
    ++rowsCleared;

    std::map<int, int> remaining;
    for (int row = 0; row < Rows; ++row) {
      for (int c = 0; c < Cols; ++c) {
        if (grid_[row][c]) {
          remaining[grid_[row][c]->blockId]++;
        }
      }
    }
    for (auto const &[id, lvl] : idToLevel) {
      if (remaining.find(id) == remaining.end()) {
        clearedBlockLevels.push_back(lvl);
      }
    }
  }
  return {rowsCleared, clearedBlockLevels};
}

