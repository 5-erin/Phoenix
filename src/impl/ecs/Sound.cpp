// Sound.cpp, 24/12/2026
#include <miniaudio.h>

#include "ecs/Sound.hpp"
#include "asset/SoundManager.hpp"
#include "FileRW.hpp"
#include "Log.hpp"

SoundComponentRecord::SoundComponentRecord()
{
    fields = {
        { "asset", Reflection::FieldDescriptor{
            .Name = "asset",
            .Read = ECS_FIELD_READ(SoundComponentRecord, asset),
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                SoundComponentRecord* scr = (SoundComponentRecord*)cr;
                SoundComponent& sound = scr->data[index];

                sound.asset = value.AsString();
                sound.load();
            },
            .Type = Reflection::ValueType::String,
        } },
        { "length", Reflection::FieldDescriptor{
            .Name = "length",
            .Read = [](const ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                SoundComponentRecord* scr = (SoundComponentRecord*)cr;
                SoundComponent& sound = scr->data[index];

                if (sound.track)
                {
                    float length = 0.f;

                    if (ma_result result = ma_sound_get_length_in_seconds(sound.track, &length); result != MA_SUCCESS)
                        Log.ErrorF("Failed to get length of sound '{}': {}", sound.asset, ma_result_description(result));

                    return length;
                }
                else
                {
                    return 0.f;
                }
            },
            .Type = Reflection::ValueType::Double,
        } },
        { "position", Reflection::FieldDescriptor{
            .Name = "position",
            .Read = [](const ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                const SoundComponentRecord* scr = (const SoundComponentRecord*)cr;
                const SoundComponent& sound = scr->data[index];

                if (sound.track)
                {
                    float position = 0.f;

                    if (ma_result result = ma_sound_get_cursor_in_seconds(sound.track, &position); result != MA_SUCCESS)
                        Log.ErrorF("Failed to get playback position of sound '{}': {}", sound.asset, ma_result_description(result));

                    return position;
                }
                else
                {
                    return sound.position;
                }
            },
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                SoundComponentRecord* scr = (SoundComponentRecord*)cr;
                SoundComponent& sound = scr->data[index];

                sound.position = (float)value.AsDouble();

                if (sound.track)
                {
                    if (ma_result result = ma_sound_seek_to_second(sound.track, sound.position); result != MA_SUCCESS)
                    {
                        Log.ErrorF(
                            "Failed to seek to position {}s for sound '{}': {}",
                            sound.position, sound.asset, ma_result_description(result)
                        );
                    }
                }
            },
            .Type = Reflection::ValueType::Double,
        } },
        { "volume", Reflection::FieldDescriptor{
            .Name = "volume",
            .Read = [](const ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                const SoundComponentRecord* scr = (const SoundComponentRecord*)cr;
                const SoundComponent& sound = scr->data[index];

                if (sound.track)
                    return ma_sound_get_volume(sound.track);
                else
                    return sound.pitch;
            },
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                SoundComponentRecord* scr = (SoundComponentRecord*)cr;
                SoundComponent& sound = scr->data[index];

                sound.volume = (float)value.AsDouble();

                if (sound.track)
                    ma_sound_set_volume(sound.track, sound.volume);
            },
            .Type = Reflection::ValueType::Double,
        } },
        { "pitch", Reflection::FieldDescriptor{
            .Name = "pitch",
            .Read = [](const ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                const SoundComponentRecord* scr = (const SoundComponentRecord*)cr;
                const SoundComponent& sound = scr->data[index];

                if (sound.track)
                    return ma_sound_get_pitch(sound.track);
                else
                    return sound.pitch;
            },
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                SoundComponentRecord* scr = (SoundComponentRecord*)cr;
                SoundComponent& sound = scr->data[index];

                sound.pitch = (float)value.AsDouble();

                if (sound.track)
                    ma_sound_set_pitch(sound.track, sound.pitch);
            },
            .Type = Reflection::ValueType::Double,
        } },
        { "playing", Reflection::FieldDescriptor{
            .Name = "playing",
            .Read = [](const ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                const SoundComponentRecord* scr = (const SoundComponentRecord*)cr;
                const SoundComponent& sound = scr->data[index];

                if (sound.track)
                    return ma_sound_is_playing(sound.track) == MA_TRUE;
                else
                    return sound.playing;
            },
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                SoundComponentRecord* scr = (SoundComponentRecord*)cr;
                SoundComponent& sound = scr->data[index];
                SoundManager& soundManager = SoundManager::get();

                sound.playing = value.AsBoolean();

                if (sound.track && !soundManager.paused)
                {
                    if (sound.playing)
                        ma_sound_start(sound.track);
                    else
                        ma_sound_stop(sound.track);
                }
            },
            .Type = Reflection::ValueType::Boolean,
        } },
        { "loops", Reflection::FieldDescriptor{
            .Name = "loops",
            .Read = [](const ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                const SoundComponentRecord* scr = (const SoundComponentRecord*)cr;
                const SoundComponent& sound = scr->data[index];

                if (sound.track)
                    return ma_sound_is_looping(sound.track) == MA_TRUE;
                else
                    return sound.loops;
            },
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                SoundComponentRecord* scr = (SoundComponentRecord*)cr;
                SoundComponent& sound = scr->data[index];

                sound.loops = value.AsBoolean();

                if (sound.track)
                    ma_sound_set_looping(sound.track, sound.loops);
            },
            .Type = Reflection::ValueType::Boolean,
        } },
    };
}

const Reflection::FieldMap& SoundComponentRecord::getFields()
{
    return fields;
}

void SoundComponent::load()
{
    SoundManager& soundManager = SoundManager::get();

    if (soundManager.headless)
        return;

    if (track)
    {
        playing = ma_sound_is_playing(track) == MA_TRUE;

        ma_sound_uninit(track);
        delete track;

        track = nullptr;
    }
    track = new ma_sound;

    std::string path = FileRW::ResolvePathNormalized(asset);

    if (ma_result result = ma_sound_init_from_file(&soundManager.engine, path.c_str(), 0, NULL, NULL, track);
        result != MA_SUCCESS
    )
    {
        Log.ErrorF("Failed to load sound file '{}': {}", path, ma_result_description(result));
        return;
    }

    ma_sound_set_looping(track, loops);
    ma_sound_set_volume(track, volume);
    ma_sound_set_pitch(track, pitch);

    if (playing && !soundManager.paused)
        ma_sound_start(track);

    if (ma_result result = ma_sound_seek_to_second(track, position); result != MA_SUCCESS)
    {
        Log.ErrorF(
            "Failed to seek to position {} (in seconds) for sound '{}': {}",
            position, asset, ma_result_description(result)
        );
    }
}
