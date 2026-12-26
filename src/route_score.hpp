#pragma once

// Scoring of a route for the fork's "fewer curves" option, without the game in it: the turn of a
// route is summed per heading change, and a sharp change costs more per radian than a gentle one
// (a right angle is a stop or a slow turn; a bend along a road is not). An about-turn is penalised
// again, so a route that asks the player to reverse is only taken when nothing else comes close.

#include <cmath>

namespace route_score {

constexpr float kSharpFrom = 0.60f;   // radians (~34 degrees): gentler bends cost their radians alone
constexpr float kSharpExtra = 0.8f;   // extra weight per radian beyond kSharpFrom
constexpr float kUturnFrom = 1.90f;   // radians (~109 degrees)
constexpr float kUturnExtra = 2.5f;   // extra weight (radian-equivalent) for an about-turn

inline float turn_weight(float d)
{
    d = std::fabs(d);
    float w = d;
    if (d > kSharpFrom)
        w += kSharpExtra * (d - kSharpFrom);
    if (d >= kUturnFrom)
        w += kUturnExtra;
    return w;
}

// Metres of route `length` plus, when fewer_curves is on (penalty in metres per weighted radian),
// the metres left to walk from the route's end to the pin (`end_distance`) and the turn penalty.
// With penalty 0 the plain length is returned, which is what upstream compares.
inline float cost(float length, float end_distance, float weighted_turn, float penalty)
{
    const float extra = penalty > 0.0f ? end_distance : 0.0f;
    return length + extra + penalty * weighted_turn;
}

} // namespace route_score
