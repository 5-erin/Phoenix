// FaceCullingMode.hpp, 06/11/2026
#pragma once

#include <cstdint>

struct FaceCullingMode_
{
    enum FCM : uint8_t
    {
        start,

        None = start,
        BackFace,
        FrontFace,

        count
    };
};

using FaceCullingMode = FaceCullingMode_::FCM;
