#pragma once

// The minimap zoom while driving, without the game: a percent of the game's own zoom (larger is
// closer), further out the faster the car goes and a little further out again as a turn of the
// route comes near, so the lane for it is in view. The numbers are the defaults of the settings
// (zoom_speed_full, zoom_speed_share, zoom_turn_reach, zoom_turn_share, zoom_turn_full_deg).

#include <cmath>

namespace zoom_plan {

struct Plan {
    float speed_full = 45.0f;   // m/s (~162 km/h): the speed at which the zoom is furthest out
    float speed_share = 0.40f;  // share of the zoom speed takes away at speed_full
    float turn_reach = 100.0f;  // metres: a turn further than this does not change the zoom
    float turn_share = 0.22f;   // share of the zoom a turn right here takes away
    float turn_full = 1.2f;     // radians (~69 degrees): a turn this sharp counts fully
};

// base: the driving zoom setting (percent of the game's own). speed in m/s. has_turn: a turn of the
// route is ahead; turn_distance in metres, turn_angle in radians (sign does not matter here).
inline float driving_percent(float base, float speed, bool has_turn, float turn_distance, float turn_angle,
                             const Plan& p = Plan{})
{
    float f = 1.0f;
    const float v = speed <= 0.0f ? 0.0f : speed >= p.speed_full ? p.speed_full : speed;
    if (p.speed_full > 0.0f)
        f *= 1.0f - p.speed_share * (v / p.speed_full);
    if (has_turn && turn_distance <= p.turn_reach && p.turn_reach > 0.0f) {
        const float closeness = 1.0f - (turn_distance <= 0.0f ? 0.0f : turn_distance / p.turn_reach);
        const float a = std::fabs(turn_angle);
        const float sharp = a >= p.turn_full ? 1.0f : a / p.turn_full;
        f *= 1.0f - p.turn_share * closeness * sharp;
    }
    const float out = base * f;
    return out < 30.0f ? 30.0f : out > 300.0f ? 300.0f : out;
}

// One step of easing `current` toward `target`: a share `rate` of the distance left.
inline float ease(float current, float target, float rate)
{
    return current + (target - current) * rate;
}

} // namespace zoom_plan
