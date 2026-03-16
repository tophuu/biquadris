module game;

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

// CommandProcessor 
void CommandProcessor::setGame(GameSession *game) { game_ = game; }

void CommandProcessor::registerCommand(std::unique_ptr<Command> cmd) {
  binding_.bind(cmd->name(), static_cast<void *>(cmd.get()));
  ownedCommands_.push_back(std::move(cmd));
}

void CommandProcessor::addAlias(std::string alias, std::string target) {
  binding_.addAlias(std::move(alias), std::move(target));
}

void CommandProcessor::defineMacro(std::string name, std::vector<std::string> body) {
  macros_.addMacro(std::move(name), std::move(body));
}

CommandBinding &CommandProcessor::bindings() { return binding_; }
MacroLibrary &CommandProcessor::macroLib() { return macros_; }

void CommandProcessor::process(std::string const &line) {
  if (!game_)
    return;

  std::istringstream iss{line};
  std::vector<std::string> tokens;
  std::string tok;
  while (iss >> tok) {
    tokens.push_back(tok);
  }

  for (size_t i = 0; i < tokens.size();) {
    std::vector<std::string> expanded;
    if (macros_.expand(tokens[i], expanded)) {
      tokens.erase(tokens.begin() + static_cast<std::ptrdiff_t>(i));
      tokens.insert(tokens.begin() + static_cast<std::ptrdiff_t>(i), expanded.begin(), expanded.end());
      continue;
    }

    std::string word = tokens[i];
    int repeat = 1;
    size_t pos = 0;
    while (pos < word.size() && std::isdigit(static_cast<unsigned char>(word[pos]))) {
      ++pos;
    }
    if (pos > 0) {
      repeat = std::stoi(word.substr(0, pos));
      word = word.substr(pos);
    }

    std::string cmdName = binding_.resolveName(word);
    if (cmdName.empty()) {
      ++i;
      continue;
    }

    Command *cmd = static_cast<Command *>(binding_.resolve(word));
    if (!cmd) {
      ++i;
      continue;
    }

    if (game_->turnManager().needsSpecialAction() &&
        cmdName != "blind" && cmdName != "heavy" && cmdName != "force") {
      std::cout << "Select a special action (blind/heavy/force) before continuing.\n";
      ++i;
      continue;
    }

    std::vector<std::string> args;
    int argCount = cmd->argCount();
    if (argCount == -1) {
      for (size_t j = i + 1; j < tokens.size(); ++j) {
        args.push_back(tokens[j]);
      }
      i = tokens.size();
    } else if (argCount > 0) {
      for (int j = 0; j < argCount && i + 1 + static_cast<size_t>(j) < tokens.size(); ++j) {
        args.push_back(tokens[i + 1 + static_cast<size_t>(j)]);
      }
      i += static_cast<size_t>(argCount);
    }

    int effectiveRepeat = cmd->acceptsMultiplier() ? repeat : 1;
    cmd->execute(*game_, effectiveRepeat, args);
    ++i;
  }
}

// GameSession 
GameSession::GameSession(Player p1, Player p2, bool textOnly)
    : players_{std::move(p1), std::move(p2)}, textOnly_{textOnly} {
  displays_.attach(&text_);
  if (!textOnly_) {
    displays_.attach(&gfx_);
  }
  processor_.setGame(this);
  setupCommands();
}

Player &GameSession::currentPlayer() { return players_[tm_.activePlayer()]; }
Player &GameSession::opponentPlayer() { return players_[tm_.opponent()]; }
Player &GameSession::player(int idx) { return players_[idx]; }
TurnManager &GameSession::turnManager() { return tm_; }
CommandProcessor &GameSession::commandProcessor() { return processor_; }
bool GameSession::isRunning() const { return running_; }

void GameSession::start() {
  StdinSource input{std::cin};
  while (running_) {
    players_[tm_.activePlayer()].beginTurn();
    auto snap = snapshot();
    displays_.publish(snap);
    if (players_[0].isLost() || players_[1].isLost()) {
      std::cout << "Game over.\n";
      return;
    }
    if (!input.hasNext())
      break;
    std::string line = input.nextLine();
    processor_.process(line);
  }
}

void GameSession::restart() {
  players_[0].reset();
  players_[1].reset();
  tm_ = TurnManager{};
}

void GameSession::handleLine(std::string const &line) {
  processor_.process(line);
}

SessionSnapshot GameSession::snapshot() const {
  SessionSnapshot snap;
  snap.levelA = players_[0].levelValue();
  snap.levelB = players_[1].levelValue();
  snap.scoreA = players_[0].score().current();
  snap.scoreB = players_[1].score().current();
  snap.highA = players_[0].score().high();
  snap.highB = players_[1].score().high();
  snap.blindA = players_[0].effects().isBlind();
  snap.blindB = players_[1].effects().isBlind();
  snap.boardA = players_[0].board().render(snap.blindA);
  snap.boardB = players_[1].board().render(snap.blindB);
  snap.nextA = renderNext(players_[0].nextBlock());
  snap.nextB = renderNext(players_[1].nextBlock());
  return snap;
}

