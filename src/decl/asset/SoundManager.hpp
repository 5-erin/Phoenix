// SoundManager.hpp, 24/12/2026
#include <glm/mat4x4.hpp>
#include <miniaudio.h>

struct SoundManager
{
    static SoundManager& get();

    void initialize(bool inHeadless);
    void shutdown();

    void updateListener(const glm::mat4& ear);

    ma_engine engine = {};
    bool paused = false;
    bool headless = false;
};
