module command;

import <string>;
import <vector>;
import <map>;
import <fstream>;
import <iostream>;

// StdinSource
StdinSource::StdinSource(std::istream &in) : in_{in} {}

bool StdinSource::hasNext() const {
  if (hasBuffered_)
    return true;
  if (std::getline(in_, buffer_)) {
    hasBuffered_ = true;
    return true;
  }
  return false;
}

std::string StdinSource::nextLine() {
  if (hasBuffered_) {
    hasBuffered_ = false;
    return buffer_;
  }
  std::string line;
  std::getline(in_, line);
  return line;
}

// ScriptSource
ScriptSource::ScriptSource(std::string const &filename) {
  std::ifstream file(filename);
  std::string line;
  while (std::getline(file, line)) {
    lines_.push_back(line);
  }
}

bool ScriptSource::hasNext() const {
  return index_ < lines_.size();
}

std::string ScriptSource::nextLine() {
  if (index_ < lines_.size()) {
    return lines_[index_++];
  }
  return "";
}

// MacroLibrary -- stores and expands macros
void MacroLibrary::addMacro(std::string name, std::vector<std::string> body) {
  macros_[std::move(name)] = std::move(body);
}

bool MacroLibrary::expand(std::string const &name, std::vector<std::string> &tokens) const {
  auto it = macros_.find(name);
  if (it == macros_.end())
    return false;
  tokens = it->second;
  return true;
}

void MacroLibrary::remove(std::string const &name) { macros_.erase(name); }

bool MacroLibrary::contains(std::string const &name) const {
  return macros_.find(name) != macros_.end();
}

// CommandBinding -- maps tokens to commands
void CommandBinding::bind(std::string token, void *command) {
  commands_[std::move(token)] = command;
}

void CommandBinding::addAlias(std::string alias, std::string target) {
  aliases_[std::move(alias)] = std::move(target);
}

void *CommandBinding::resolve(std::string const &token) const {
  auto aliasIt = aliases_.find(token);
  if (aliasIt != aliases_.end()) {
    auto cmdIt = commands_.find(aliasIt->second);
    if (cmdIt != commands_.end())
      return cmdIt->second;
  }

  std::vector<std::pair<std::string, void *>> matches;
  for (auto const &[cmdName, cmd] : commands_) {
    if (cmdName.rfind(token, 0) == 0) {
      matches.emplace_back(cmdName, cmd);
    }
  }

  if (matches.size() == 1)
    return matches.front().second;

  return nullptr;
}

std::string CommandBinding::resolveName(std::string const &token) const {
  auto aliasIt = aliases_.find(token);
  if (aliasIt != aliases_.end()) {
    return aliasIt->second;
  }

  std::vector<std::string> matches;
  for (auto const &[cmdName, cmd] : commands_) {
    (void)cmd;
    if (cmdName.rfind(token, 0) == 0) {
      matches.push_back(cmdName);
    }
  }

  if (matches.size() == 1)
    return matches.front();

  return {};
}

void CommandBinding::rename(std::string from, std::string to) {
  addAlias(std::move(to), std::move(from));
}

