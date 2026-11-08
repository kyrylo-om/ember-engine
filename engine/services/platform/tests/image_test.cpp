#include <catch_amalgamated.hpp>

import ember.common;
import ember.platform;
import std;

using ember::Color;
using ember::platform::decode_image;
using ember::platform::PlatformError;

namespace
{

// BMP file of 2x1 pixels with 24 bits per pixel: a red pixel, then a blue one. BMP stores
// channels as blue, green, red.
constexpr std::array<unsigned char, 62> two_pixel_bmp{
    'B', 'M', 62,  0,   0, 0, 0, 0, 0, 0, 54, 0, 0, 0,                                // file header
    40,  0,   0,   0,   2, 0, 0, 0, 1, 0, 0,  0, 1, 0, 24, 0,                         // info header
    0,   0,   0,   0,   8, 0, 0, 0, 0, 0, 0,  0, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, //
    0,   0,   255, 255, 0, 0, 0, 0, // pixels and padding of the row
};

} // namespace

TEST_CASE("a bmp file is decoded into rgba pixels")
{
    const auto image = decode_image(std::as_bytes(std::span{two_pixel_bmp}), ".bmp");

    REQUIRE(image.has_value());
    CHECK(image->width == 2);
    CHECK(image->height == 1);
    CHECK(image->pixels == std::vector<Color>{Color::red, Color::blue});
}

TEST_CASE("corrupt data is reported as invalid")
{
    constexpr std::array<std::byte, 4> garbage{};

    const auto image = decode_image(garbage, ".png");

    REQUIRE_FALSE(image.has_value());
    CHECK(image.error() == PlatformError::InvalidData);
}

TEST_CASE("an unsupported format is reported as invalid")
{
    const auto image = decode_image(std::as_bytes(std::span{two_pixel_bmp}), ".unknown");

    REQUIRE_FALSE(image.has_value());
    CHECK(image.error() == PlatformError::InvalidData);
}
