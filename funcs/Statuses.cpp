#include "Statuses.h"
#include "Robot.h"
#include <algorithm>


IStatus::~IStatus() = default;

FreezeStatus::FreezeStatus(int turns)
    : turns_(turns) {}

std::string FreezeStatus::GetName() const {
  return "Freeze";
}

void FreezeStatus::OnTurnStart(Robot&) {}

void FreezeStatus::OnTurnEnd(Robot&) {
  --turns_;
}

bool FreezeStatus::BlocksMovement() const {
  return turns_ > 0;
}

bool FreezeStatus::BlocksAbility() const {
  return false;
}

bool FreezeStatus::MergeWith(const IStatus& status) {
  if (status.GetName() != GetName()) {
    return false;
  }
  auto& s = static_cast<const FreezeStatus&>(status);
  turns_ += s.turns_;
  return true;
}

bool FreezeStatus::IsExpired() const {
  return turns_ <= 0;
}

void FreezeStatus::Consume() {
  turns_ = 0;
}

int FreezeStatus::GetTurns() const {
	return turns_;
}

OverloadStatus::OverloadStatus(bool active)
    : active_(active) {}

std::string OverloadStatus::GetName() const {
  return "Overload";
}

void OverloadStatus::OnTurnStart(Robot&) {}

void OverloadStatus::OnTurnEnd(Robot&) {}

bool OverloadStatus::BlocksMovement() const {
  return false;
}

bool OverloadStatus::BlocksAbility() const {
  return active_;
}

bool OverloadStatus::MergeWith(const IStatus&) {
  return false;
}

bool OverloadStatus::IsExpired() const {
  return !active_;
}

void OverloadStatus::Consume() {
  active_ = false;
}

int OverloadStatus::GetTurns() const {
	return active_ ? 1 : 0;
}


BurningStatus::BurningStatus(int turns, int damage)
    : turns_(turns), damage_(damage) {}

std::string BurningStatus::GetName() const {
	return "Burning";
}

void BurningStatus::OnTurnStart(Robot& robot) {
	robot.TakeDamage(damage_);
}

void BurningStatus::OnTurnEnd(Robot&) {
	--turns_;
}

bool BurningStatus::BlocksMovement() const {
	return false;
}

bool BurningStatus::BlocksAbility() const {
	return false;
}

bool BurningStatus::MergeWith(const IStatus& status) {
	if (status.GetName() != GetName()) return false;
	auto& s = static_cast<const BurningStatus&>(status);
	
	turns_ += s.turns_;
	return true;
}

bool BurningStatus::IsExpired() const {
	return turns_ <= 0;
}

void BurningStatus::Consume() {
	turns_ = 0;
}

int BurningStatus::GetTurns() const {
	return turns_;
}

ShieldStatus::ShieldStatus(int a)
	  : amount_(a) {}

std::string ShieldStatus::GetName() const {
	return "Shield";
}

void ShieldStatus::OnTurnStart(Robot&) {}

void ShieldStatus::OnTurnEnd(Robot&) {}

bool ShieldStatus::BlocksMovement() const {
	return false;
}

bool ShieldStatus::BlocksAbility() const {
	return false;
}

bool ShieldStatus::MergeWith(const IStatus& status) {
	auto& s = dynamic_cast<const ShieldStatus&>(status);

	amount_ += s.amount_;
	return true;
}

bool ShieldStatus::IsExpired() const {
	return amount_ <= 0;
}

void ShieldStatus::Consume() {
  amount_ = 0;
}

int ShieldStatus::GetTurns() const {
	return amount_;
}


ItemPickupStatus::ItemPickupStatus(int t)
	: item_type_(t) {}

std::string ItemPickupStatus::GetName() const {
	return "Item pickup";
}

void ItemPickupStatus::OnTurnStart(Robot&)  {}

void ItemPickupStatus::OnTurnEnd(Robot& r) {
	if (r.GetTeam() == Team::kPlayer) {
		if (item_type_ == 0)
			r.AddItem(new HealthPotion());
		else if (item_type_ == 1)
			r.AddItem(new EnergyPotion());
		else
			r.AddItem(new AttackBoost());
	}
	expired_ = true;
}

bool ItemPickupStatus::BlocksMovement() const {
	return false;
}

bool ItemPickupStatus::BlocksAbility() const {
	return false;
}

bool ItemPickupStatus::MergeWith(const IStatus&) {
	return false;
}

bool ItemPickupStatus::IsExpired() const {
	return expired_;
}

void ItemPickupStatus::Consume() {
  expired_ = true;
}

int ItemPickupStatus::GetTurns() const {
	return 0;
}