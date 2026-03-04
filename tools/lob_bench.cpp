#include <array>
#include <cstddef>

#include <benchmark/benchmark.h>

#include "itch/decoder.hpp"
#include "itch/lob_engine.hpp"

using namespace itch;

static std::array<std::byte, 36> make_add_order_buf(char side,
                                                    std::uint64_t order_ref,
                                                    std::uint32_t shares,
                                                    std::uint32_t price_ticks) {
    std::array<std::byte, 36> buf{};
    buf[0] = std::byte{'A'};
    buf[1] = std::byte{0x00};
    buf[2] = std::byte{0x01};
    buf[3] = std::byte{0x00};
    buf[4] = std::byte{0x01};
    buf[5] = std::byte{0x00};
    buf[6] = std::byte{0x00};
    buf[7] = std::byte{0x00};
    buf[8] = std::byte{0x00};
    buf[9] = std::byte{0x00};
    buf[10] = std::byte{0x01};
    buf[11] = std::byte{0x00};
    buf[12] = std::byte{0x00};
    buf[13] = std::byte{0x00};
    buf[14] = std::byte{0x00};
    buf[15] = std::byte{0x00};
    buf[16] = std::byte{0x00};
    buf[17] = std::byte{static_cast<unsigned char>((order_ref >> 8) & 0xFF)};
    buf[18] = std::byte{static_cast<unsigned char>(order_ref & 0xFF)};
    buf[19] = std::byte{static_cast<unsigned char>(side)};
    buf[20] = std::byte{static_cast<unsigned char>((shares >> 24) & 0xFF)};
    buf[21] = std::byte{static_cast<unsigned char>((shares >> 16) & 0xFF)};
    buf[22] = std::byte{static_cast<unsigned char>((shares >> 8) & 0xFF)};
    buf[23] = std::byte{static_cast<unsigned char>(shares & 0xFF)};
    const char symbol[8] = {'T', 'E', 'S', 'T', ' ', ' ', ' ', ' '};
    for (int i = 0; i < 8; ++i) {
        buf[24 + i] = std::byte{static_cast<unsigned char>(symbol[i])};
    }
    buf[32] = std::byte{static_cast<unsigned char>((price_ticks >> 24) & 0xFF)};
    buf[33] = std::byte{static_cast<unsigned char>((price_ticks >> 16) & 0xFF)};
    buf[34] = std::byte{static_cast<unsigned char>((price_ticks >> 8) & 0xFF)};
    buf[35] = std::byte{static_cast<unsigned char>(price_ticks & 0xFF)};
    return buf;
}

// Benchmark: pure decode of Add Order message.
static void BM_DecodeAddOrder(benchmark::State& state) {
    auto buf = make_add_order_buf('B', 42, 100, 10000);
    for (auto _ : state) {
        auto msg = decode_add_order(buf);
        benchmark::DoNotOptimize(msg);
    }
}
BENCHMARK(BM_DecodeAddOrder)->Iterations(10'000'000);

// Benchmark: full LOBEngine processing of Add Order messages.
static void BM_LOBEngineAddOrder(benchmark::State& state) {
    // Use smaller order map capacity in the benchmark so the engine fits on the stack.
    using BenchEngine = LOBEngine<(1u << 15)>;
    BenchEngine engine;

    auto buf = make_add_order_buf('B', 1, 100, 10000);
    for (auto _ : state) {
        engine.process_message(buf);
        benchmark::ClobberMemory();
    }
}
BENCHMARK(BM_LOBEngineAddOrder)->Iterations(5'000'000);

BENCHMARK_MAIN();

