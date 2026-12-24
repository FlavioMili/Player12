// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include <SDL3/SDL_gpu.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "gui/render/gpu/gpu_passes.h"

namespace MatchGpu
{
namespace
{
/** Tunable broadcast camera grading, bloom & DoF (ready for style packs). */
struct PostStyle
{
  /** x: day exposure, y: night exposure, z: bloom threshold, w: bloom knee. */
  std::array<float, 4> exposure{0.90F, 1.18F, 1.05F, 0.50F};
  /** x: day bloom, y: night bloom, z: vignette strength, w: saturation. */
  std::array<float, 4> look{0.09F, 0.25F, 0.15F, 1.0F};
  /** x: focus distance (m), y: dof strength, z: contrast (0 none .. 1 full
   * S-curve), w: sharpen. */
  std::array<float, 4> lens{50.0F, 0.0F, 0.45F, 0.15F};
  /** Day tint (rgb) & night tint (w unused). */
  std::array<float, 4> dayGrade{1.02F, 1.00F, 0.96F, 1.0F};
  std::array<float, 4> nightGrade{0.98F, 1.00F, 1.04F, 1.0F};
  /** x: brightest highlight over paper white, y: 1 when the screen wants
   * linear light (both set per frame). */
  std::array<float, 4> display{1.0F, 0.0F, 0.0F, 0.0F};
};

struct BlurUniforms
{
  /** xy texel step direction, z threshold, w knee. */
  std::array<float, 4> step{};
};

constexpr PostStyle DEFAULT_STYLE{};

/** Broadcast post-processing: HDR bloom, replay depth-of-field, ACES grading.
 */
class BroadcastPost final : public PostProcess
{
 public:
  bool create(const Context& context) override
  {
    PipelineDesc down;
    down.vertex = "fullscreen.vert";
    down.fragment = "post_bloom_down.frag";
    down.vertexResources = {.uniformBuffers = 0};
    down.fragmentResources = {.samplers = 1, .uniformBuffers = 2};
    down.cull = SDL_GPU_CULLMODE_NONE;
    down.fullscreen = context.hdrFormat();
    downPipeline = context.pipeline(down);

    PipelineDesc blur = down;
    blur.fragment = "post_bloom_blur.frag";
    blurPipeline = context.pipeline(blur);

    PipelineDesc comp;
    comp.vertex = "fullscreen.vert";
    comp.fragment = "post.frag";
    comp.vertexResources = {.uniformBuffers = 0};
    comp.fragmentResources = {.samplers = 2, .uniformBuffers = 2};
    comp.cull = SDL_GPU_CULLMODE_NONE;
    comp.fullscreen = context.outputFormat();
    compositePipeline = context.pipeline(comp);

    PipelineDesc smooth = down;
    smooth.fragment = "post_edges.frag";
    smooth.fragmentResources = {.samplers = 1, .uniformBuffers = 2};
    smooth.fullscreen = context.outputFormat();
    edgePipeline = context.pipeline(smooth);

    PipelineDesc enlarge = smooth;
    enlarge.fragment = "post_upscale.frag";
    upscalePipeline = context.pipeline(enlarge);

    if (context.temporal())
    {
      PipelineDesc over = smooth;
      over.fragment = "post_temporal.frag";
      over.fragmentResources = {.samplers = 3, .uniformBuffers = 2};
      over.fullscreen = historyFormat(context);
      over.fullscreenSecond = context.outputFormat();
      temporalPipeline = context.pipeline(over);
      PipelineDesc way = over;
      way.fullscreenSecond = SDL_GPU_TEXTUREFORMAT_INVALID;
      way.fragment = "post_travel.frag";
      way.fragmentResources = {.samplers = 2, .uniformBuffers = 2};
      way.fullscreen = HDR_FORMAT;
      travelPipeline = context.pipeline(way);
      if (temporalPipeline == nullptr || travelPipeline == nullptr)
      {
        return false;
      }
    }

    sampler = context.sampler(SDL_GPU_FILTER_LINEAR,
                              SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE);
    return downPipeline != nullptr && blurPipeline != nullptr &&
           compositePipeline != nullptr && edgePipeline != nullptr &&
           upscalePipeline != nullptr && sampler != nullptr;
  }

