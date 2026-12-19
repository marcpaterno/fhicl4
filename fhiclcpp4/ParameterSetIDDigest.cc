// ======================================================================
//
// ParameterSetID
//
// ======================================================================

#include "fhiclcpp4/ParameterSet.h"
#include "fhiclcpp4/ParameterSetID.h"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <string_view>

using namespace fhicl4;

// ======================================================================

namespace {
  // FIPS 180-4 SHA-1, retained only for compatibility with existing IDs.
  std::array<unsigned char, 20>
  sha1(std::string_view input)
  {
    std::array<std::uint32_t, 5> state{
      0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u, 0xc3d2e1f0u};
    constexpr std::size_t block_size = 64;
    auto const compress = [&state](unsigned char const* block) {
      std::array<std::uint32_t, 80> words;
      for (std::size_t i = 0; i != 16; ++i) {
        auto const* p = block + 4 * i;
        words[i] = (std::uint32_t{p[0]} << 24) | (std::uint32_t{p[1]} << 16) |
                   (std::uint32_t{p[2]} << 8) | std::uint32_t{p[3]};
      }
      for (std::size_t i = 16; i != words.size(); ++i) {
        words[i] = std::rotl(
          words[i - 3] ^ words[i - 8] ^ words[i - 14] ^ words[i - 16], 1);
      }

      auto [a, b, c, d, e] = state;
      for (std::size_t i = 0; i != words.size(); ++i) {
        std::uint32_t f, k;
        if (i < 20) {
          f = (b & c) | (~b & d);
          k = 0x5a827999u;
        } else if (i < 40) {
          f = b ^ c ^ d;
          k = 0x6ed9eba1u;
        } else if (i < 60) {
          f = (b & c) | (b & d) | (c & d);
          k = 0x8f1bbcdcu;
        } else {
          f = b ^ c ^ d;
          k = 0xca62c1d6u;
        }
        auto const next = std::rotl(a, 5) + f + e + k + words[i];
        e = d;
        d = c;
        c = std::rotl(b, 30);
        b = a;
        a = next;
      }
      state[0] += a;
      state[1] += b;
      state[2] += c;
      state[3] += d;
      state[4] += e;
    };

    auto const bit_count = std::uint64_t{input.size()} * 8;
    while (input.size() >= block_size) {
      compress(reinterpret_cast<unsigned char const*>(input.data()));
      input.remove_prefix(block_size);
    }

    // Pad with a single bit and zeros, then append the big-endian bit length.
    std::array<unsigned char, 2 * block_size> tail{};
    std::copy(input.begin(), input.end(), tail.begin());
    tail[input.size()] = 0x80u;
    auto const padded_size = input.size() < 56 ? block_size : tail.size();
    for (std::size_t i = 0; i != 8; ++i) {
      tail[padded_size - 1 - i] =
        static_cast<unsigned char>(bit_count >> (8 * i));
    }
    compress(tail.data());
    if (padded_size == tail.size()) {
      compress(tail.data() + block_size);
    }

    std::array<unsigned char, 20> digest;
    for (std::size_t i = 0; i != digest.size(); ++i) {
      digest[i] =
        static_cast<unsigned char>(state[i / 4] >> (24 - 8 * (i % 4)));
    }
    return digest;
  }
}

// ----------------------------------------------------------------------

void
ParameterSetID::reset(ParameterSet const& ps)
{
  auto const canonical = ps.to_string();
  // The old provider was given a C string, not the full byte range.
  std::string_view input{canonical.c_str()};
#ifdef __APPLE__
  // CommonCrypto's one-shot update length was a 32-bit CC_LONG.
  input = input.substr(0, static_cast<std::uint32_t>(input.size()));
#endif
  id_ = sha1(input);
  valid_ = true;
}
