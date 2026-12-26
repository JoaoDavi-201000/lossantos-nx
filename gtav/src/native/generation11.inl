// FrameGen adapted from LoLrD/gtav-nx v0.3.0 lsfg_present.cpp. GPL-3.0.
// This adapter runs on the existing submission thread. No extra CPU core.
#include "fg/lsfg_order.h"
#include "filters11/generated.h"
#include <lsfg/backend/binding.hpp>
#include <lsfg/backend/cache_load.hpp>
#include <lsfg/backend/layout.hpp>
#include <lsfg/backend/schedule.hpp>
#include <lsfg/common/cache_format.hpp>
#include <lsfg/common/cache_store.hpp>
#include <lsfg/common/dksh.hpp>
#include <lsfg/common/error.hpp>
#include <lsfg/common/image_graph.hpp>
#include <lsfg/common/shader_set.hpp>
#include <stdexcept>
#include <span>
#include <algorithm>
#include <array>
#include <vector>
#include <cstring>
#include <memory>
#include <rex/logging.h>
REXCVAR_DECLARE(int32_t, gtav_lsfg_mode);
namespace renut::gpu::lsfg_present {
namespace backend = ::lsfg::backend;
namespace graph = ::lsfg::graph;

constexpr uint32_t kDescriptorSize = sizeof(DkImageDescriptor);
static_assert(sizeof(DkImageDescriptor) == sizeof(DkSamplerDescriptor));
static_assert(backend::uniform_buffer_stride % DK_UNIFORM_BUF_ALIGNMENT == 0);
static_assert(backend::max_texture_slots <= DK_NUM_TEXTURE_BINDINGS);
static_assert(backend::max_storage_slots <= DK_NUM_IMAGE_BINDINGS);
constexpr uint64_t kMemoryBudget = 128ull * 1024 * 1024;  // Cemu-nx's
constexpr uint8_t kHazardRead = 1, kHazardWritten = 2;
[[noreturn]] void Fail(const std::string &why) { throw std::runtime_error(why); }
std::string Name(::lsfg::ErrorCode code) { return std::string(::lsfg::error_name(code)); }

uint32_t AlignUp(uint32_t v, uint32_t a) { return (v + a - 1) & ~(a - 1); }

struct Block {
  DkMemBlock block = nullptr;
  Block() = default;
  Block(DkDevice dev, uint32_t size, uint32_t flags) {
    DkMemBlockMaker m;
    dkMemBlockMakerDefaults(&m, dev, AlignUp(std::max<uint32_t>(size, 1), DK_MEMBLOCK_ALIGNMENT));
    m.flags = flags;
    block = dkMemBlockCreate(&m);
    if (!block)
      Fail("out of memory");
  }
  ~Block() {
    if (block)
      dkMemBlockDestroy(block);
  }
  Block(const Block &) = delete;
  Block &operator=(const Block &) = delete;
  void *cpu() const { return dkMemBlockGetCpuAddr(block); }
  DkGpuAddr gpu() const { return dkMemBlockGetGpuAddr(block); }
};

DkImageFormat FormatOf(graph::Format format) {
  switch (format) {
    case graph::Format::rgba8: return DkImageFormat_RGBA8_Unorm;
    case graph::Format::r8: return DkImageFormat_R8_Unorm;
    case graph::Format::rgba16f: return DkImageFormat_RGBA16_Float;
  }
  return DkImageFormat_None;
}

void DescribeSampler(uint32_t index, DkSampler *sampler) {
  dkSamplerDefaults(sampler);
  sampler->minFilter = DkFilter_Linear;
  sampler->magFilter = DkFilter_Linear;
  sampler->mipFilter = DkMipFilter_Linear;
  const bool edge = index == uint32_t(graph::Sampler::edge) || index == backend::introduced_sampler;
  for (DkWrapMode &mode : sampler->wrapMode)
    mode = edge ? DkWrapMode_ClampToEdge : DkWrapMode_ClampToBorder;
  if (index == uint32_t(graph::Sampler::border_white))
    for (auto &channel : sampler->borderColor)
      channel.value_f = 1.0f;
}

// An RGBA8 image of its own (history: blitted into, sampled; generated: written by the chain, blitted out).
struct OwnImage {
  std::unique_ptr<Block> memory;
  DkImageLayout layout{};
  DkImage image{};
  uint32_t w = 0, h = 0;
  OwnImage(DkDevice dev, uint32_t width, uint32_t height, DkImageFormat format = DkImageFormat_RGBA8_Unorm)
      : w(width), h(height) {
    DkImageLayoutMaker m;
    dkImageLayoutMakerDefaults(&m, dev);
    m.flags = DkImageFlags_UsageRender | DkImageFlags_Usage2DEngine |
              (format == DkImageFormat_RGBA8_Unorm ? uint32_t(DkImageFlags_UsageLoadStore) : 0u);
    m.format = format;
    m.dimensions[0] = width;
    m.dimensions[1] = height;
    dkImageLayoutInitialize(&layout, &m);
    memory = std::make_unique<Block>(dev, uint32_t(dkImageLayoutGetSize(&layout)),
                                     DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image | DkMemBlockFlags_ZeroFillInit);
    dkImageInitialize(&image, &layout, memory->block, 0);
  }
};

// renut_lsfg_profile_passes: a wait and a timestamp after a dispatch of this chain slot (defined with the profile).
inline void ProfPassMark(DkCmdBuf, uint32_t){}

class FrameGen {
 public:
  // LSFG GPU round (2026-12-17): how a frame's chain is recorded.
  struct Options {
    bool waves = false;     // renut_lsfg_waves: the dispatches in waves (lsfg_order.h); false: the graph's own order
    int direct_slot = -1;   // renut_lsfg_direct_out: 0 / 1, the last pass stores into that output (SetOutputs); -1: its own image
    bool pass_marks = false;  // renut_lsfg_profile_passes
  };
  static constexpr uint32_t kOutputs = 2;  // the present's two slots

