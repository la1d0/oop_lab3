#include "LevelGenerator.h"
#include <algorithm>
#include <fstream>
#include <random>
#include <stdexcept>

namespace {
IStatus* MakeStatus(int n) {
  switch (n % 5) {
    case 0: return new FreezeStatus(2);
    case 1: return new OverloadStatus();
    case 2: return new BurningStatus(2, 3);
    case 3: return new ShieldStatus(5);
    default: return new ItemPickupStatus(n % 3);
  }
}
std::unique_ptr<Level> ReadLayout(const std::vector<std::string>& rows, int rank) {
  auto level = std::make_unique<Level>(rows[0].size(), rows.size());
  level->SetEnemyRank(rank);
  int player_count = 0, enemies = 0;
  for (int y = 0; y < (int)rows.size(); ++y)
    for (int x = 0; x < (int)rows[y].size(); ++x) {
      auto cell = level->GetMap().GetCell(x,y);
      switch (rows[y][x]) {
        case '#': cell->SetCellType(CellType::kWall); break;
        case ',': cell->SetMoveCost(2); break;
        case '*': cell->AddStatus(new BurningStatus(2, 3)); break;
        case 'O': cell->AddStatus(new OverloadStatus()); break;
        case 'S': cell->AddStatus(new ShieldStatus(5)); break;
        case 'I': cell->AddStatus(new ItemPickupStatus(0)); break;
        case 'Z': cell->AddStatus(new FreezeStatus(2)); break;
        case '.': case 'P': case 'E': case 'F': break;
        default: throw std::runtime_error("Unknown symbol in levels file");
      }
    }
  for (int y = 0; y < (int)rows.size(); ++y)
    for (int x = 0; x < (int)rows[y].size(); ++x) {
      if (rows[y][x] == 'P') {
        if (!level->AddPlayerRobot(x,y)) throw std::runtime_error("Invalid player position");
        ++player_count;
      } else if (rows[y][x] == 'E') {
        if (!level->AddEnemyRobot(x,y)) throw std::runtime_error("Invalid enemy position");
        ++enemies;
      }
    }
  for (int y = 0; y < (int)rows.size(); ++y)
    for (int x = 0; x < (int)rows[y].size(); ++x)
      if (rows[y][x] == 'F' && !level->AddFactory(x,y,10))
        throw std::runtime_error("Invalid factory position");
  if (player_count != 1 || enemies == 0) throw std::runtime_error("Level needs one player and enemies");
  return level;
}
}

FixedLevels::FixedLevels(const std::string& path) {
  std::ifstream in(path);
  int count, w, h;
  if (!(in >> count) || count < 1 || count > 100)
    throw std::runtime_error("Invalid levels file: " + path);
  for (int n = 0; n < count; ++n) {
    if (!(in >> w >> h) || w < 5 || w > 50 || h < 5 || h > 50)
      throw std::runtime_error("Invalid map size");
    std::vector<std::string> rows(h);
    for (auto& row : rows)
      if (!(in >> row) || (int)row.size() != w)
        throw std::runtime_error("Invalid map row");
    ReadLayout(rows, n + 1);
    levels_.push_back(rows);
  }
  std::string extra;
  if (in >> extra) throw std::runtime_error("Extra data in levels file");
}

std::unique_ptr<Level> FixedLevels::Generate(LevelNumber number) const {
  if (number == 0 || number > Count()) throw std::runtime_error("No such level");
  return ReadLayout(levels_[number-1], (int)number);
}

std::unique_ptr<Level> GenerateRandomLevel(LevelNumber number) {
  if (number == 0) throw std::runtime_error("Invalid level number");
  const int size = 20;
  int difficulty = (int)std::min<LevelNumber>(number - 1, 100000);
  int rank = difficulty + 1;
  auto level = std::make_unique<Level>(size, size);
  level->SetEnemyRank(rank);
  std::mt19937 gen(std::random_device{}());
  int fx = 8 + gen() % 10, fy = 8 + gen() % 10;
  std::vector<std::pair<int,int>> free_cells;
  for (int y = 0; y < size; ++y)
    for (int x = 0; x < size; ++x) {
      auto cell = level->GetMap().GetCell(x,y);
      if (x == 0 && y == 0) continue;
      if (x >= fx && x < fx+2 && y >= fy && y < fy+2) continue;
      if (x % 2 && y % 2 && gen() % 3 == 0) {
        cell->SetCellType(CellType::kWall);
      } else {
        cell->SetMoveCost(1 + gen() % 2);
        free_cells.emplace_back(x,y);
      }
    }
  std::shuffle(free_cells.begin(), free_cells.end(), gen);
  level->AddPlayerRobot(0,0);
  level->AddFactory(fx,fy,10);
  int enemy_count = std::min(3 + difficulty, 30);
  int added = 0;
  for (auto [x,y] : free_cells) {
    if (x + y < 5) continue;
    if (level->AddEnemyRobot(x,y) && ++added == enemy_count) break;
  }
  int status_count = std::min(12 + difficulty * 5, (int)free_cells.size());
  for (int i = 0; i < status_count; ++i) {
    auto [x,y] = free_cells[i];
    level->GetMap().GetCell(x,y)->AddStatus(MakeStatus(gen() % 100));
  }
  return level;
}
