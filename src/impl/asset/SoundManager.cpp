// SoundManager.cpp, 24/12/2026
#include <format>

#include "asset/SoundManager.hpp"
#include "Memory.hpp"

static SoundManager* instance = nullptr;

SoundManager& SoundManager::get()
{
    assert(instance);
    return *instance;
}

void SoundManager::initialize(bool inHeadless)
{
    headless = inHeadless;
    instance = this;

    if (!headless)
    {
        ma_engine_config config = {};
        config.allocationCallbacks.onMalloc = [](size_t size, void*)
            {
                return Memory::Alloc(size, MEMCAT(Sound));
            };
        config.allocationCallbacks.onRealloc = [](void* pointer, size_t size, void*)
            {
                return Memory::ReAlloc(pointer, size, MEMCAT(Sound));
            };
        config.allocationCallbacks.onFree = [](void* pointer, void*)
            {
                Memory::Free(pointer);
            };

        if (ma_result initResult = ma_engine_init(&config, &engine); initResult != MA_SUCCESS)
            throw std::runtime_error(std::format("Failed to initialize sound engine: {}", ma_result_description(initResult)));
    }
}

void SoundManager::shutdown()
{
    if (!headless)
    {
        ma_engine_uninit(&engine);
        engine = {};
    }

    instance = nullptr;
}

void SoundManager::updateListener(const glm::mat4& ear)
{
    if (!headless)
    {
        ma_engine_listener_set_position(&engine, 0, ear[3][0], ear[3][1], ear[3][2]);
        ma_engine_listener_set_direction(&engine, 0, ear[2][0], ear[2][1], ear[2][2]);
    }
}
