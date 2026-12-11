// SPDX-FileCopyrightText: 2026 Contributors to the Media eXchange Layer project.
//
// SPDX-License-Identifier: Apache-2.0

#include <cstdint>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include "TransferSizing.hpp"

using namespace mxl::lib::fabrics::ofi;

namespace
{
    // 2 channels: one header and up to 4 fragments per transfer.
    constexpr auto Audio = DataLayout::Continuous{.sampleSize = 4, .channelCount = 2, .bufferLength = 48};
}

TEST_CASE("ofi: maxIovsPerTransfer counts the header and two fragments per channel", "[ofi][TransferSizing]")
{
    REQUIRE(maxIovsPerTransfer(Audio) == 5);
}

TEST_CASE("ofi: needsStaging only when writes are unordered and a transfer does not fit", "[ofi][TransferSizing]")
{
    REQUIRE(needsStaging(Audio, 4, WriteOrdering::Unordered));
    REQUIRE_FALSE(needsStaging(Audio, 5, WriteOrdering::Unordered));
    REQUIRE_FALSE(needsStaging(Audio, 4, WriteOrdering::Ordered));
}

TEST_CASE("ofi: maxWritesPerTransfer for audio", "[ofi][TransferSizing]")
{
    auto const layout = DataLayout::fromContinuous(Audio.sampleSize, Audio.channelCount, Audio.bufferLength);

    REQUIRE(maxWritesPerTransfer(layout, 5, WriteOrdering::Ordered) == 1);
    REQUIRE(maxWritesPerTransfer(layout, 4, WriteOrdering::Ordered) == 2);
    REQUIRE(maxWritesPerTransfer(layout, 1, WriteOrdering::Ordered) == 5);
    REQUIRE(maxWritesPerTransfer(layout, 4, WriteOrdering::Unordered) == 1);
    REQUIRE(maxWritesPerTransfer(layout, 5, WriteOrdering::Unordered) == 1);
}

TEST_CASE("ofi: maxWritesPerTransfer for video is one write per active plane", "[ofi][TransferSizing]")
{
    auto const onePlane = DataLayout::fromDiscrete(std::array<std::uint32_t, MXL_MAX_PLANES_PER_GRAIN>{5120}, 1080);
    auto const twoPlanes = DataLayout::fromDiscrete(std::array<std::uint32_t, MXL_MAX_PLANES_PER_GRAIN>{5120, 1920}, 1080);

    REQUIRE(maxWritesPerTransfer(onePlane, 1, WriteOrdering::Ordered) == 1);
    REQUIRE(maxWritesPerTransfer(twoPlanes, 1, WriteOrdering::Ordered) == 2);
    REQUIRE(maxWritesPerTransfer(twoPlanes, 4, WriteOrdering::Unordered) == 2);
}
