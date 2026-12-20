#include "Abilities.h"

#include <algorithm>
#include <cmath>

#include "Cell.h"
#include "Map.h"
#include "Robot.h"
#include "Statuses.h"

IAbility::~IAbility() = default;

AreaStrikeAbility::AreaStrikeAbility(int cost, int damage, int radius)
    : cost_(cost),
      damage_(damage),
      radius_(radius),
      level_(0) {}

std::string AreaStrikeAbility::GetName() const { return "Area strike"; }
int AreaStrikeAbility::GetEnergyCost() const { return cost_; }

bool AreaStrikeAbility::Use(AbilityContext& context) {
  if (context.caster->GetEnergy() < cost_) {
    return false;
  }

  bool found = false;
  for (auto robot : context.map.GetRobots()) {
    if (robot == context.caster || !context.caster->IsEnemyWith(*robot)) {
        continue;
    }
    if (std::max(std::abs(robot->GetPositionX() - context.caster->GetPositionX()),
                 std::abs(robot->GetPositionY() - context.caster->GetPositionY())) <=
            radius_) {
      robot->TakeDamage(damage_);
      robot->AddStatus(new OverloadStatus());
      found = true;
    }
  }

  if (!found) {
    return false;
  }

  context.caster->ConsumeEnergy(cost_);


  return true;
}

void AreaStrikeAbility::Upgrade() {
    ++radius_;
    damage_ += 2;
    level_ += 1;
}

int AreaStrikeAbility::GetLevel() {
  return level_;
}

RangedStrikeAbility::RangedStrikeAbility(int cost, int damage)
    : cost_(cost),
      damage_(damage),
      level_(0) {}

std::string RangedStrikeAbility::GetName() const { return "Ranged strike"; }
int RangedStrikeAbility::GetEnergyCost() const { return cost_; }

bool RangedStrikeAbility::Use(AbilityContext& context) {
  if (context.caster->GetEnergy() < cost_) return false;

  for (auto robot : context.map.GetRobots()) {
    if (robot == context.caster || !context.caster->IsEnemyWith(*robot)) {
        continue;
    }
    if (robot->GetPositionX() == context.target_x && robot->GetPositionY() == context.target_y &&
        std::max(std::abs(context.target_x - context.caster->GetPositionX()),
                 std::abs(context.target_y - context.caster->GetPositionY())) <= 3) {
      robot->TakeDamage(damage_);
      robot->AddStatus(new BurningStatus());
      context.caster->ConsumeEnergy(cost_);
      return true;
    }
  }

  return false;
}

void RangedStrikeAbility::Upgrade() { 
  damage_ += 5;   
  level_ += 1;
}

int RangedStrikeAbility::GetLevel() {
  return level_;
}

HealAbility::HealAbility(int cost, int amount)
    : cost_(cost), 
      amount_(amount),
      level_(0) {}

std::string HealAbility::GetName() const { return "Heal"; }
int HealAbility::GetEnergyCost() const { return cost_; }

bool HealAbility::Use(AbilityContext& context) {
  if (context.caster->GetEnergy() < cost_) return false;
  
  int excess = context.caster->GetHealth() + amount_ - context.caster->GetMaxHealth();
  context.caster->Heal(amount_);
  if (excess > 0) context.caster->AddStatus(new ShieldStatus(excess));
  
  context.caster->ConsumeEnergy(cost_);
  return true;
}

void HealAbility::Upgrade() { 
  amount_ += 10; 
  level_ += 1;
}

int HealAbility::GetLevel() {
  return level_;
}

TeleportAbility::TeleportAbility(int cost)
    : cost_(cost),
      level_(0) {}

std::string TeleportAbility::GetName() const { return "Teleport"; }
int TeleportAbility::GetEnergyCost() const { return cost_; }

bool TeleportAbility::Use(AbilityContext& context) {
  if(context.caster->GetEnergy() < cost_) {
    return false;
  }

  if(!context.map.IsCellWalkable(context.target_x, context.target_y)) {
    return false;
  }

  context.caster->SetPosition(context.target_x, context.target_y);
  context.caster->ConsumeEnergy(cost_);

  context.map.UpdateVisibility(context.caster->GetPositionX(), context.caster->GetPositionY(), context.caster->GetVisionRadius());
  return true;
}

void TeleportAbility::Upgrade() { 
  cost_ = std::max(1, cost_ - 2); 
  level_ += 1;
}

int TeleportAbility::GetLevel() {
  return level_;
}