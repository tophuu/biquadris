export module board;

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

// Cell - internal representation of a placed block cell with metadata
struct Cell {
  BlockType type{BlockType::I};
  int spawnLevel{0};
  int blockId{0};
};

// DropSummary - result of dropping a block for scoring
export struct DropSummary {
  int linesCleared{0};
  std::vector<int> clearedBlockLevels{};
  bool lost{false};
  BlockType placedType{BlockType::I};
  int cellsPlaced{0};
};

// BlockLifecycleTracker - tracks blocks that may expire after N drops for enhancement
export class BlockLifecycleTracker {
  struct Item {
    int id;
    int remaining;
  };
  std::vector<Item> items_;

public:
  void recordSpawn(int id, int expiresAfter);
  void onAnotherDrop();
  std::vector<int> expiredBlocks();
};

// Board - the game board with grid and current block
export class Board {
  static constexpr int Rows = 18;
  static constexpr int Cols = 11;
  std::vector<std::vector<std::optional<Cell>>> grid_;
  std::unique_ptr<Block> current_;
  int nextBlockId_{1};
  BlockLifecycleTracker *lifecycle_{nullptr};

public:
  Board();

  void attachTracker(BlockLifecycleTracker *tracker) { lifecycle_ = tracker; }
  bool hasCurrent() const { return static_cast<bool>(current_); }
  BlockType currentType() const;
  const std::vector<Position> &currentCells() const { return current_->cells(); }

  bool spawn(std::unique_ptr<Block> block);
  bool translate(Direction dir);
  bool rotate(Rotation rot);
  DropSummary hardDrop();
  bool softDrop(int steps);
  bool lost() const;
  void reset();
  void removeBlocks(const std::vector<int> &ids);
  std::vector<std::string> render(bool blind) const;

private:
  static char renderChar(BlockType t);
  static bool inBounds(int row, int col);
  bool canPlace(std::vector<Position> const &cells) const;
  LifecycleTag assignLifecycle(LifecycleTag lc);
  std::tuple<int, int, int> bounding(std::vector<Position> const &cells) const;
  std::pair<int, std::vector<int>> clearFullRows();
};
