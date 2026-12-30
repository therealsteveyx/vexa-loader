#pragma once

#include <vector>

namespace vexa::images
{
struct accent_layers
{
    std::vector<unsigned char> accent;
    std::vector<unsigned char> label;
};

accent_layers split_accent(unsigned char* pixels, int width, int height);
}
