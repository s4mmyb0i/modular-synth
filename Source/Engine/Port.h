#pragma once

enum class PortKind
{
    audio,
    modulation,
    trigger,
};

enum class PortDirection
{
    input,
    output,
};

struct Port
{
    const char* name = "";
    PortKind kind = PortKind::audio;
    PortDirection direction = PortDirection::input;
    int numChannels = 1;
};

struct InputPortBuffer
{
    const float* const* channels = nullptr;
    int numChannels = 0;
    bool connected = false;
};

struct OutputPortBuffer
{
    float* const* channels = nullptr;
    int numChannels = 0;
};
