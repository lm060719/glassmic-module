#pragma once
#include <atomic>
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace gm {
constexpr uint32_t MAGIC = 0x474D3031, VERSION = 1;
constexpr uint32_t RATE = 48000, CAPACITY = 48000, BLOCK = 480, CUSHION = 960;
enum class Mode : uint32_t { Real, File, Silence };
static_assert(std::atomic<uint64_t>::is_always_lock_free);
static_assert(std::atomic<uint32_t>::is_always_lock_free);
struct alignas(64) SharedAudio {
    uint32_t magic = MAGIC, version = VERSION;
    std::atomic<uint32_t> mode{0}, generation{1};
    std::atomic<uint64_t> heartbeatNs{0}, writeFrame{0}, floorFrame{0};
    std::atomic<uint32_t> samples[CAPACITY]{};
    // v1 reserved tail: keep existing samples, size and all old offsets intact.
    std::atomic<uint32_t> mixEnabled{0}, micLevel{100};
};
struct alignas(64) ClientStats {
    std::atomic<uint64_t> captureNs{0}, reads{0}, frames{0}, missing{0}, skipped{0};
    std::atomic<uint32_t> hookMask{0}, allowed{1};
    // Use v1's reserved tail padding so existing readers keep their ABI.
    std::atomic<uint32_t> installStage{0}, hookError{0}, metadataReady{0}, capabilities{0};
};
static_assert(sizeof(ClientStats)==64);
static_assert(offsetof(SharedAudio, samples)==40);
static_assert(offsetof(SharedAudio, mixEnabled)==192040);
static_assert(sizeof(SharedAudio)==192064);
static_assert(offsetof(ClientStats, capabilities)==60);
constexpr uint32_t CAP_MIX = 1;
inline uint64_t nowNs() {
    return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline float sampleLoad(const SharedAudio* s,uint64_t i) {
    uint32_t u=s->samples[i%CAPACITY].load(std::memory_order_relaxed); float f; memcpy(&f,&u,4); return f;
}
inline void sampleStore(SharedAudio* s,uint64_t i,float f) {
    uint32_t u; memcpy(&u,&f,4); s->samples[i%CAPACITY].store(u,std::memory_order_relaxed);
}
}
