#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string_view>
#include <vector>

#include <zlib.h>

#include "itch/lob_engine.hpp"

using itch::LOBEngine;

namespace {

bool read_exact(gzFile f, void* out, std::size_t n) {
    auto* p = static_cast<unsigned char*>(out);
    std::size_t got = 0;
    while (got < n) {
        int r = gzread(f, p + got, static_cast<unsigned int>(n - got));
        if (r <= 0) {
            return false;
        }
        got += static_cast<std::size_t>(r);
    }
    return true;
}

std::uint16_t read_be_u16(const unsigned char b[2]) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(b[0]) << 8) |
                                      static_cast<std::uint16_t>(b[1]));
}

struct Args {
    const char* path = nullptr;
    std::uint64_t max_messages = 0;   // 0 = unlimited
    std::uint64_t print_every = 5'000'000;
};

bool parse_args(int argc, char** argv, Args& a) {
    if (argc < 2) {
        return false;
    }
    a.path = argv[1];
    for (int i = 2; i < argc; ++i) {
        std::string_view s(argv[i]);
        auto read_u64 = [&](std::string_view v, std::uint64_t& out) -> bool {
            if (v.empty()) return false;
            char* end = nullptr;
            unsigned long long x = std::strtoull(std::string(v).c_str(), &end, 10);
            if (!end || *end != '\0') return false;
            out = static_cast<std::uint64_t>(x);
            return true;
        };
        if (s.rfind("--max=", 0) == 0) {
            if (!read_u64(s.substr(6), a.max_messages)) return false;
        } else if (s.rfind("--print-every=", 0) == 0) {
            if (!read_u64(s.substr(14), a.print_every)) return false;
        } else {
            return false;
        }
    }
    return true;
}

void usage(const char* argv0) {
    std::fprintf(stderr,
                 "Usage: %s <path.gz> [--max=N] [--print-every=N]\n"
                 "\n"
                 "Input format: gzip-compressed stream of ITCH messages framed as:\n"
                 "  [2-byte big-endian length][message bytes...]\n"
                 "\n"
                 "Options:\n"
                 "  --max=N          Stop after N messages (0 = unlimited)\n"
                 "  --print-every=N  Print progress every N messages\n",
                 argv0);
}

}  // namespace

int main(int argc, char** argv) {
    Args args{};
    if (!parse_args(argc, argv, args)) {
        usage(argv[0]);
        return 2;
    }

    gzFile f = gzopen(args.path, "rb");
    if (!f) {
        std::perror("gzopen");
        return 1;
    }

    // Production-sized order map: allocate engine on the heap (not stack).
    using Engine = LOBEngine<(1u << 20)>;
    auto engine = std::make_unique<Engine>();

    std::vector<std::byte> msg;
    msg.reserve(512);

    std::uint64_t count = 0;
    unsigned char lenbuf[2];

    while (true) {
        if (!read_exact(f, lenbuf, 2)) {
            break;
        }
        const std::uint16_t len = read_be_u16(lenbuf);
        if (len == 0) {
            continue;
        }

        msg.resize(len);
        if (!read_exact(f, msg.data(), len)) {
            break;
        }

        engine->process_message(std::span<const std::byte>(msg.data(), msg.size()));
        ++count;

        if (args.print_every > 0 && (count % args.print_every) == 0) {
            const auto& lob = engine->lob();
            std::fprintf(stderr,
                         "processed=%llu best_bid=%lld best_ask=%lld\n",
                         static_cast<unsigned long long>(count),
                         static_cast<long long>(lob.best_bid_price),
                         static_cast<long long>(lob.best_ask_price));
        }

        if (args.max_messages > 0 && count >= args.max_messages) {
            break;
        }
    }

    gzclose(f);

    const auto& lob = engine->lob();
    std::printf("done: processed=%llu best_bid=%lld best_ask=%lld\n",
                static_cast<unsigned long long>(count),
                static_cast<long long>(lob.best_bid_price),
                static_cast<long long>(lob.best_ask_price));

    return 0;
}

