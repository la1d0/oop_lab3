#include "Item.h"

#include "Robot.h"

IItem::~IItem() = default;

HealthPotion::HealthPotion(int v)
    : value_(v) {}

std::string HealthPotion::GetName() const {
  return "Health potion";
}

bool HealthPotion::Use(Robot& r) {
  return r.Heal(value_);
}

EnergyPotion::EnergyPotion(int v)
    : value_(v) {}

std::string EnergyPotion::GetName() const {
  return "Energy cell";
}

bool EnergyPotion::Use(Robot& r) {
  return r.RestoreEnergy(value_);
}

AttackBoost::AttackBoost(int v)
    : value_(v) {}

std::string AttackBoost::GetName() const {
  return "Attack boost";
}

bool AttackBoost::Use(Robot& r) {
  r.IncreaseAttackTemporarily(value_, 3);
  return true;
}
