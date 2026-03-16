module display;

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

// renderNext
std::vector<std::string> renderNext(const Block *blk) {
  std::vector<std::string> canvas(4, std::string(4, ' '));
  if (!blk)
    return canvas;
  auto cells = blk->cells();
  int minRow = cells[0].row, minCol = cells[0].col;
  for (auto const &c : cells) {
    minRow = std::min(minRow, c.row);
    minCol = std::min(minCol, c.col);
  }
  for (auto &c : cells) {
    c.row -= minRow;
    c.col -= minCol;
    if (c.row >= 0 && c.row < 4 && c.col >= 0 && c.col < 4) {
      canvas[c.row][c.col] = '*';
    }
  }
  return canvas;
}

// DisplayHub 
void DisplayHub::attach(DisplayObserver *obs) { observers_.push_back(obs); }

void DisplayHub::detach(DisplayObserver *obs) {
  observers_.erase(std::remove(observers_.begin(), observers_.end(), obs), observers_.end());
}

void DisplayHub::publish(SessionSnapshot const &snap) {
  for (auto *o : observers_)
    o->update(snap);
}

// TextDisplay 
void TextDisplay::update(SessionSnapshot const &snap) {
  std::ostringstream out;
  out << "Level: " << snap.levelA << "        "
      << "Level: " << snap.levelB << "\n";
  out << "Score: " << snap.scoreA << "        "
      << "Score: " << snap.scoreB << "\n";
  out << std::string(11, '-') << "  " << std::string(11, '-') << "\n";
  for (size_t i = 0; i < snap.boardA.size(); ++i) {
    out << snap.boardA[i] << "  " << snap.boardB[i] << "\n";
  }
  out << std::string(11, '-') << "  " << std::string(11, '-') << "\n";
  out << "Next:\n";
  for (int r = 0; r < 4; ++r) {
    out << snap.nextA[r] << "  " << snap.nextB[r] << "\n";
  }
  std::cout << out.str();
}

// GraphicsDisplay 
GraphicsDisplay::~GraphicsDisplay() {
  if (display_) {
    XCloseDisplay(display_);
  }
}

void GraphicsDisplay::update(SessionSnapshot const &snap) {
  if (disabled_)
    return;
  if (!ready_) {
    initWindow();
    if (!ready_)
      return;
  }
  drawSnapshot(snap);
  XFlush(display_);
}

void GraphicsDisplay::initWindow() {
  display_ = XOpenDisplay(nullptr);
  if (!display_) {
    disabled_ = true;
    std::cerr << "X11 display unavailable; continuing in text mode only.\n";
    return;
  }
  int screen = DefaultScreen(display_);
  int width = cellSize_ * 30;
  int height = cellSize_ * 25;
  window_ = XCreateSimpleWindow(display_, RootWindow(display_, screen), 10, 10,
                                static_cast<unsigned>(width), static_cast<unsigned>(height), 1,
                                BlackPixel(display_, screen), WhitePixel(display_, screen));
  XSelectInput(display_, window_, ExposureMask | KeyPressMask | StructureNotifyMask);
  XMapWindow(display_, window_);
  XFlush(display_);
  XEvent ev;
  XWindowEvent(display_, window_, StructureNotifyMask, &ev);
  gc_ = XCreateGC(display_, window_, 0, nullptr);
  auto setColor = [&](char id, const char *name) {
    XColor color, exact;
    if (XAllocNamedColor(display_, DefaultColormap(display_, screen), name, &color, &exact)) {
      colors_[id] = color.pixel;
    } else {
      colors_[id] = BlackPixel(display_, screen);
    }
  };
  setColor('I', "cyan");
  setColor('J', "blue");
  setColor('L', "orange");
  setColor('O', "yellow");
  setColor('S', "green");
  setColor('Z', "red");
  setColor('T', "purple");
  setColor('*', "brown");
  ready_ = true;
}

unsigned long GraphicsDisplay::pickColor(char c) const {
  auto it = colors_.find(c);
  if (it != colors_.end())
    return it->second;
  return BlackPixel(display_, DefaultScreen(display_));
}

