export module command;

import <string>;
import <vector>;
import <map>;
import <fstream>;
import <iostream>;

// CommandSource - interface for command input
export class CommandSource {
public:
  virtual ~CommandSource() = default;
  virtual bool hasNext() const = 0;
  virtual std::string nextLine() = 0;
};

// StdinSource - reads commands from stdin
export class StdinSource : public CommandSource {
  std::istream &in_;
  mutable std::string buffer_;
  mutable bool hasBuffered_{false};

public:
  explicit StdinSource(std::istream &in);
  bool hasNext() const override;
  std::string nextLine() override;
};

// ScriptSource - reads commands from a file
export class ScriptSource : public CommandSource {
  std::vector<std::string> lines_;
  size_t index_{0};

public:
  explicit ScriptSource(std::string const &filename);
  bool hasNext() const override;
  std::string nextLine() override;
};

// MacroLibrary - stores and expands macros
export class MacroLibrary {
  std::map<std::string, std::vector<std::string>> macros_;

public:
  void addMacro(std::string name, std::vector<std::string> body);
  bool expand(std::string const &name, std::vector<std::string> &tokens) const;
  void remove(std::string const &name);
  bool contains(std::string const &name) const;
};

// CommandBinding - maps tokens to commands
export class CommandBinding {
  std::map<std::string, void *> commands_;
  std::map<std::string, std::string> aliases_;

public:
  void bind(std::string token, void *command);
  void addAlias(std::string alias, std::string target);
  void *resolve(std::string const &token) const;
  std::string resolveName(std::string const &token) const;
  void rename(std::string from, std::string to);
};
