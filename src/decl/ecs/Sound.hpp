// Sound.hpp, 24/12/2026
#include "Ecs.hpp"

struct SoundComponent
{
    struct ma_sound* track = nullptr;
    std::string asset;
    float position = 0.f;
    float volume = 0.f;
    float pitch = 1.f;
    bool playing = false;
    bool loops = false;

    void load();
};

struct SoundComponentRecord : ComponentRecord<SoundComponent>
{
    SoundComponentRecord();

    const Reflection::FieldMap& getFields() const override;
    Reflection::FieldMap fields;
};
