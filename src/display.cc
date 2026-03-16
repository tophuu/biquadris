export module display;

import types;
import board;
import player;
import blocks;
import <string>;
import <vector>;
import <iostream>;
import <sstream>;
import <memory>;
import <map>;
import <algorithm>;
import <optional>;
import <X11/Xlib.h>;
import <X11/Xutil.h>;

// SessionSnapshot - data structure for display
export struct SessionSnapshot {
  std::vector<std::string> boardA;
  std::vector<std::string> boardB;
  int levelA{0};
  int levelB{0};
  int scoreA{0};
  int scoreB{0};
  int highA{0};
  int highB{0};
  std::vector<std::string> nextA;
  std::vector<std::string> nextB;
  bool blindA{false};
  bool blindB{false};
};

// renderNext - utility function
export std::vector<std::string> renderNext(const Block *blk);

// DisplayObserver - abstract observer for display updates
export class DisplayObserver {
public:
  virtual ~DisplayObserver() = default;
  virtual void update(SessionSnapshot const &snapshot) = 0;
};

// DisplayHub - manages display observers
export class DisplayHub {
  std::vector<DisplayObserver *> observers_;

public:
  void attach(DisplayObserver *obs);
  void detach(DisplayObserver *obs);
  void publish(SessionSnapshot const &snap);
};

// TextDisplay - text-based display
export class TextDisplay : public DisplayObserver {
public:
  void update(SessionSnapshot const &snap) override;
};

// GraphicsDisplay - X11-based graphical display
export class GraphicsDisplay : public DisplayObserver {
  Display *display_{nullptr};
  Window window_{0};
  GC gc_{0};
  std::map<char, unsigned long> colors_;
  int cellSize_{20};
  bool ready_{false};
  bool disabled_{false};

public:
  GraphicsDisplay() = default;
  ~GraphicsDisplay() override;

  void update(SessionSnapshot const &snap) override;

private:
  void initWindow();
  unsigned long pickColor(char c) const;
  void drawBoard(const std::vector<std::string> &board, int offsetX, bool blind);
  void drawNext(const std::vector<std::string> &next, int offsetX, int offsetY);
  void drawSnapshot(SessionSnapshot const &snap);
};
