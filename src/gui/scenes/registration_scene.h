// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "controller/game_controller.h"
#include "gui/scenes/management_scene.h"
#include "model/squad_registration.h"

/**
 * @brief Squad registration: the club's list for the league and for the
 * continental cup, the places the rules leave, who is on the list, who plays
 * without a place and why a player cannot be added or removed.
 */
class RegistrationScene : public ManagementScene
{
 public:
  explicit RegistrationScene(GUIView* parent);

  void update(float deltaTime) override;
  [[nodiscard]] SceneID getID() const override { return SceneID::REGISTRATION; }

 protected:
  void renderContent() override;
  [[nodiscard]] NavSection navSection() const override
  {
    return NavSection::REGISTRATION;
  }
  void refresh() override;

 private:
  /** @brief One player line, pre-formatted at refresh time. */
  struct Row
  {
    RegistrationMember member;
    std::string name;
    std::string role;
    std::string training; /*!< Home-grown, club-trained, foreign. */
    std::string state;    /*!< Registered, exempt or without a place. */
    std::string reason;   /*!< Why the button would be refused. */
  };

  void renderTiles() const;
  void renderStatusCard();
  void renderTable();
  void toggle(const Row& row);
  void autoPick();

  RegistrationScope scope = RegistrationScope::League;
  /** Scopes the club has a list for. */
  std::vector<RegistrationScope> scopes;
  RegistrationOverview overview;
  std::vector<Row> rows;
  std::string subtitle;
  /** What the list still needs or cannot do, one line each. */
  std::vector<std::string> notes;
  std::string table_title;
  std::optional<PlayerID> pending; /*!< Row whose button was pressed. */
  GameDateValue cached_date;
};
