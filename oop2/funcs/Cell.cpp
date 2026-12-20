#include "Cell.h"
#include "Statuses.h"

#include <algorithm>
#include <random>
#include <utility>

Cell::Cell(CellType type, int move_cost)
    : type_(type),
      move_cost_(std::max(1, move_cost)),
      is_discovered_(false),
      is_visible_(false) {}

Cell::~Cell() {
  for (auto s : statuses_) delete s;
}

CellType Cell::GetCellType() const { return type_; }

int Cell::GetMoveCost() const { return move_cost_; }

bool Cell::IsDiscovered() const { return is_discovered_; }
bool Cell::IsVisible() const { return is_visible_; }

void Cell::SetCellType(CellType type) {
  type_ = type;
}

void Cell::SetMoveCost(int cost) {
  move_cost_ = std::max(1, cost);
}

void Cell::SetDiscovered(bool discovered) {
  is_discovered_ = discovered;
}

void Cell::SetVisible(bool visible) {
  is_visible_ = visible;
  if (visible) {
    is_discovered_ = true;
  }
}

void Cell::AddStatus(IStatus* status) {
  statuses_.push_back(status);
}

std::vector<IStatus*>& Cell::GetStatuses() {
  return statuses_;
}

const std::vector<IStatus*>& Cell::GetStatuses() const {
  return statuses_;
}

bool Cell::HasStatus() const {
  return statuses_.size() > 0;
}