namespace {
std::atomic<float> lod_curve_scale{0};
std::atomic<float> lod_curve_radius{lodfix::protected_distance};
struct LodSample {
    uint32_t object, offset;
    float native, adjusted;
};
struct LodStats {
    uint64_t calls{}, changed{};
    LodSample last{};
};
LodStats lod_stats[3]{};
std::mutex lod_stats_mutex;
}
// Batch counters on each guest worker to avoid locking each comparison.
float LodThreshold(unsigned site, uint32_t object, uint32_t offset, float factor,
                   float units, float margin, float native) {
    const float scale = lod_curve_scale.load(std::memory_order_relaxed);
    if (!(scale > 0 && scale < 1)) return native;
    const float adjusted = lodfix::threshold(factor, units, margin, native, offset, scale,
                                             lod_curve_radius.load(std::memory_order_relaxed));
    thread_local LodStats batch[3]{};
    auto& local = batch[site];
    if (adjusted != native && std::isfinite(native)) {
        ++local.changed;
        local.last = {object, offset, native, adjusted};
    }
    if (++local.calls == 256) {
        std::lock_guard<std::mutex> lock(lod_stats_mutex);
        auto& total = lod_stats[site];
        total.calls += local.calls;
        total.changed += local.changed;
        if (local.changed) total.last = local.last;
        local = {};
    }
    return adjusted;
}

namespace {
struct LodState {
    uint32_t before, after;
    float request, effective, copy, table[7];
};
LodState recent_lod_states[8]{};
uint64_t lod_updates{};
}
void LodRecordState(const uint8_t* state, uint32_t before_flags) {
    auto read = [&](unsigned offset) {
        uint32_t word;
        std::memcpy(&word,state + offset,sizeof(word));
        return __builtin_bswap32(word);
    };
    std::lock_guard<std::mutex> lock(lod_stats_mutex);
    auto& snapshot = recent_lod_states[lod_updates++ % 8];
    snapshot = {before_flags, read(84),std::bit_cast<float>(read(12)),
                std::bit_cast<float>(read(48)),std::bit_cast<float>(read(52)),{}};
    for(unsigned i=0;i<7;++i) snapshot.table[i]=std::bit_cast<float>(read(56+4*i));
}

namespace {
struct LodTransitionSample {
    unsigned site;
    uint32_t object, offset;
    float native, adjusted, metric;
};
LodTransitionSample transitions[12]{};
uint64_t transition_samples{};
}
void LodTransition(unsigned site, uint32_t object, uint32_t offset,
                   float native, float adjusted, float metric) {
    thread_local unsigned count[3]{};
    if ((count[site]++ % 32) != 0) return;
    std::lock_guard<std::mutex> lock(lod_stats_mutex);
    transitions[transition_samples++ % 12] = {site,object,offset,native,adjusted,metric};
}
void LodCapture(uint64_t frame) {
    std::lock_guard<std::mutex> lock(lod_stats_mutex);
    for(uint64_t n=transition_samples>12?transition_samples-12:0;n<transition_samples;++n) {
        const auto& v=transitions[n%12];
        REXLOG_INFO("[diag:GRAPHICS] event=LOD_TRANSITION capture_frame={} sample={} site={} object={:08X} table_offset={} native_limit={} adjusted_limit={} metric={} metric_squared={}",frame,n,v.site,v.object,v.offset,v.native,v.adjusted,v.metric,v.site!=2);
    }
    for(uint64_t n=lod_updates>8?lod_updates-8:0;n<lod_updates;++n) {
        const auto& v=recent_lod_states[n%8];
        REXLOG_INFO("[diag:GRAPHICS] event=LOD_FRAME capture_frame={} update={} flags={:08X}/{:08X} request={} effective={} copy={} table={}/{}/{}/{}/{}/{}/{}", frame,n,v.before,v.after,v.request,v.effective,v.copy,v.table[0],v.table[1],v.table[2],v.table[3],v.table[4],v.table[5],v.table[6]);
    }
    for (unsigned site = 0; site < 3; ++site) {
        const auto& stat = lod_stats[site];
        REXLOG_INFO("[diag:GRAPHICS] event=LOD_SUMMARY frame={} site={} scale={} protected={} calls_total={} changed_total={} object={:08X} table_offset={} native={} adjusted={}",
                    frame, site, lod_curve_scale.load(), lod_curve_radius.load(std::memory_order_relaxed), stat.calls,
                    stat.changed, stat.last.object, stat.last.offset, stat.last.native, stat.last.adjusted);
    }
}