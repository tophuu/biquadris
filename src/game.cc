export module game;

import types;
import blocks;
import board;
import level;
import block_queue;
import player;
import scoreboard;
import display;
import effects;
import command;
import <iostream>;
import <sstream>;
import <string>;
import <vector>;
import <map>;
import <memory>;
import <algorithm>;
import <cctype>;

// Forward declaration
class GameSession;

// Command - abstract base class for commands
class Command {
public:
  virtual ~Command() = default;
  virtual std::string name() const = 0;
  virtual bool acceptsMultiplier() const { return true; }
  virtual int argCount() const { return 0; }
  virtual void execute(GameSession &game, int repeat, std::vector<std::string> const &args) = 0;
};

// CommandProcessor - processes and dispatches commands
class CommandProcessor {
  std::vector<std::unique_ptr<Command>> ownedCommands_;
  CommandBinding binding_;
  MacroLibrary macros_;
  GameSession *game_{nullptr};

public:
  void setGame(GameSession *game);
  void registerCommand(std::unique_ptr<Command> cmd);
  void addAlias(std::string alias, std::string target);
  void defineMacro(std::string name, std::vector<std::string> body);
  CommandBinding &bindings();
  MacroLibrary &macroLib();
  void process(std::string const &line);
};

// GameSession - manages the game state and players
class GameSession {
  Player players_[2];
  TurnManager tm_;
  DisplayHub displays_;
  TextDisplay text_;
  GraphicsDisplay gfx_;
  CommandProcessor processor_;
  bool textOnly_{false};
  bool running_{true};

public:
  GameSession(Player p1, Player p2, bool textOnly);

  Player &currentPlayer();
  Player &opponentPlayer();
  Player &player(int idx);
  TurnManager &turnManager();
  CommandProcessor &commandProcessor();
  bool isRunning() const;

  void start();
  void restart();
  void handleLine(std::string const &line);
  SessionSnapshot snapshot() const;

private:
  void setupCommands();
};

// Concrete Command Classes - Movement
class LeftCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

class RightCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

class DownCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

// Concrete Command Classes - Rotation
class ClockwiseCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

class CounterClockwiseCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

// Concrete Command Classes - Actions
class DropCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

class RestartCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &) override;
};

// Concrete Command Classes - Level
class LevelUpCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

class LevelDownCommand : public Command {
public:
  std::string name() const override;
  void execute(GameSession &game, int repeat, std::vector<std::string> const &) override;
};

class RandomCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &) override;
};

class NoRandomCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  int argCount() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &args) override;
};

// Concrete Command Classes - Meta
class SequenceCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  int argCount() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &args) override;
};

class RenameCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  int argCount() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &args) override;
};

class MacroDefineCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  int argCount() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &args) override;
};

// Concrete Command Classes - Special Actions
class BlindCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &) override;
};

class HeavyCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &) override;
};

class ForceCommand : public Command {
public:
  std::string name() const override;
  bool acceptsMultiplier() const override;
  int argCount() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &args) override;
};

// Concrete Command Classes - Block Override
class BlockOverrideCommand : public Command {
  BlockType type_;
  std::string cmdName_;

public:
  BlockOverrideCommand(BlockType type, std::string cmdName);
  std::string name() const override;
  bool acceptsMultiplier() const override;
  void execute(GameSession &game, int, std::vector<std::string> const &) override;
};

// BiquadrisApp - main application class
export class BiquadrisApp {
public:
  void printUsage() const;
  int run(int argc, char **argv);
};
