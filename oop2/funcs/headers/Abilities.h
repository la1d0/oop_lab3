#ifndef ABILITIES_H
#define ABILITIES_H

#include <string>

class Robot;
class Map;

enum class AbilityKey {
  kAreaStrikeAbility,
  kRangedStrikeAbility,
  kHealAbility,
  kTeleportAbility,
};


struct AbilityContext {
    Robot* caster;
    int target_x;
    int target_y;
    Map& map;
};

class IAbility {
 public:
  virtual ~IAbility() = 0;
  virtual std::string GetName() const = 0;
  virtual int GetEnergyCost() const = 0;
  virtual bool Use(AbilityContext& context) = 0;
  virtual void Upgrade() = 0;
  virtual int GetLevel() = 0;
};

class AreaStrikeAbility : public IAbility {
 public:
  AreaStrikeAbility(int cost = 15, int damage = 10, int radius = 1);
  std::string GetName() const override;
  int GetEnergyCost() const override;
  bool Use(AbilityContext& context) override;
  void Upgrade() override;
  int GetLevel() override;

 private:
  friend class SaveSystem;
  int cost_;
  int damage_;
  int radius_;
  int level_;
};

class RangedStrikeAbility : public IAbility {
 public:
  RangedStrikeAbility(int cost = 10, int damage = 15);
  std::string GetName() const override;
  int GetEnergyCost() const override;
  bool Use(AbilityContext& context) override;
  void Upgrade() override;
  int GetLevel() override;

 private:
  friend class SaveSystem;
  int cost_;
  int damage_;
  int level_;
};

class HealAbility : public IAbility {
 public:
  HealAbility(int cost = 10, int amount = 15);
  std::string GetName() const override;
  int GetEnergyCost() const override;
  bool Use(AbilityContext& context) override;
  void Upgrade() override;
  int GetLevel() override;

 private:
  friend class SaveSystem;
  int cost_;
  int amount_;
  int level_;
};

class TeleportAbility : public IAbility {
 public:
  explicit TeleportAbility(int cost = 12);
  std::string GetName() const override;
  int GetEnergyCost() const override;
  bool Use(AbilityContext& context) override;
  void Upgrade() override;
  int GetLevel() override;

 private:
  friend class SaveSystem;
  int cost_;
  int level_;
};

#endif