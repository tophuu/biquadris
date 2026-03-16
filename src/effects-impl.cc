module effects;

import board;
import types;
import <memory>;
import <vector>;

// BlindEffect 
void BlindEffect::onDrop(Board &) { expired_ = true; }

// HeavyEffect 
void HeavyEffect::onDrop(Board &) { expired_ = true; }

// EffectPipeline 
void EffectPipeline::push(std::unique_ptr<StatusEffect> eff) {
  effects_.push_back(std::move(eff));
}

int EffectPipeline::onMove(Board &board) {
  int extra = 0;
  for (auto &e : effects_) {
    extra += e->onMove(board);
  }
  return extra;
}

void EffectPipeline::onDrop(Board &board) {
  for (auto &e : effects_) {
    e->onDrop(board);
  }
  cleanup();
}

bool EffectPipeline::isBlind() const {
  for (auto const &e : effects_) {
    if (e->isBlind())
      return true;
  }
  return false;
}

void EffectPipeline::tickTurnBoundary() { cleanup(); }

void EffectPipeline::cleanup() {
  std::vector<std::unique_ptr<StatusEffect>> keep;
  for (auto &e : effects_) {
    if (!e->isExpired()) {
      keep.push_back(std::move(e));
    }
  }
  effects_.swap(keep);
}

// Factory functions 
std::unique_ptr<StatusEffect> makeBlindEffect() {
  return std::make_unique<BlindEffect>();
}

std::unique_ptr<StatusEffect> makeHeavyEffect(int strength) {
  return std::make_unique<HeavyEffect>(strength);
}

