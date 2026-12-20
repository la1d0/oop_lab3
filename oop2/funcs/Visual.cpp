#include "Visual.h"
#include "Game.h"
#include <iostream>

void Visual::Menu() {
  std::cout << "\n=== ROBOT GAME ===\n"
            << "1. Fixed levels\n2. Random levels (" << kRandomLevelCount << ")\n"
            << "3. Endless mode\n4. Load saved game\n0. Exit\nChoice: " << std::flush;
}
void Visual::Message(const std::string& text) { std::cout << text << '\n'; }
void Visual::Prompt(const std::string& text) { std::cout << text << std::flush; }

void Visual::Render(const IGame& game) {
  const Level& level=game.GetLevel();
  const Map& map=level.GetMap();
  const Robot* player=level.GetPlayer();
  std::cout << "\nLevel " << game.GetLevelNumber();
  if (game.GetLevelCount()) std::cout << '/' << game.GetLevelCount();
  std::cout << " | Turn " << level.GetMoveCount() << '\n';
  if (!player) { std::cout << "Player defeated.\n"; return; }
  std::cout << "Rank: " << player->GetRank() << "  HP: " << player->GetHealth()
            << '/' << player->GetMaxHealth() << "  Energy: " << player->GetEnergy()
            << '/' << player->GetMaxEnergy() << "  XP: " << player->GetCurrentExperience()
            << '/' << player->GetExperienceToRankUp() << "  Upgrade points: "
            << player->GetUpgradePoints() << "  Enemies: " << map.GetRobots().size()-1 << '\n';

  std::cout << "   ";
  for (int x=0;x<map.GetWidth();++x) std::cout << x%10 << ' ';
  std::cout << '\n';
  for (int y=0;y<map.GetHeight();++y) {
    std::cout << (y<10?" ":"") << y << ' ';
    for (int x=0;x<map.GetWidth();++x) {
      const Cell* c=map.GetCell(x,y);
      char symbol='?';
      if (c->IsDiscovered()) {
        if (c->GetCellType()==CellType::kWall) symbol='#';
        else if (c->GetCellType()==CellType::kFactory) symbol='F';
        else if (c->IsVisible()) symbol=c->HasStatus()?'*':(c->GetMoveCost()==2?',':'.');
      }
      if (c->IsVisible())
        for (auto r : map.GetRobots())
          if (r->GetPositionX()==x && r->GetPositionY()==y) {
            symbol=(r==player?'P':'E'); break;
          }
      std::cout << symbol << ' ';
    }
    std::cout << '\n';
  }
  std::cout << "Abilities: ";
  int index=0;
  for (auto a : player->GetAbilities())
    std::cout << index++ << ':' << a->GetName() << " (" << a->GetLevel()
              << ", energy " << a->GetEnergyCost() << ")  ";
  std::cout << "\nStatuses: ";
  for (auto s : player->GetStatuses()) std::cout << s->GetName() << '(' << s->GetTurns() << ") ";
  std::cout << "\nItems: ";
  index=0;
  for (auto item : player->GetItems()) std::cout << index++ << ':' << item->GetName() << "  ";
  std::cout << "\nP=player E=enemy #=wall F=factory *=status ,=slow cell\n";
}
