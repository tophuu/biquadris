export module effects;

import board;
import types;
import <memory>;
import <vector>;

// StatusEffect - base class for special effects
export class StatusEffect {
public:
  virtual ~StatusEffect() = default;
  virtual int onMove(Board &) { return 0; }
  virtual void onDrop(Board &) {}
  virtual bool isBlind() const { return false; }
  virtual bool isExpired() const { return false; }
};

// Concrete Effects - declarations
class BlindEffect : public StatusEffect {
  bool expired_{false};

public:
  int onMove(Board &) override { return 0; }
  void onDrop(Board &) override;
  bool isBlind() const override { return !expired_; }
  bool isExpired() const override { return expired_; }
};

class HeavyEffect : public StatusEffect {
  int strength_{2};
  bool expired_{false};

public:
  explicit HeavyEffect(int strength = 2) : strength_{strength} {}
  int onMove(Board &) override { return strength_; }
  void onDrop(Board &) override;
  bool isExpired() const override { return expired_; }
};

// EffectPipeline - manages multiple effects
export class EffectPipeline {
  std::vector<std::unique_ptr<StatusEffect>> effects_;

public:
  void push(std::unique_ptr<StatusEffect> eff);
  int onMove(Board &board);
  void onDrop(Board &board);
  bool isBlind() const;
  void tickTurnBoundary();

private:
  void cleanup();
};

// Factory functions
export std::unique_ptr<StatusEffect> makeBlindEffect();
export std::unique_ptr<StatusEffect> makeHeavyEffect(int strength = 2);
