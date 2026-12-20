#ifndef CELL_H
#define CELL_H

#include <vector>

class IStatus;

enum class CellType {
  kWall,
  kFree,
  kFactory,
};

class Cell {
 public:
  Cell(CellType type, int move_cost);
  ~Cell();

  CellType GetCellType() const;
  int GetMoveCost() const;
  bool IsDiscovered() const;
  bool IsVisible() const;

  void SetDiscovered(bool discovered);
  void SetVisible(bool visible);
  void SetCellType(CellType type);
  void SetMoveCost(int cost);

  void AddStatus(IStatus* status);
  bool HasStatus() const;
  
  std::vector<IStatus*>& GetStatuses();
  const std::vector<IStatus*>& GetStatuses() const;
  
 private:
  CellType type_;
  int move_cost_;        
  bool is_discovered_;
  bool is_visible_;
  std::vector<IStatus*> statuses_;
};

#endif