void GameSession::setupCommands() {
  processor_.registerCommand(std::make_unique<LeftCommand>());
  processor_.registerCommand(std::make_unique<RightCommand>());
  processor_.registerCommand(std::make_unique<DownCommand>());
  processor_.registerCommand(std::make_unique<ClockwiseCommand>());
  processor_.registerCommand(std::make_unique<CounterClockwiseCommand>());
  processor_.registerCommand(std::make_unique<DropCommand>());
  processor_.registerCommand(std::make_unique<LevelUpCommand>());
  processor_.registerCommand(std::make_unique<LevelDownCommand>());
  processor_.registerCommand(std::make_unique<RandomCommand>());
  processor_.registerCommand(std::make_unique<NoRandomCommand>());
  processor_.registerCommand(std::make_unique<RestartCommand>());
  processor_.registerCommand(std::make_unique<SequenceCommand>());
  processor_.registerCommand(std::make_unique<RenameCommand>());
  processor_.registerCommand(std::make_unique<MacroDefineCommand>());
  processor_.registerCommand(std::make_unique<BlindCommand>());
  processor_.registerCommand(std::make_unique<HeavyCommand>());
  processor_.registerCommand(std::make_unique<ForceCommand>());

  processor_.registerCommand(std::make_unique<BlockOverrideCommand>(BlockType::I, "I"));
  processor_.registerCommand(std::make_unique<BlockOverrideCommand>(BlockType::J, "J"));
  processor_.registerCommand(std::make_unique<BlockOverrideCommand>(BlockType::L, "L"));
  processor_.registerCommand(std::make_unique<BlockOverrideCommand>(BlockType::O, "O"));
  processor_.registerCommand(std::make_unique<BlockOverrideCommand>(BlockType::S, "S"));
  processor_.registerCommand(std::make_unique<BlockOverrideCommand>(BlockType::Z, "Z"));
  processor_.registerCommand(std::make_unique<BlockOverrideCommand>(BlockType::T, "T"));

  // Only add aliases that are unambiguous (don't match multiple commands as prefixes)
  processor_.addAlias("cw", "clockwise");
  processor_.addAlias("ccw", "counterclockwise");
}

// Movement Commands 
std::string LeftCommand::name() const { return "left"; }
void LeftCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  game.currentPlayer().move(Direction::Left, repeat);
}

std::string RightCommand::name() const { return "right"; }
void RightCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  game.currentPlayer().move(Direction::Right, repeat);
}

std::string DownCommand::name() const { return "down"; }
void DownCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  game.currentPlayer().move(Direction::Down, repeat);
}

// Rotation Commands 
std::string ClockwiseCommand::name() const { return "clockwise"; }
void ClockwiseCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  game.currentPlayer().rotate(Rotation::Clockwise, repeat);
}

std::string CounterClockwiseCommand::name() const { return "counterclockwise"; }
void CounterClockwiseCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  game.currentPlayer().rotate(Rotation::CounterClockwise, repeat);
}

// Action Commands 
std::string DropCommand::name() const { return "drop"; }
void DropCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  for (int i = 0; i < repeat; ++i) {
    auto summary = game.currentPlayer().drop();
    game.turnManager().onDropResult(summary);
    if (game.turnManager().needsSpecialAction()) {
      break;
    }
  }
}

std::string RestartCommand::name() const { return "restart"; }
bool RestartCommand::acceptsMultiplier() const { return false; }
void RestartCommand::execute(GameSession &game, int, std::vector<std::string> const &) {
  game.restart();
}

// Level Commands 
std::string LevelUpCommand::name() const { return "levelup"; }
void LevelUpCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  for (int i = 0; i < repeat; ++i) {
    game.currentPlayer().levelUp();
  }
}

std::string LevelDownCommand::name() const { return "leveldown"; }
void LevelDownCommand::execute(GameSession &game, int repeat, std::vector<std::string> const &) {
  for (int i = 0; i < repeat; ++i) {
    game.currentPlayer().levelDown();
  }
}

std::string RandomCommand::name() const { return "random"; }
bool RandomCommand::acceptsMultiplier() const { return false; }
void RandomCommand::execute(GameSession &game, int, std::vector<std::string> const &) {
  game.currentPlayer().useRandom();
}

std::string NoRandomCommand::name() const { return "norandom"; }
bool NoRandomCommand::acceptsMultiplier() const { return false; }
int NoRandomCommand::argCount() const { return 1; }
void NoRandomCommand::execute(GameSession &game, int, std::vector<std::string> const &args) {
  if (args.empty())
    return;
  SequenceSource src{args[0]};
  game.currentPlayer().enableSequence(std::move(src));
}

