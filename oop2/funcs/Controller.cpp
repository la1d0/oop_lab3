#include "Controller.h"
#include "Visual.h"
#include "SaveSystem.h"
#include <exception>

void Controller::Run() {
  if (!input_.LoadConfig("controls.txt"))
    Visual::Message("Warning: invalid controls.txt. Default controls are used.");
  std::unique_ptr<IGame> game;
  while (!input_.IsEnd()) {
    Visual::Menu();
    int choice;
    if (!input_.ReadNumber(choice)) {
      if (input_.IsEnd()) break;
      Visual::Message("Invalid choice"); continue;
    }
    if (choice==0) break;
    try {
      if (choice==4) {
        std::string message;
        auto loaded=SaveSystem::Load("save.txt",message);
        Visual::Message(message);
        if (!loaded) continue;
        game=std::move(loaded);
      } else {
        std::unique_ptr<IGame> next;
        if (choice==1) next=std::make_unique<FixedGame>();
        else if (choice==2) next=std::make_unique<RandomGame>();
        else if (choice==3) next=std::make_unique<EndlessGame>();
        else { Visual::Message("Invalid choice"); continue; }
        Visual::Prompt("Choose starting ability (0=area, 1=ranged, 2=heal, 3=teleport): ");
        int ability;
        if (!input_.ReadNumber(ability) || ability<0 || ability>3) {
          Visual::Message("Invalid ability"); continue;
        }
        next->Start(ability);
        game=std::move(next);
      }
      if (!Play(game)) return;
    } catch (const std::exception& e) {
      Visual::Message(e.what());
    }
  }
}

bool Controller::Play(std::unique_ptr<IGame>& game) {
  while (game->GetState()==GameState::kInProgress) {
    Visual::Render(*game);
    Visual::Message(input_.Describe());
    Visual::Prompt("Command: ");
    Command c=input_.ReadCommand();
    if (c.type==CommandType::kQuit) return false;
    if (c.type==CommandType::kMenu) return true;
    if (c.type==CommandType::kSave) {
      std::string message;
      SaveSystem::Save(*game,"save.txt",message);
      Visual::Message(message); continue;
    }
    if (c.type==CommandType::kLoad) {
      std::string message;
      auto loaded=SaveSystem::Load("save.txt",message);
      if (loaded) game=std::move(loaded);
      Visual::Message(message); continue;
    }
    if (c.type>=CommandType::kAbility0 && c.type<=CommandType::kAbility3) {
      Visual::Prompt("Target x y: ");
      if (!input_.ReadPair(c.x,c.y)) { Visual::Message("Invalid target"); continue; }
    } else if (c.type==CommandType::kUpgrade || c.type==CommandType::kItem) {
      Visual::Prompt("Index: ");
      if (!input_.ReadNumber(c.index)) { Visual::Message("Invalid index"); continue; }
    }
    auto number=game->GetLevelNumber();
    if (!game->Execute(c)) Visual::Message("Command cannot be executed");
    if (game->GetLevelNumber()!=number) Visual::Message("Next level!");
  }
  Visual::Render(*game);
  Visual::Message(game->GetState()==GameState::kPlayerWon ? "You win!" : "You lose!");
  return true;
}
