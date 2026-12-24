// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

// Renders frames of a real match to pictures, without a window:
//   match_shot OUT.bmp [--moment play|shot|dive|goal] [--nth N] [--wait S]
//     [--camera broadcast|tactical|end|follow] [--eye X,Y,Z --at X,Y,Z]
//     [--fov RADIANS] [--size WxH] [--night] [--rain 0..1] [--seed N]
//     [--frames N --step S] [--software] [--bench N] [--hdr]
// --eye replaces the camera; X runs along the pitch (0..105), Y across it
// (0..68), Z up, in metres. "--at ball" or "--at keeper" looks there.
// --portrait N films the face of the Nth figure in view, --near metres away
// and --turn radians round to his left.
// --steady FPS lets the picture shrink while frames take longer than that.
// --detail 0..2 and --scale 0.5..1 are the player's quality settings.
// --frames writes OUT_00.bmp, OUT_01.bmp, ... S seconds apart.

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "backends/imgui_impl_sdlrenderer3.h"
#include "controller/game_controller.h"
#include "global/language_manager.h"
#include "global/logger.h"
#include "global/paths.h"
#include "gui/render/gpu/match_gpu_painter.h"
#include "gui/render/match_render_snapshot.h"
#include "gui/render/match_renderer_3d.h"
#include "gui/widgets/theme.h"
#include "model/match_engine.h"

namespace
{
using RenderMath::Vec3;
using Options = std::map<std::string, std::string>;

Options parse(int count, char** values)
{
  Options options;
  for (int index = 1; index < count; ++index)
  {
    const std::string word = values[index];
    if (!word.starts_with("--"))
    {
      options["out"] = word;
    }
    else if (index + 1 < count &&
             !std::string_view(values[index + 1]).starts_with("--"))
    {
      options[word.substr(2)] = values[++index];
    }
    else
    {
      options[word.substr(2)] = "1";
    }
  }
  return options;
}

std::string valueOr(const Options& options, const std::string& key,
                    const std::string& otherwise)
{
  const auto found = options.find(key);
  return found != options.end() ? found->second : otherwise;
}

Vec3 pointOf(const std::string& text)
{
  Vec3 point;
  if (std::sscanf(text.c_str(), "%f,%f,%f", &point.x, &point.y, &point.z) != 3)
  {
    std::cerr << "not a point: " << text << '\n';
  }
  return point;
}

/** Films from where the command line says, whatever the game's camera does. */
class DirectedPainter final : public IMatchScenePainter
{
 public:
  DirectedPainter(std::unique_ptr<IMatchScenePainter> real, Options settings)
      : painter(std::move(real)), options(std::move(settings))
  {
  }
  bool paint(const MatchWorld& scene, const MatchViewport& viewport,
             ImDrawList& drawList) override
  {
    MatchWorld directed = scene;
    const std::string timeOpt = valueOr(options, "time", "");
    if (timeOpt == "afternoon")
    {
      directed.timeOfDay = MatchTimeOfDay::AFTERNOON;
      directed.day = true;
      directed.sunset = 0.0F;
    }
    else if (timeOpt == "sunset")
    {
      directed.timeOfDay = MatchTimeOfDay::SUNSET;
      directed.day = true;
      directed.sunset = 1.0F;
    }
    else if (timeOpt == "overcast")
    {
      directed.timeOfDay = MatchTimeOfDay::OVERCAST;
      directed.day = true;
      directed.overcast = 0.90F;
    }
    else if (timeOpt == "night")
    {
      directed.timeOfDay = MatchTimeOfDay::NIGHT;
      directed.day = false;
    }
    const std::string weatherOpt = valueOr(options, "weather", "");
    if (weatherOpt == "rain")
    {
      directed.weather = MatchWeather::RAIN;
      directed.rain = 0.78F;
      directed.wetness = 0.85F;
    }
    else if (weatherOpt == "storm")
    {
      directed.weather = MatchWeather::THUNDERSTORM;
      directed.rain = 1.0F;
      directed.wetness = 1.0F;
      directed.overcast = 1.0F;
    }
    else if (weatherOpt == "snow")
    {
      directed.weather = MatchWeather::SNOW;
      directed.snow = 0.90F;
      directed.wetness = 0.25F;
    }
    if (options.contains("rain"))
    {
      directed.rain = std::strtof(options.at("rain").c_str(), nullptr);
      directed.wetness = std::max(directed.rain, directed.wetness);
    }
    if (options.contains("snow"))
    {
      directed.snow = std::strtof(options.at("snow").c_str(), nullptr);
    }
    if (options.contains("lightning"))
    {
      directed.lightning =
          std::strtof(options.at("lightning").c_str(), nullptr);
      directed.weather = MatchWeather::THUNDERSTORM;
    }
    if (options.contains("eye"))
    {
      directed.eye = pointOf(options.at("eye"));
      directed.verticalFov =
          std::strtof(valueOr(options, "fov", "0.6").c_str(), nullptr);
      directed.target = targetOf(scene);
      directed.projection = RenderMath::Projection::make(
          directed.eye, directed.target, directed.verticalFov,
          directed.nearPlane, directed.farPlane, scene.projection.rect);
    }
    if (options.contains("portrait") && !scene.figures.empty())
    {
      const auto index =
          static_cast<std::size_t>(std::atoi(options.at("portrait").c_str()));
      const MatchFigure& figure = scene.figures[index % scene.figures.size()];
      const float turn =
          std::strtof(valueOr(options, "turn", "0.4").c_str(), nullptr);
      const float away =
          std::strtof(valueOr(options, "near", "1.6").c_str(), nullptr);
      const Vec3 ahead = figure.headForward;
      const Vec3 side = RenderMath::cross(figure.headUp, ahead);
      directed.target = figure.headCentre;
      directed.eye =
          figure.headCentre +
          ((ahead * std::cos(turn)) + (side * std::sin(turn))) * away;
      directed.verticalFov =
          std::strtof(valueOr(options, "fov", "0.24").c_str(), nullptr);
      directed.nearPlane = 0.2F;
      directed.projection = RenderMath::Projection::make(
          directed.eye, directed.target, directed.verticalFov,
          directed.nearPlane, directed.farPlane, scene.projection.rect);
    }
    return painter->paint(directed, viewport, drawList);
  }