  FrameGen(DkDevice dev, uint32_t width, uint32_t height, uint32_t flow, bool performance, uint32_t generated_frames)
      : device_(dev), w_(width), h_(height) {
    config_.performance = performance;
    config_.generated_frames = std::clamp(generated_frames, 1u, graph::max_generated_frames);
    config_.flow_numerator = 1;
    config_.flow_denominator = flow >= 3 ? 4u : flow >= 2 ? 2u : 1u;

    const unsigned mode = performance ? 1u : 2u;
    const auto location = gtav::video::cache(mode);
    const bool embedded = (::lsfg::cache::embedded_mask() & (1u<<mode)) != 0;
    if (const auto code = ::lsfg::cache::read_mode(mode,location,cache_); !::lsfg::succeeded(code))
      Fail(std::string(embedded ? "embedded" : "SD") + " shader cache rejected (" + Name(code) + ")");
    REXLOG_INFO("[lsfg] {} cache from {}", performance ? "Performance" : "Quality", embedded ? "local build" : location);
    if (const auto code = graph::build(config_, cache_.graph); !::lsfg::succeeded(code))
      Fail("no chain for this configuration (" + Name(code) + ")");
    ::lsfg::cache::describe(cache_.header, cache_.graph);
    {
      std::vector<::lsfg::cache::PassEntry> passes;
      std::vector<::lsfg::cache::SlotEntry> slots;
      for (const auto &pass : cache_.passes) {
        auto entry = pass.entry;
        entry.slot_first = uint32_t(slots.size());
        passes.push_back(entry);
        slots.insert(slots.end(), pass.slots.begin(), pass.slots.end());
      }
      if (const auto code = ::lsfg::cache::validate(cache_.header, passes, slots, cache_.graph); !::lsfg::succeeded(code))
        Fail("the prepared shaders do not fit this configuration (" + Name(code) + ")");
    }
    if (const auto code = backend::schedule(cache_.graph, schedule_); !::lsfg::succeeded(code))
      Fail("the chain cannot be scheduled (" + Name(code) + ")");
    if (schedule_.cycle == 0)
      Fail("an empty schedule");

    // The passes' code in one block.
    {
      std::vector<uint32_t> offsets;
      backend::Arena arena;
      for (const auto &pass : cache_.passes) {
        ::lsfg::dksh::FileHeader header;
        std::memcpy(&header, pass.dksh.data(), sizeof(header));
        offsets.push_back(arena.place(header.code_size, DK_SHADER_CODE_ALIGNMENT));
      }
      (void)arena.place(DK_SHADER_CODE_UNUSABLE_SIZE, 1);
      if (arena.overflowed())
        Fail("its shaders do not fit in one code block");
      code_ = std::make_unique<Block>(device_, uint32_t(arena.block_size()),
                                      DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached | DkMemBlockFlags_Code);
      auto *bytes = static_cast<uint8_t *>(code_->cpu());
      shaders_.assign(cache_.passes.size(), DkShader{});
      for (size_t i = 0; i < cache_.passes.size(); ++i) {
        const auto &pass = cache_.passes[i];
        ::lsfg::dksh::FileHeader header;
        std::memcpy(&header, pass.dksh.data(), sizeof(header));
        std::memcpy(bytes + offsets[i], pass.dksh.data() + header.control_size, header.code_size);
        DkShaderMaker maker;
        dkShaderMakerDefaults(&maker, code_->block, offsets[i]);
        maker.control = pass.dksh.data();
        dkShaderInitialize(&shaders_[i], &maker);
        ::lsfg::dksh::ComputeProgram program;
        if (::lsfg::succeeded(::lsfg::dksh::validate(
                std::span<const std::uint8_t>(pass.dksh.data(), pass.dksh.size()), program)))
          max_scratch_ = std::max(max_scratch_, program.per_warp_scratch_bytes);
        if (!dkShaderIsValid(&shaders_[i]))
          Fail("one of its shaders would not load");
      }
    }

    if (max_scratch_ > (64u << 10))
      Fail("its shaders need " + std::to_string(max_scratch_) + " bytes of scratch a warp, the queue has 65536");
    const backend::Request request{
        .config = config_,
        .precision = ::lsfg::cache::Precision::high,
        .output = {width, height},
        .memory_budget_bytes = kMemoryBudget,
    };
    backend::Rejection why;
    if (!backend::accept(cache_, request, plan_, why))
      Fail("the chain cannot run at " + std::to_string(width) + "x" + std::to_string(height) + " (" +
           std::string(why.reason) + ")");
    if (const auto code = backend::describe(cache_.graph, layout_); !::lsfg::succeeded(code))
      Fail("its descriptors cannot be laid out (" + Name(code) + ")");
    for (uint32_t d = 0; d < cache_.graph.dispatches.size(); ++d)
      for (uint32_t phase = 0; phase < cache_.graph.dispatches[d].variant_count; ++phase) {
        backend::DispatchBinding binding;
        if (const auto code = backend::bind(cache_, plan_, layout_, d, phase, binding); !::lsfg::succeeded(code))
          Fail("dispatch " + std::to_string(d) + " cannot be bound (" + Name(code) + ")");
      }

    // The history and generated frames as images of their own, the rest one zero-filled block.
    const size_t count = plan_.images.size();
    std::vector<DkImageLayout> layouts(count);
    std::vector<uint32_t> offsets(count, 0);
    std::vector<bool> owned(count, false);
    images_.assign(count, DkImage{});
    chain_.assign(count, nullptr);
    backend::Arena arena;
    for (uint32_t i = 0; i < count; ++i) {
      const auto &image = plan_.images[i];
      if (image.role == graph::ImageRole::history || image.role == graph::ImageRole::generated) {
        auto made = std::make_unique<OwnImage>(device_, image.extent.width, image.extent.height);
        chain_[i] = &made->image;
        if (image.role == graph::ImageRole::history) {
          if (i >= graph::history_image_count)
            Fail("a history image out of place");
          history_[i] = std::move(made);
        } else {
          if (i != graph::history_image_count + generated_.size())
            Fail("a generated image out of place");
          generated_.push_back(std::move(made));
        }
        continue;
      }
      DkImageLayoutMaker maker;
      dkImageLayoutMakerDefaults(&maker, device_);
      // deko3d lays out 6..8 rows with one-gob tiles but describes the image with two (Cemu-nx's note).
      maker.flags = DkImageFlags_UsageLoadStore | (image.extent.height <= 8 ? DkImageFlags_CustomTileSize : 0u);
      maker.tileSize = DkTileSize_OneGob;
      maker.format = FormatOf(image.format);
      maker.dimensions[0] = image.extent.width;
      maker.dimensions[1] = image.extent.height;
      dkImageLayoutInitialize(&layouts[i], &maker);
      offsets[i] = arena.place(dkImageLayoutGetSize(&layouts[i]), dkImageLayoutGetAlignment(&layouts[i]));
      owned[i] = true;
    }
    if (!history_[0] || !history_[1] || generated_.size() != config_.generated_frames)
      Fail("unexpected history / output images");
    if (arena.overflowed())
      Fail("its images do not fit in one memory block");
    image_memory_ = std::make_unique<Block>(device_, uint32_t(arena.block_size()),
                                            DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image | DkMemBlockFlags_ZeroFillInit);
    for (uint32_t i = 0; i < count; ++i)
      if (owned[i]) {
        dkImageInitialize(&images_[i], &layouts[i], image_memory_->block, offsets[i]);
        chain_[i] = &images_[i];
      }

    image_descriptors_ = layout_.image_descriptors;
    // LSFG GPU round: kOutputs more descriptors after the chain's, for the images the last pass may store into
    // directly (SetOutputs; zero until then, and never bound before it).
    image_set_ = std::make_unique<Block>(device_, (image_descriptors_ + kOutputs) * kDescriptorSize,
                                         DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached);
    std::memset(image_set_->cpu(), 0, size_t(image_descriptors_ + kOutputs) * kDescriptorSize);
    sampler_set_ = std::make_unique<Block>(device_, backend::sampler_descriptor_count * kDescriptorSize,
                                           DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached);
    auto *table = static_cast<uint8_t *>(image_set_->cpu());
    for (uint32_t i = 0; i < layout_.images.size(); ++i) {
      const auto &entry = layout_.images[i];
      if (i >= chain_.size() || !chain_[i])
        continue;
      DkImageView view;
      dkImageViewDefaults(&view, chain_[i]);
      if (entry.sampled != backend::no_descriptor)
        dkImageDescriptorInitialize(reinterpret_cast<DkImageDescriptor *>(table + entry.sampled * kDescriptorSize), &view,
                                    false, false);
      if (entry.storage != backend::no_descriptor)
        dkImageDescriptorInitialize(reinterpret_cast<DkImageDescriptor *>(table + entry.storage * kDescriptorSize), &view,
                                    true, false);
    }
    auto *samplers = static_cast<uint8_t *>(sampler_set_->cpu());
    for (uint32_t i = 0; i < backend::sampler_descriptor_count; ++i) {
      DkSampler sampler;
      DescribeSampler(i, &sampler);
      dkSamplerDescriptorInitialize(reinterpret_cast<DkSamplerDescriptor *>(samplers + i * kDescriptorSize), &sampler);
    }
    if (plan_.uniform_buffers) {
      uniforms_ = std::make_unique<Block>(device_, plan_.uniform_buffers * backend::uniform_buffer_stride,
                                          DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached);
      auto *u = static_cast<uint8_t *>(uniforms_->cpu());
      for (uint32_t i = 0; i < plan_.uniform_buffers; ++i) {
        const graph::ConstantBuffer contents = graph::constant_buffer(i, config_);
        std::memcpy(u + i * backend::uniform_buffer_stride, &contents, sizeof(contents));
      }
    }
    hazards_.assign(cache_.graph.images.size(), 0);
    hazard_images_.reserve(cache_.graph.images.size());
    // LSFG GPU round (renut_lsfg_waves): each phase's dispatches in waves, made and checked here once. A phase that
    // cannot be ordered, or whose waves fail the check against the graph's order, leaves every phase in the graph's
    // own order (the form before).
    uint32_t waits_plain = 0, waits_waves = 0;
    waves_.assign(schedule_.cycle, {});
    for (uint32_t phase = 0; phase < schedule_.cycle; ++phase) {
      std::vector<lsfg_order::Step> plain;
      if (!lsfg_order::Waves(cache_.graph, phase, waves_[phase]) ||
          !lsfg_order::SameResult(cache_.graph, phase, waves_[phase]) ||
          !lsfg_order::GraphOrder(cache_.graph, phase, plain) ||
          lsfg_order::Waits(waves_[phase]) > lsfg_order::Waits(plain)) {
        REXLOG_WARN("[lsfg] phase {}: the chain's waves were not made or failed their check: the graph's own order", phase);
        waves_.clear();
        break;
      }
      waits_plain = std::max(waits_plain, lsfg_order::Waits(plain));
      waits_waves = std::max(waits_waves, lsfg_order::Waits(waves_[phase]));
    }
    REXLOG_INFO("[lsfg] ready {}x{} {} flow 1/{} x{}: {} passes, {} dispatches, cycle {}, warmup {}, {:.1f} MiB own, scratch {}; "
                "waits a frame: {} in the graph's order, {}",
                width, height, performance ? "performance" : "quality", config_.flow_denominator,
                config_.generated_frames + 1, cache_.passes.size(), cache_.graph.dispatches.size(), schedule_.cycle,
                schedule_.warmup_frames, double(arena.used()) / 1048576.0, max_scratch_, waits_plain,
                waves_.empty() ? std::string("no waves") : std::to_string(waits_waves) + " in waves");
  }