// Meta Commands 
std::string SequenceCommand::name() const { return "sequence"; }
bool SequenceCommand::acceptsMultiplier() const { return false; }
int SequenceCommand::argCount() const { return 1; }
void SequenceCommand::execute(GameSession &game, int, std::vector<std::string> const &args) {
  if (args.empty())
    return;
  ScriptSource script{args[0]};
  while (script.hasNext()) {
    game.handleLine(script.nextLine());
  }
}

std::string RenameCommand::name() const { return "rename"; }
bool RenameCommand::acceptsMultiplier() const { return false; }
int RenameCommand::argCount() const { return 2; }
void RenameCommand::execute(GameSession &game, int, std::vector<std::string> const &args) {
  if (args.size() < 2)
    return;
  game.commandProcessor().bindings().rename(args[0], args[1]);
}

std::string MacroDefineCommand::name() const { return "macro"; }
bool MacroDefineCommand::acceptsMultiplier() const { return false; }
int MacroDefineCommand::argCount() const { return -1; }
void MacroDefineCommand::execute(GameSession &game, int, std::vector<std::string> const &args) {
  if (args.size() < 2)
    return;
  std::string macroName = args[0];
  std::vector<std::string> body(args.begin() + 1, args.end());
  game.commandProcessor().defineMacro(std::move(macroName), std::move(body));
}

// Special Action Commands 
std::string BlindCommand::name() const { return "blind"; }
bool BlindCommand::acceptsMultiplier() const { return false; }
void BlindCommand::execute(GameSession &game, int, std::vector<std::string> const &) {
  if (!game.turnManager().needsSpecialAction())
    return;
  game.opponentPlayer().applyBlind();
  game.turnManager().resolveSpecial();
}

std::string HeavyCommand::name() const { return "heavy"; }
bool HeavyCommand::acceptsMultiplier() const { return false; }
void HeavyCommand::execute(GameSession &game, int, std::vector<std::string> const &) {
  if (!game.turnManager().needsSpecialAction())
    return;
  game.opponentPlayer().applyHeavy();
  game.turnManager().resolveSpecial();
}

std::string ForceCommand::name() const { return "force"; }
bool ForceCommand::acceptsMultiplier() const { return false; }
int ForceCommand::argCount() const { return 1; }
void ForceCommand::execute(GameSession &game, int, std::vector<std::string> const &args) {
  if (args.empty())
    return;
  if (!game.turnManager().needsSpecialAction())
    return;
  auto type = SequenceSource::parseType(args[0]);
  if (!type)
    return;
  game.opponentPlayer().force(*type);
  game.turnManager().resolveSpecial();
}

// Block Override Command 
BlockOverrideCommand::BlockOverrideCommand(BlockType type, std::string cmdName)
    : type_{type}, cmdName_{std::move(cmdName)} {}

std::string BlockOverrideCommand::name() const { return cmdName_; }
bool BlockOverrideCommand::acceptsMultiplier() const { return false; }
void BlockOverrideCommand::execute(GameSession &game, int, std::vector<std::string> const &) {
  game.currentPlayer().force(type_);
}

// BiquadrisApp 
void BiquadrisApp::printUsage() const {
  std::cout << "Usage: biquadris [-text] [-seed N] [-startlevel n] "
               "[-scriptfile1 f] [-scriptfile2 f] [-enhanced]\n";
}

int BiquadrisApp::run(int argc, char **argv) {
  bool textOnly = false;
  bool enhanced = false;
  int seed = 1;
  int startLevel = 0;
  std::string script1;
  std::string script2;
  for (int i = 1; i < argc; ++i) {
    std::string arg{argv[i]};
    if (arg == "-text")
      textOnly = true;
    else if (arg == "-enhanced")
      enhanced = true;
    else if (arg == "-seed" && i + 1 < argc) {
      seed = std::stoi(argv[++i]);
    } else if (arg == "-startlevel" && i + 1 < argc) {
      startLevel = std::stoi(argv[++i]);
    } else if (arg == "-scriptfile1" && i + 1 < argc) {
      script1 = argv[++i];
    } else if (arg == "-scriptfile2" && i + 1 < argc) {
      script2 = argv[++i];
    }
  }

  startLevel = std::clamp(startLevel, 0, 4);
  auto level1 = makeLevel(startLevel, seed);
  auto level2 = makeLevel(startLevel, seed + 1);
  
  // Enhanced mode: blocks expire after 10 drops
  if (enhanced) {
    level1->setEnhanced(true, 10);
    level2->setEnhanced(true, 10);
    std::cout << "Enhanced mode: Blocks will disappear after 10 drops!\n";
  }
  
  if (startLevel == 0) {
    SequenceSource s1{script1.empty() ? std::string("sequence1.txt") : script1};
    SequenceSource s2{script2.empty() ? std::string("sequence2.txt") : script2};
    level1->enableSequence(std::move(s1));
    level2->enableSequence(std::move(s2));
  } else {
    if (!script1.empty())
      level1->enableSequence(SequenceSource{script1});
    if (!script2.empty())
      level2->enableSequence(SequenceSource{script2});
  }
  GameSession session{Player{level1}, Player{level2}, textOnly};
  session.start();
  return 0;
}