 private:
  Vec3 targetOf(const MatchWorld& scene) const
  {
    const std::string at = valueOr(options, "at", "52.5,34,0");
    if (at == "ball")
    {
      return scene.ballCentre;
    }
    if (at != "keeper")
    {
      return pointOf(at);
    }
    Vec3 nearest;
    float best = 1e9F;
    for (const MatchFigure& figure : scene.figures)
    {
      const float distance = RenderMath::length(figure.root - scene.ballCentre);
      if (figure.goalkeeper && distance < best)
      {
        best = distance;
        nearest = figure.pelvis;
      }
    }
    return nearest;
  }

  std::unique_ptr<IMatchScenePainter> painter;
  Options options;
};

bool momentReached(const std::string& moment, const MatchRenderSnapshot& now)
{
  if (moment == "goal")
  {
    return now.goalCelebrationRemaining > 0.0F;
  }
  if (moment == "shot")
  {
    return now.ball.isShot;
  }
  if (moment == "dive")
  {
    return std::ranges::any_of(
        now.players, [](const MatchRenderPlayer& player)
        { return player.isGoalkeeper && player.onPitch && player.isDiving; });
  }
  return now.state == MatchState::PLAYING;
}

MatchCameraMode cameraOf(const std::string& name)
{
  if (name == "tactical") return MatchCameraMode::TACTICAL;
  if (name == "end") return MatchCameraMode::END;
  if (name == "follow") return MatchCameraMode::PLAYER_FOLLOW;
  return MatchCameraMode::BROADCAST;
}

/** The engine, played to just before the wanted moment. */
void playTo(MatchEngine& engine, const Options& options)
{
  const std::string moment = valueOr(options, "moment", "play");
  int left = std::atoi(valueOr(options, "nth", "1").c_str());
  bool was = false;
  while (engine.getState() != MatchState::FULL_TIME)
  {
    const bool is = momentReached(moment, buildMatchRenderSnapshot(engine));
    if (is && !was && --left <= 0)
    {
      break;
    }
    was = is;
    engine.advance(0.1F);
  }
}
}  // namespace