  const DkImage &Input() const { return History(phase_); }
  uint32_t InputIndex() const { return phase_ % graph::history_image_count; }
  // LSFG GPU round (renut_lsfg_draw_into_history): the history images are the caller's (two RGBA8 images of the
  // generator's size that Renut draws into) in place of the generator's own, which are freed. Their descriptors are
  // written here: the caller has the queue idle of this chain and the present thread idle. The chain starts again (what
  // the old images held is gone). false: refused, nothing changed.
  bool SetHistory(const DkImage *a, const DkImage *b, uint32_t width, uint32_t height) {
    if (!a || !b || a == b || width != w_ || height != h_ || schedule_.cycle % graph::history_image_count != 0)
      return false;  // (an odd cycle would change the history image's turn at its wrap)
    const DkImage *images[graph::history_image_count] = {a, b};
    auto *table = static_cast<uint8_t *>(image_set_->cpu());
    for (uint32_t i = 0; i < graph::history_image_count; ++i) {
      if (i >= layout_.images.size() || layout_.images[i].sampled == backend::no_descriptor ||
          layout_.images[i].storage != backend::no_descriptor)
        return false;  // a history image the chain does not sample, or stores into: not this chain's form
    }
    for (uint32_t i = 0; i < graph::history_image_count; ++i) {
      DkImageView view;
      dkImageViewDefaults(&view, images[i]);
      dkImageDescriptorInitialize(
          reinterpret_cast<DkImageDescriptor *>(table + layout_.images[i].sampled * kDescriptorSize), &view, false, false);
      external_[i] = images[i];
      chain_[i] = images[i];
      history_[i].reset();
    }
    Reset();
    return true;
  }
  bool HasHistory(const DkImage *a, const DkImage *b) const { return external_[0] == a && external_[1] == b; }
  bool ExternalHistory() const { return external_[0] != nullptr; }
  // The phase moved on by one so that the next input is history image 'index' (a frame drawn into the other one's
  // turn); the chain starts again.
  void AlignInput(uint32_t index) {
    if (InputIndex() != index % graph::history_image_count && schedule_.cycle % graph::history_image_count == 0) {
      phase_ = (phase_ + 1) % schedule_.cycle;
      Reset();
    }
  }
  bool HasWaves() const { return !waves_.empty(); }
  // LSFG GPU round (renut_lsfg_direct_out): the two images the last pass may store into in place of the generator's
  // own (the present's display images of its slots): RGBA8, load / store, the generator's size, one generated frame.
  // Their descriptors are written here, so the caller has the queue idle of this chain (a new generator, or new
  // display images). false: none (the last pass keeps its own image).
  bool SetOutputs(const DkImage *a, const DkImage *b, uint32_t width, uint32_t height, DkImageFormat format) {
    outputs_ = false;
    if (!a || !b || width != w_ || height != h_ || format != DkImageFormat_RGBA8_Unorm || generated_.size() != 1)
      return false;
    auto *table = static_cast<uint8_t *>(image_set_->cpu());
    const DkImage *images[kOutputs] = {a, b};
    for (uint32_t i = 0; i < kOutputs; ++i) {
      DkImageView view;
      dkImageViewDefaults(&view, images[i]);
      dkImageDescriptorInitialize(
          reinterpret_cast<DkImageDescriptor *>(table + (image_descriptors_ + i) * kDescriptorSize), &view, true, false);
    }
    outputs_ = true;
    return true;
  }
  bool DirectOutputs() const { return outputs_; }
  const DkImage &History(uint32_t i) const {
    const uint32_t index = i % graph::history_image_count;
    return external_[index] ? *external_[index] : history_[index]->image;
  }
  uint32_t Phase() const { return phase_; }
  const DkImage &Generated(uint32_t i) const { return generated_.at(i)->image; }
  uint32_t GeneratedCount() const { return uint32_t(generated_.size()); }
  uint32_t width() const { return w_; }
  uint32_t height() const { return h_; }
  uint32_t flow() const { return config_.flow_denominator; }
  bool performance() const { return config_.performance; }
  void Reset() { frames_since_reset_ = 0; }
  bool Ready() const { return frames_since_reset_ > schedule_.warmup_frames; }