  void release(const Context& context) override
  {
    releaseBloom(context);
    releaseGraded(context);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), edgePipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), upscalePipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), temporalPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), travelPipeline);
    releaseHistory(context);
    releaseKept(context);
    if (travel != nullptr) SDL_ReleaseGPUTexture(context.device(), travel);
    travel = nullptr;
    SDL_ReleaseGPUGraphicsPipeline(context.device(), downPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), blurPipeline);
    SDL_ReleaseGPUGraphicsPipeline(context.device(), compositePipeline);
    SDL_ReleaseGPUSampler(context.device(), sampler);
  }

  void run(const Frame& frame, SDL_GPUTexture* hdr,
           SDL_GPUTexture* output) override
  {
    keepSizes(frame);
    const std::uint32_t bw = std::max(frame.width / 4U, 16U);
    const std::uint32_t bh = std::max(frame.height / 4U, 16U);
    ensureBloomTargets(frame.context, bw, bh);

    PostStyle style = DEFAULT_STYLE;
    style.lens[0] = 50.0F;
    style.lens[1] = 0.0F;
    // Pictures built over several frames are made crisp at the very end.
    if (frame.temporal != nullptr) style.lens[3] = 0.0F;
    const bool linear = frame.context.outputFormat() != OUTPUT_FORMAT;
    style.display = {std::max(frame.headroom, 1.0F), linear ? 1.0F : 0.0F, 0.0F,
                     0.0F};

    if (bloomA != nullptr && bloomB != nullptr)
    {
      // 1. Bright-pass 1/4-res downsample.
      const BlurUniforms downUni{
          .step = {1.0F / static_cast<float>(frame.width),
                   1.0F / static_cast<float>(frame.height), style.exposure[2],
                   style.exposure[3]}};
      runPass(frame, downPipeline, hdr, bloomA, downUni);

      // 2. Horizontal separable Gaussian blur.
      const BlurUniforms blurH{
          .step = {1.35F / static_cast<float>(bw), 0.0F, 0.0F, 0.0F}};
      runPass(frame, blurPipeline, bloomA, bloomB, blurH);

      // 3. Vertical separable Gaussian blur.
      const BlurUniforms blurV{
          .step = {0.0F, 1.35F / static_cast<float>(bh), 0.0F, 0.0F}};
      runPass(frame, blurPipeline, bloomB, bloomA, blurV);
    }

    // 4. Final composite: replay DoF, bloom blend, ACES tone map, grade,
    // dither.
    SDL_GPUColorTargetInfo target{};
    ensureGraded(frame);
    // Without the extra picture the edges stay as they are.
    target.texture = graded != nullptr ? graded : output;
    target.load_op = SDL_GPU_LOADOP_DONT_CARE;
    target.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* pass =
        SDL_BeginGPURenderPass(frame.commands, &target, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, compositePipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &style, sizeof(style));
    const std::array<SDL_GPUTextureSamplerBinding, 2> bindings{{
        {.texture = hdr, .sampler = sampler},
        {.texture = bloomA != nullptr ? bloomA : hdr, .sampler = sampler},
    }};
    SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                                static_cast<Uint32>(bindings.size()));
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);

    // 5. Add it to what earlier frames drew, or, when it stands alone, smooth
    // the edges left in it.
    if (graded != nullptr && frame.temporal != nullptr && ensureHistory(frame))
    {
      constexpr float CRISPNESS = 0.7F;
      addToHistory(frame, output,
                   {style.display[0], style.display[1], CRISPNESS, 0.0F});
    }
    else if (graded != nullptr)
    {
      if (smoothed != nullptr)
      {
        // The last pass alone converts to what the screen wants.
        runPass(frame, edgePipeline, graded, smoothed, {});
        runPass(frame, upscalePipeline, smoothed, output,
                {.step = style.display});
      }
      else
      {
        runPass(frame, edgePipeline, graded, output, {.step = style.display});
      }
    }
  }

 private:
  /** Finer than the screen, so that small additions are not lost. */
  static SDL_GPUTextureFormat historyFormat(const Context& context)
  {
    return context.outputFormat() == OUTPUT_FORMAT
               ? SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM
               : HDR_FORMAT;
  }

  /** The textures that follow the size of the drawn picture. */
  struct Sized
  {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    SDL_GPUTexture* graded = nullptr;
    SDL_GPUTexture* travel = nullptr;
    SDL_GPUTexture* bloomA = nullptr;
    SDL_GPUTexture* bloomB = nullptr;
  };

  /** While pictures build on each other, puts the textures of the last size
   * aside and takes up those of this one: see Painter::prepareTargets(). */
  void keepSizes(const Frame& frame)
  {
    if (frame.temporal == nullptr) return;
    if (historyW != frame.shownWidth || historyH != frame.shownHeight)
    {
      releaseKept(frame.context);
      return;
    }
    if (graded == nullptr ||
        (gradedW == frame.width && gradedH == frame.height))
    {
      return;
    }
    kept.push_back({gradedW, gradedH, graded, travel, bloomA, bloomB});
    graded = travel = bloomA = bloomB = nullptr;
    const auto found = std::ranges::find_if(
        kept, [&](const Sized& set)
        { return set.width == frame.width && set.height == frame.height; });
    if (found == kept.end()) return;
    gradedW = travelW = frame.width;
    gradedH = travelH = frame.height;
    bloomW = std::max(frame.width / 4U, 16U);
    bloomH = std::max(frame.height / 4U, 16U);
    graded = found->graded;
    travel = found->travel;
    bloomA = found->bloomA;
    bloomB = found->bloomB;
    kept.erase(found);
  }

  void releaseKept(const Context& context)
  {
    for (const Sized& set : kept)
    {
      for (SDL_GPUTexture* texture :
           {set.graded, set.travel, set.bloomA, set.bloomB})
      {
        if (texture != nullptr)
        {
          SDL_ReleaseGPUTexture(context.device(), texture);
        }
      }
    }
    kept.clear();
  }

  bool ensureHistory(const Frame& frame)
  {
    const bool sameScreen = history[0] != nullptr &&
                            historyW == frame.shownWidth &&
                            historyH == frame.shownHeight;
    if (travel == nullptr || !sameScreen || travelW != frame.width ||
        travelH != frame.height)
    {
      if (travel != nullptr)
      {
        SDL_ReleaseGPUTexture(frame.context.device(), travel);
      }
      travelW = frame.width;
      travelH = frame.height;
      travel = frame.context.target(
          HDR_FORMAT, travelW, travelH,
          SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    }
    if (sameScreen) return travel != nullptr;
    releaseHistory(frame.context);
    historyW = frame.shownWidth;
    historyH = frame.shownHeight;
    for (SDL_GPUTexture*& picture : history)
    {
      picture = frame.context.target(
          historyFormat(frame.context), historyW, historyH,
          SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    }
    freshHistory = true;
    return history[0] != nullptr && history[1] != nullptr && travel != nullptr;
  }

  void releaseHistory(const Context& context)
  {
    for (SDL_GPUTexture*& picture : history)
    {
      if (picture != nullptr) SDL_ReleaseGPUTexture(context.device(), picture);
      picture = nullptr;
    }
  }

  /** Adds this frame to the picture so far and shows that. */
  void addToHistory(const Frame& frame, SDL_GPUTexture* output,
                    const TemporalUniforms::Vec4& display)
  {
    TemporalUniforms uniforms = *frame.temporal;
    uniforms.display = display;
    if (freshHistory) uniforms.jitter[2] = 1.0F;
    freshHistory = false;
    const std::size_t next = 1U - newest;
    gather(frame, uniforms, travelPipeline, travel,
           std::array{frame.depth, frame.motion}, nullptr);
    gather(frame, uniforms, temporalPipeline, history[next],
           std::array{graded, travel, history[newest]}, output);
    newest = next;
  }

  template <std::size_t N>
  void gather(const Frame& frame, const TemporalUniforms& uniforms,
              SDL_GPUGraphicsPipeline* pipeline, SDL_GPUTexture* into,
              const std::array<SDL_GPUTexture*, N>& sources,
              SDL_GPUTexture* andInto) const
  {
    std::array<SDL_GPUColorTargetInfo, 2> targets{};
    targets[0].texture = into;
    targets[1].texture = andInto;
    for (SDL_GPUColorTargetInfo& target : targets)
    {
      target.load_op = SDL_GPU_LOADOP_DONT_CARE;
      target.store_op = SDL_GPU_STOREOP_STORE;
    }
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(
        frame.commands, targets.data(), andInto != nullptr ? 2U : 1U, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &uniforms,
                                   sizeof(uniforms));
    std::array<SDL_GPUTextureSamplerBinding, N> bindings{};
    for (std::size_t slot = 0; slot < N; ++slot)
    {
      bindings[slot] = {.texture = sources[slot], .sampler = sampler};
    }
    SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                                static_cast<Uint32>(N));
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
  }

  void ensureGraded(const Frame& frame)
  {
    const bool enlarged =
        frame.temporal == nullptr &&
        (frame.shownWidth != frame.width || frame.shownHeight != frame.height);
    if (graded != nullptr && gradedW == frame.width &&
        gradedH == frame.height && enlarged == (smoothed != nullptr))
    {
      return;
    }
    releaseGraded(frame.context);
    gradedW = frame.width;
    gradedH = frame.height;
    constexpr SDL_GPUTextureUsageFlags USAGE =
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    graded = frame.context.target(frame.context.outputFormat(), gradedW,
                                  gradedH, USAGE);
    if (enlarged)
    {
      smoothed = frame.context.target(frame.context.outputFormat(), gradedW,
                                      gradedH, USAGE);
    }
  }

  void releaseGraded(const Context& context)
  {
    if (graded != nullptr)
    {
      SDL_ReleaseGPUTexture(context.device(), graded);
      graded = nullptr;
    }
    if (smoothed != nullptr)
    {
      SDL_ReleaseGPUTexture(context.device(), smoothed);
      smoothed = nullptr;
    }
  }

  void runPass(const Frame& frame, SDL_GPUGraphicsPipeline* pipe,
               SDL_GPUTexture* src, SDL_GPUTexture* dst,
               const BlurUniforms& uni) const
  {
    SDL_GPUColorTargetInfo target{};
    target.texture = dst;
    target.load_op = SDL_GPU_LOADOP_DONT_CARE;
    target.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass* pass =
        SDL_BeginGPURenderPass(frame.commands, &target, 1, nullptr);
    SDL_BindGPUGraphicsPipeline(pass, pipe);
    SDL_PushGPUFragmentUniformData(frame.commands, 1, &uni, sizeof(uni));
    const SDL_GPUTextureSamplerBinding srcBind{.texture = src,
                                               .sampler = sampler};
    SDL_BindGPUFragmentSamplers(pass, 0, &srcBind, 1);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
  }

  void ensureBloomTargets(const Context& context, std::uint32_t w,
                          std::uint32_t h)
  {
    if (bloomA != nullptr && bloomW == w && bloomH == h)
    {
      return;
    }
    releaseBloom(context);
    bloomW = w;
    bloomH = h;
    constexpr SDL_GPUTextureUsageFlags USAGE =
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    const SDL_GPUTextureFormat hdrFmt = context.hdrFormat();
    bloomA = context.target(hdrFmt, w, h, USAGE);
    bloomB = context.target(hdrFmt, w, h, USAGE);
  }

  void releaseBloom(const Context& context)
  {
    if (bloomA != nullptr)
    {
      SDL_ReleaseGPUTexture(context.device(), bloomA);
      bloomA = nullptr;
    }
    if (bloomB != nullptr)
    {
      SDL_ReleaseGPUTexture(context.device(), bloomB);
      bloomB = nullptr;
    }
  }

  SDL_GPUGraphicsPipeline* downPipeline = nullptr;
  SDL_GPUGraphicsPipeline* blurPipeline = nullptr;
  SDL_GPUGraphicsPipeline* compositePipeline = nullptr;
  SDL_GPUGraphicsPipeline* edgePipeline = nullptr;
  /** The graded picture before its edges are smoothed. */
  SDL_GPUTexture* graded = nullptr;
  /** After that, when it still has to be enlarged. */
  SDL_GPUTexture* smoothed = nullptr;
  SDL_GPUGraphicsPipeline* upscalePipeline = nullptr;
  SDL_GPUGraphicsPipeline* temporalPipeline = nullptr;
  /** The picture so far; `newest` is read while the other is written. */
  std::array<SDL_GPUTexture*, 2> history{};
  std::size_t newest = 0;
  bool freshHistory = true;
  std::uint32_t historyW = 0;
  std::uint32_t historyH = 0;
  /** How far each drawn pixel has come since the last frame. */
  SDL_GPUGraphicsPipeline* travelPipeline = nullptr;
  SDL_GPUTexture* travel = nullptr;
  std::vector<Sized> kept;
  std::uint32_t travelW = 0;
  std::uint32_t travelH = 0;
  std::uint32_t gradedW = 0;
  std::uint32_t gradedH = 0;
  SDL_GPUSampler* sampler = nullptr;
  SDL_GPUTexture* bloomA = nullptr;
  SDL_GPUTexture* bloomB = nullptr;
  std::uint32_t bloomW = 0;
  std::uint32_t bloomH = 0;
};
}  // namespace

std::unique_ptr<PostProcess> makePostProcess()
{
  return std::make_unique<BroadcastPost>();
}
}  // namespace MatchGpu