void GraphicsDisplay::drawBoard(const std::vector<std::string> &board, int offsetX, bool blind) {
  for (size_t r = 0; r < board.size(); ++r) {
    for (size_t c = 0; c < board[r].size(); ++c) {
      char ch = board[r][c];
      if (blind && r >= 3 && r <= 12 && c >= 2 && c <= 8) {
        ch = '?';
      }
      int x = offsetX + static_cast<int>(c) * cellSize_;
      int y = static_cast<int>(r) * cellSize_;
      bool empty = (ch == ' ' || ch == '.');
      XSetForeground(display_, gc_, empty ? WhitePixel(display_, DefaultScreen(display_)) : pickColor(ch));
      XFillRectangle(display_, window_, gc_, x, y,
                     static_cast<unsigned>(cellSize_ - 1), static_cast<unsigned>(cellSize_ - 1));
      XSetForeground(display_, gc_, BlackPixel(display_, DefaultScreen(display_)));
      XDrawRectangle(display_, window_, gc_, x, y,
                     static_cast<unsigned>(cellSize_ - 1), static_cast<unsigned>(cellSize_ - 1));
    }
  }
}

void GraphicsDisplay::drawNext(const std::vector<std::string> &next, int offsetX, int offsetY) {
  for (size_t r = 0; r < next.size(); ++r) {
    for (size_t c = 0; c < next[r].size(); ++c) {
      char ch = next[r][c];
      int x = offsetX + static_cast<int>(c) * cellSize_;
      int y = offsetY + static_cast<int>(r) * cellSize_;
      XSetForeground(display_, gc_, ch == ' ' ? WhitePixel(display_, DefaultScreen(display_)) : pickColor('*'));
      XFillRectangle(display_, window_, gc_, x, y,
                     static_cast<unsigned>(cellSize_ - 1), static_cast<unsigned>(cellSize_ - 1));
      XSetForeground(display_, gc_, BlackPixel(display_, DefaultScreen(display_)));
      XDrawRectangle(display_, window_, gc_, x, y,
                     static_cast<unsigned>(cellSize_ - 1), static_cast<unsigned>(cellSize_ - 1));
    }
  }
}

void GraphicsDisplay::drawSnapshot(SessionSnapshot const &snap) {
  int boardWidthPx = static_cast<int>(snap.boardA[0].size()) * cellSize_;
  int boardHeightPx = static_cast<int>(snap.boardA.size()) * cellSize_;
  int leftX = 10;
  int rightX = 10 + (boardWidthPx + cellSize_ * 4);
  drawBoard(snap.boardA, leftX, snap.blindA);
  drawBoard(snap.boardB, rightX, snap.blindB);
  drawNext(snap.nextA, leftX, boardHeightPx + cellSize_);
  drawNext(snap.nextB, rightX, boardHeightPx + cellSize_);

  auto drawText = [&](int x, int y, const std::string &msg) {
    XSetForeground(display_, gc_, BlackPixel(display_, DefaultScreen(display_)));
    XDrawString(display_, window_, gc_, x, y, msg.c_str(), static_cast<int>(msg.size()));
  };
  auto clearBand = [&](int y) {
    XSetForeground(display_, gc_, WhitePixel(display_, DefaultScreen(display_)));
    XFillRectangle(display_, window_, gc_, 0, y - cellSize_,
                   static_cast<unsigned>(boardWidthPx * 2 + cellSize_ * 10), static_cast<unsigned>(cellSize_));
  };
  int textY0 = boardHeightPx + cellSize_ * 6;
  clearBand(textY0);
  clearBand(textY0 + cellSize_);
  clearBand(textY0 + cellSize_ * 2);
  drawText(leftX, textY0, "Level: " + std::to_string(snap.levelA));
  drawText(rightX, textY0, "Level: " + std::to_string(snap.levelB));
  drawText(leftX, textY0 + cellSize_, "Score: " + std::to_string(snap.scoreA));
  drawText(rightX, textY0 + cellSize_, "Score: " + std::to_string(snap.scoreB));
  drawText(leftX, textY0 + cellSize_ * 2, "High: " + std::to_string(snap.highA));
  drawText(rightX, textY0 + cellSize_ * 2, "High: " + std::to_string(snap.highB));
}