  // The real frame is in Input(). A frame's chain is Begin, Dispatches for Phase(), End, then Advance (true once the
  // generated frames are valid); it was one call, RecordInput, before the LSFG GPU round, which marks the profile
  // between the parts and may run a phase twice (renut_lsfg_check).
  void Begin(DkCmdBuf cmd) {
    dkCmdBufBindImageDescriptorSet(cmd, image_set_->gpu(), image_descriptors_ + kOutputs);
    dkCmdBufBindSamplerDescriptorSet(cmd, sampler_set_->gpu(), backend::sampler_descriptor_count);
    dkCmdBufBarrier(cmd, DkBarrier_Full, DkInvalidateFlags_Image | DkInvalidateFlags_Descriptors);
    for (const uint32_t image : hazard_images_)
      hazards_[image] = 0;
    hazard_images_.clear();
  }
  // Every dispatch of the chain for 'phase'.
  void Dispatches(DkCmdBuf cmd, uint32_t phase, const Options &options) {
    const int direct = options.direct_slot >= 0 && options.direct_slot < int(kOutputs) && outputs_ ? options.direct_slot : -1;
    if (options.waves && phase < waves_.size() && waves_[phase].size() == cache_.graph.dispatches.size()) {
      for (const lsfg_order::Step &step : waves_[phase]) {
        if (step.wait)
          dkCmdBufBarrier(cmd, DkBarrier_Primitives, step.invalidate ? uint32_t(DkInvalidateFlags_Image) : 0u);
        backend::DispatchBinding binding;
        Bind(step.dispatch, phase, binding);
        Emit(cmd, binding, direct);
        if (options.pass_marks)
          ProfPassMark(cmd, cache_.graph.dispatches[step.dispatch].slot);
      }
      return;
    }
    for (uint32_t d = 0; d < cache_.graph.dispatches.size(); ++d) {
      Record(cmd, d, phase, direct);
      if (options.pass_marks)
        ProfPassMark(cmd, cache_.graph.dispatches[d].slot);
    }
  }
  void End(DkCmdBuf cmd) {
    dkCmdBufBarrier(cmd, DkBarrier_Full, DkInvalidateFlags_Image | DkInvalidateFlags_Descriptors);
  }
  bool Advance() {
    phase_ = (phase_ + 1) % schedule_.cycle;
    ++frames_since_reset_;
    return Ready();
  }

