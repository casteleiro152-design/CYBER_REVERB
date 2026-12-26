#pragma once

namespace ParamID
{
    inline constexpr const char* highPass  = "hp";
    inline constexpr const char* lowPass   = "lp";
    inline constexpr const char* gate      = "gate";
    inline constexpr const char* threshold = "thresh";
    inline constexpr const char* hold      = "hold";
    inline constexpr const char* release   = "release";
    inline constexpr const char* preDelay  = "predelay";
    inline constexpr const char* size      = "size";
    inline constexpr const char* decay     = "decay";
    inline constexpr const char* damp      = "damp";
    inline constexpr const char* mix       = "mix";

    inline constexpr const char* all[] { highPass, lowPass, gate, threshold, hold, release,
                                         preDelay, size, decay, damp, mix };
}