int main(int count, char** values)
{
  const Options options = parse(count, values);
  if (!options.contains("out"))
  {
    std::cerr << "usage: match_shot OUT.bmp [options], see the source\n";
    return 2;
  }
  Logger::init();
  LanguageManager::instance().loadLanguage(Language::EN);
  GameController controller;
  controller.newGame(98);
  const auto teams = controller.getTeams();
  const Team& home = teams[0].get();
  const Team& away = teams[1].get();
  MatchEngine engine(home.getLineup(), away.getLineup(), home.getStrategy(),
                     away.getStrategy(), controller.getStatsConfig(),
                     static_cast<std::uint32_t>(std::atoi(
                         valueOr(options, "seed", "424242").c_str())));

  int width = 1600;
  int height = 900;
  std::sscanf(valueOr(options, "size", "1600x900").c_str(), "%dx%d", &width,
              &height);
  SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
  if (!SDL_Init(SDL_INIT_VIDEO))
  {
    std::cerr << SDL_GetError() << '\n';
    return 1;
  }
  const bool hdr = options.contains("hdr");
  const SDL_PropertiesID made = SDL_CreateProperties();
  SDL_SetStringProperty(made, SDL_PROP_RENDERER_CREATE_NAME_STRING,
                        SDL_GPU_RENDERER);
  SDL_SetNumberProperty(made, SDL_PROP_RENDERER_CREATE_OUTPUT_COLORSPACE_NUMBER,
                        hdr ? SDL_COLORSPACE_SRGB_LINEAR : SDL_COLORSPACE_SRGB);
  SDL_Renderer* renderer = SDL_CreateRendererWithProperties(made);
  SDL_DestroyProperties(made);
  if (renderer == nullptr)
  {
    std::cerr << "no GPU renderer: " << SDL_GetError() << '\n';
    return 1;
  }
  SDL_Texture* canvas = SDL_CreateTexture(
      renderer, hdr ? SDL_PIXELFORMAT_RGBA64_FLOAT : SDL_PIXELFORMAT_RGBA32,
      SDL_TEXTUREACCESS_TARGET, width, height);
  SDL_SetRenderTarget(renderer, canvas);
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = {static_cast<float>(width), static_cast<float>(height)};
  io.Fonts->AddFontFromFileTTF(AssetPaths::font().c_str(), 20.0F);
  Theme::apply(Theme::Appearance{}, 1.0F);
  ImGui_ImplSDLRenderer3_Init(renderer);

  int status = 0;
  {
    MatchRenderer3D view;
    if (!options.contains("software"))
    {
      MatchGraphics graphics = MatchGraphics::of(
          static_cast<MatchGraphics::Detail>(std::clamp(
              std::atoi(valueOr(options, "detail", "2").c_str()), 0, 2)),
          std::strtof(valueOr(options, "scale", "1").c_str(), nullptr));
      graphics.steadyFps =
          std::strtof(valueOr(options, "steady", "0").c_str(), nullptr);
      auto painter = makeGpuMatchPainter(renderer, graphics);
      if (painter == nullptr)
      {
        std::cerr << "the GPU view did not start (see the log above)\n";
        return 1;
      }
      view.setPainter(
          std::make_unique<DirectedPainter>(std::move(painter), options));
    }
    MatchRenderOptions look;
    look.cameraMode = cameraOf(valueOr(
        options, "camera", options.contains("eye") ? "tactical" : "broadcast"));
    look.dayLook = !options.contains("night");
    constexpr float FRAME = 1.0F / 60.0F;
    look.frameSeconds = FRAME;
    const auto draw = [&](bool play)
    {
      ImGui_ImplSDLRenderer3_NewFrame();
      io.DeltaTime = FRAME;
      ImGui::NewFrame();
      if (play)
      {
        engine.update(FRAME);
      }
      const MatchRenderSnapshot snapshot = buildMatchRenderSnapshot(engine);
      ImGui::SetNextWindowPos({0.0F, 0.0F});
      ImGui::SetNextWindowSize(io.DisplaySize);
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
      ImGui::Begin(
          "shot", nullptr,
          ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground);
      view.render(snapshot, look,
                  {.x = 0.0F,
                   .y = 0.0F,
                   .width = io.DisplaySize.x,
                   .height = io.DisplaySize.y});
      ImGui::End();
      ImGui::PopStyleVar();
      ImGui::Render();
      SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
      SDL_RenderClear(renderer);
      ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
      SDL_FlushRenderer(renderer);
    };
    playTo(engine, options);
    const float wait =
        std::strtof(valueOr(options, "wait", "0.5").c_str(), nullptr);
    // The animation needs a few frames of play to settle.
    for (int frame = 0; frame < std::max(1, static_cast<int>(wait / FRAME));
         ++frame)
    {
      draw(true);
    }
    if (const int bench = std::atoi(valueOr(options, "bench", "0").c_str());
        bench > 0)
    {
      SDL_GPUDevice* device = SDL_GetGPURendererDevice(renderer);
      SDL_RenderPresent(renderer);
      SDL_WaitForGPUIdle(device);
      const auto started = std::chrono::steady_clock::now();
      for (int frame = 0; frame < bench; ++frame)
      {
        draw(true);
        SDL_RenderPresent(renderer);
        SDL_WaitForGPUIdle(device);
      }
      const std::chrono::duration<double, std::milli> spent =
          std::chrono::steady_clock::now() - started;
      std::cout << "frame, CPU and GPU one after the other: "
                << spent.count() / bench << " ms\n";
    }
    const int frames =
        std::max(1, std::atoi(valueOr(options, "frames", "1").c_str()));
    const float step =
        std::strtof(valueOr(options, "step", "0.1").c_str(), nullptr);
    for (int index = 0; index < frames; ++index)
    {
      SDL_Surface* picture = SDL_RenderReadPixels(renderer, nullptr);
      if (hdr && picture != nullptr)
      {
        float peak = 0.0F;
        for (int at = 0; at < picture->w * picture->h; ++at)
        {
          float red = 0.0F;
          float green = 0.0F;
          float blue = 0.0F;
          SDL_ReadSurfacePixelFloat(picture, at % picture->w, at / picture->w,
                                    &red, &green, &blue, nullptr);
          peak = std::max({peak, red, green, blue});
        }
        std::cout << "frame, brightest over paper white: " << peak << '\n';
      }
      std::string path = options.at("out");
      if (frames > 1)
      {
        const std::string number =
            (index < 10 ? "_0" : "_") + std::to_string(index);
        path.insert(std::min(path.rfind('.'), path.size()), number);
      }
      if (picture == nullptr || !SDL_SaveBMP(picture, path.c_str()))
      {
        std::cerr << SDL_GetError() << '\n';
        status = 1;
      }
      SDL_DestroySurface(picture);
      for (int frame = 0; index + 1 < frames &&
                          frame < std::max(1, static_cast<int>(step / FRAME));
           ++frame)
      {
        draw(true);
      }
    }
  }
  ImGui_ImplSDLRenderer3_Shutdown();
  ImGui::DestroyContext();
  SDL_DestroyTexture(canvas);
  SDL_DestroyRenderer(renderer);
  SDL_Quit();
  return status;
}