 private:
  DkDevice device_;
  uint32_t w_, h_;
  graph::Config config_;
  ::lsfg::cache::Loaded cache_;
  backend::Schedule schedule_;
  backend::Plan plan_;
  backend::DescriptorLayout layout_;
  std::unique_ptr<Block> code_, image_memory_, image_set_, sampler_set_, uniforms_;
  std::vector<DkShader> shaders_;
  std::vector<DkImage> images_;
  std::vector<const DkImage *> chain_;
  std::array<std::unique_ptr<OwnImage>, 2> history_;
  std::array<const DkImage *, 2> external_{nullptr, nullptr};  // SetHistory's (then history_ is empty)
  std::vector<std::unique_ptr<OwnImage>> generated_;
  std::vector<uint8_t> hazards_;
  std::vector<uint32_t> hazard_images_;
  uint32_t image_descriptors_ = 0, phase_ = 0, frames_since_reset_ = 0;
  uint32_t max_scratch_ = 0;  // the passes' largest scratch a warp (the queue has 64 KB)
  std::vector<std::vector<lsfg_order::Step>> waves_;  // by phase (renut_lsfg_waves); empty: the graph's order only
  bool outputs_ = false;  // SetOutputs' descriptors are written

  void Barrier(DkCmdBuf cmd, uint32_t invalidate) {
    dkCmdBufBarrier(cmd, DkBarrier_Primitives, invalidate);
    for (const uint32_t image : hazard_images_)
      hazards_[image] = 0;
    hazard_images_.clear();
  }
  void Mark(uint32_t image, uint8_t hazard) {
    if (hazards_[image] == 0)
      hazard_images_.push_back(image);
    hazards_[image] |= hazard;
  }
  void Bind(uint32_t dispatch, uint32_t phase, backend::DispatchBinding &binding) {
    if (const auto code = backend::bind(cache_, plan_, layout_, dispatch, phase, binding); !::lsfg::succeeded(code))
      Fail("dispatch " + std::to_string(dispatch) + " cannot be bound (" + Name(code) + ")");
  }
  // The graph's own order: a wait before a dispatch that touches what an earlier one of the stretch touched.
  void Record(DkCmdBuf cmd, uint32_t dispatch, uint32_t phase, int direct) {
    backend::DispatchBinding binding;
    Bind(dispatch, phase, binding);
    bool wait = false;
    uint32_t invalidate = 0;
    for (uint32_t i = 0; i < binding.texture_count; ++i)
      if (hazards_[binding.textures[i].image] & kHazardWritten) {
        wait = true;
        invalidate |= DkInvalidateFlags_Image;
      }
    for (uint32_t i = 0; i < binding.storage_count; ++i)
      if (hazards_[binding.storages[i].image] != 0)
        wait = true;
    if (wait)
      Barrier(cmd, invalidate);
    for (uint32_t i = 0; i < binding.texture_count; ++i)
      Mark(binding.textures[i].image, kHazardRead);
    for (uint32_t i = 0; i < binding.storage_count; ++i)
      Mark(binding.storages[i].image, kHazardWritten);
    Emit(cmd, binding, direct);
  }
  // One dispatch: its shader, textures, images and constants. direct 0 / 1: the generated frame's image is that output.
  void Emit(DkCmdBuf cmd, const backend::DispatchBinding &binding, int direct) {
    const DkShader *shader = &shaders_[binding.pass];
    dkCmdBufBindShaders(cmd, DkStageFlag_Compute, &shader, 1);
    std::array<DkResHandle, backend::max_texture_slots> textures{};
    uint32_t texture_slots = 0;
    for (uint32_t i = 0; i < binding.texture_count; ++i) {
      const auto &t = binding.textures[i];
      textures[t.slot] = dkMakeTextureHandle(t.descriptor, t.sampler);
      texture_slots = std::max(texture_slots, t.slot + 1);
    }
    if (texture_slots)
      dkCmdBufBindTextures(cmd, DkStage_Compute, 0, textures.data(), texture_slots);
    std::array<DkResHandle, backend::max_storage_slots> storages{};
    uint32_t storage_slots = 0;
    for (uint32_t i = 0; i < binding.storage_count; ++i) {
      const auto &st = binding.storages[i];
      // renut_lsfg_direct_out: the first (only) generated image is the slot's display image.
      const bool out = direct >= 0 && st.image == graph::history_image_count;
      storages[st.slot] = dkMakeImageHandle(out ? image_descriptors_ + uint32_t(direct) : st.descriptor);
      storage_slots = std::max(storage_slots, st.slot + 1);
    }
    if (storage_slots)
      dkCmdBufBindImages(cmd, DkStage_Compute, 0, storages.data(), storage_slots);
    if (binding.uniform_slot != backend::no_slot)
      dkCmdBufBindUniformBuffer(cmd, DkStage_Compute, binding.uniform_slot,
                                uniforms_->gpu() + binding.uniform_buffer * backend::uniform_buffer_stride,
                                backend::uniform_buffer_stride);
    dkCmdBufDispatchCompute(cmd, binding.groups_x, binding.groups_y, 1);
  }
};
void Blit(DkCmdBuf cmd, const DkImage &src, uint32_t sw, uint32_t sh, const DkImage &dst, uint32_t dw, uint32_t dh) {
  DkImageView sv, dv;
  dkImageViewDefaults(&sv, &src);
  dkImageViewDefaults(&dv, &dst);
  const DkImageRect sr{0, 0, 0, sw, sh, 1}, dr{0, 0, 0, dw, dh, 1};
  dkCmdBufBlitImage(cmd, &sv, &sr, &dv, &dr, (sw == dw && sh == dh) ? 0u : uint32_t(DkBlitFlag_FilterLinear), 0);
}
// Compare the pre-HUD snapshot with the final image. Preserve full-resolution UI
// pixels on the generated frame, leaving the original untouched for presentation.
class Overlay {
 Block code,descriptors;
 DkShader shader{};
public:
 OwnImage scene,output;
 Overlay(DkDevice d,uint32_t w,uint32_t h,OwnImage& original)
   :code(d,sizeof(gtav::video::shaders::overlay)+DK_SHADER_CODE_UNUSABLE_SIZE,
         DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached|DkMemBlockFlags_Code),
    descriptors(d,3*kDescriptorSize,DkMemBlockFlags_CpuUncached|DkMemBlockFlags_GpuCached),
    scene(d,w,h),output(d,w,h){
  auto* data=gtav::video::shaders::overlay;
  ::lsfg::dksh::FileHeader h11{};
  std::memcpy(&h11,data,sizeof(h11));
  if(uint64_t(h11.control_size)+h11.code_size>sizeof(gtav::video::shaders::overlay))Fail("HUD module size");
  std::memcpy(code.cpu(),data+h11.control_size,h11.code_size);
  DkShaderMaker maker;dkShaderMakerDefaults(&maker,code.block,0);
  maker.control=data;dkShaderInitialize(&shader,&maker);
  if(!dkShaderIsValid(&shader))Fail("HUD module");
  auto* table=static_cast<DkImageDescriptor*>(descriptors.cpu());
  int i=0;
  for(auto* image:{&scene.image,&original.image,&output.image}){
   DkImageView v;dkImageViewDefaults(&v,image);dkImageDescriptorInitialize(table+i++,&v,true,false);
  }
 }
 void mix(DkCmdBuf cmd){
  dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image|DkInvalidateFlags_Descriptors);
  const DkShader* sh=&shader;
  dkCmdBufBindShaders(cmd,DkStageFlag_Compute,&sh,1);
  dkCmdBufBindImageDescriptorSet(cmd,descriptors.gpu(),3);
  const DkResHandle ids[]={dkMakeImageHandle(0),dkMakeImageHandle(1),dkMakeImageHandle(2)};
  dkCmdBufBindImages(cmd,DkStage_Compute,0,ids,3);
  dkCmdBufDispatchCompute(cmd,(output.w+7)/8,(output.h+7)/8,1);
  dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image);
 }
};
#include "fg/output_frame.inl"
#include "fg/submit_ring.inl"
class Presenter {
 std::unique_ptr<Overlay> hud;
 bool separate=false;
 gtav::video::PresentationWindow outputRate;
 std::unique_ptr<FrameGen> fg;
 std::unique_ptr<OwnImage> original;
 SubmitRing ring;
 DkQueue owner=nullptr;
 DkSwapchain surface=nullptr;
 uint32_t mode=0;
 uint64_t last=0;
 void resetHistory(){
  if(fg && last){fg->Reset();ring.historyReset();}
  last=0;
 }
 void release(){
  ring.close();
  hud.reset();fg.reset();original.reset();
  separate=false;owner=nullptr;surface=nullptr;mode=0;
  gtav::video::activeFG=0;last=0;outputRate.reset();
 }
public:
 void beforeResize(){release();}
 void missedFrame(plume::Deko3DSwapChain* swap){
  resetHistory();outputRate.reset();
  if(gtav::video::activeFG.exchange(0))swap->setVsyncEnabled(swap->vsync);
 }
 ~Presenter(){release();}
 void didPresent(){
  if(gtav::video::activeFG.load())outputRate.present(armGetSystemTick(),armGetSystemTickFreq());
 }
 bool present(plume::Deko3DSwapChain* swap,uint32_t index,bool world,const DkImage* clean,plume::Deko3DCommandFence* sceneFence,unsigned fpsRows=0){
  using namespace gtav::video;
  const unsigned want=unsigned(REXCVAR_GET(gtav_lsfg_mode));
  // A partial refresh presents a single image. Keep its timestamp in the
  // same measurement window, without feeding that image to interpolation.
  if(!world&&want&&activeFG.load()==want&&available(want)&&!paused.load()&&
     last&&armGetSystemTick()-last<=armGetSystemTickFreq()/4){
    if(fg){fg->Reset();ring.historyReset();}
    return false;
  }
  if(!want||!available(want)||!world||paused.load()){
   missedFrame(swap);
   if(fg&&(!want||!available(want)))release();
   return false;
  }
  uint32_t w=swap->width,h=swap->height;
  if(!w||!h||index>=swap->textures.size()||!swap->swapchain){
   missedFrame(swap);
   return false;
  }
  bool returned=false, secondOwned=false;
  uint32_t next=0;
  try{
   if(!fg||mode!=want||w!=original->w||h!=original->h||owner!=swap->device->queue||surface!=swap->swapchain){
    release();
    auto dev=swap->device->dk;
    owner=swap->device->queue;surface=swap->swapchain;
    REXLOG_INFO("[lsfg] initialize mode={} target={}x{}",want,w,h);
    auto gh=std::min(720u,h);
    auto gw=(w*gh/h)&~1u;
    fg=std::make_unique<FrameGen>(dev,gw,gh,4,want==1,1);
    original=std::make_unique<OwnImage>(dev,w,h);
    ring.open(dev,owner);
    try{hud=std::make_unique<Overlay>(dev,w,h,*original);}
    catch(const std::exception& e){REXLOG_WARN("[lsfg] full-frame fallback: {}",e.what());}
    mode=want;
   }
   if(!activeFG.load())dkSwapchainSetSwapInterval(swap->swapchain,1);
   if(separate!=bool(hud&&clean)){separate=bool(hud&&clean);resetHistory();}
   const auto now=armGetSystemTick();
   if(last&&now-last>armGetSystemTickFreq()/4)resetHistory();
   last=now;
   const DkImage& real=swap->textures[index]->image;
   auto cmd=ring.begin(false);
   if(separate)Blit(cmd,*clean,w,h,hud->scene.image,w,h);
   Blit(cmd,separate?*clean:real,w,h,fg->Input(),fg->width(),fg->height());
   ring.mark();
   fg->Begin(cmd);fg->Dispatches(cmd,fg->Phase(),{});fg->End(cmd);
   ring.mark();
   const bool ready=fg->Advance();
   if(ready){
    Blit(cmd,real,w,h,original->image,w,h);
    dkCmdBufBarrier(cmd,DkBarrier_Full,DkInvalidateFlags_Image);
    if(separate){
     Blit(cmd,fg->Generated(0),fg->width(),fg->height(),hud->output.image,w,h);
     hud->mix(cmd);OutputFrame(cmd,hud->output.image,w,h,real,w,h,original->image,fpsRows);
    }else OutputFrame(cmd,fg->Generated(0),fg->width(),fg->height(),real,w,h,original->image,fpsRows);
   }
   ring.submit(sceneFence);activeFG=want;
   if(!ready)return false;

   auto show=[&](uint32_t i,bool pair){
    const auto start=armGetSystemTick();
    const bool ok=swap->present(i,nullptr,0);
    ring.present(armGetSystemTick()-start,ok&&pair);
    if(!ok)Fail("swapchain present failed");
    didPresent();
   };
   // Never reserve a second display image before returning the first one.
   show(index,false);
   returned=true;
   ring.prepareCopy();
   const auto start=armGetSystemTick();
   const bool ok=swap->acquireTexture(nullptr,&next)&&next<swap->textures.size();
   ring.acquire(armGetSystemTick()-start,ok);
   if(!ok){
    missedFrame(swap);
    return true;
   }
   secondOwned=true;
   cmd=ring.begin(true);
   Blit(cmd,original->image,w,h,swap->textures[next]->image,w,h);
   ring.submit();
   secondOwned=false;
   show(next,true);
   return true;
  }catch(const std::exception& e){
   REXLOG_WARN("[lsfg] disabled: {}",e.what());cacheMask.fetch_and(~(1u<<want));
   // Deko3D has no cancel-acquire. Release that image on a failed list
   // without counting the failed copy towards generated FPS.
   if(secondOwned && !dkQueueIsInErrorState(owner))swap->present(next,nullptr,0);
   release();swap->setVsyncEnabled(swap->vsync);return returned;
  }
 }
};
}
