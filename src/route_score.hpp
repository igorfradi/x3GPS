#pragma once

// Scoring of a route for the fork's "fewer curves" option, without the game in it: the turn of a
// route is summed per heading change, and a sharp change costs more per radian than a gentle one
// (a right angle is a stop or a slow turn; a bend along a road is not). An about-turn is penalised
// again, so a route that asks the player to reverse is only taken when nothing else comes close.
// The weights are the defaults of the settings (curve_sharp_deg, curve_sharp_extra,
// curve_uturn_deg, curve_uturn_extra); the mod reads them from x3gps.ini.

#include <cmath>

namespace route_score {

struct Weights {
    float sharp_from = 0.60f;   // radians (~34 degrees): gentler bends cost their radians alone
    float sharp_extra = 0.8f;   // extra weight per radian beyond sharp_from
    float uturn_from = 1.90f;   // radians (~109 degrees)
    float uturn_extra = 2.5f;   // extra weight (radian-equivalent) for an about-turn
};

inline float turn_weight(float d, const Weights& w = Weights{})
{
    d = std::fabs(d);
    float out = d;
    if (d > w.sharp_from)
        out += w.sharp_extra * (d - w.sharp_from);
    if (d >= w.uturn_from)
        out += w.uturn_extra;
    return out;
}

// Metres of route `length` plus, when fewer_curves is on (penalty in metres per weighted radian),
// the metres left to walk from the route's end to the pin (`end_distance`, only when `charge_end`)
// and the turn penalty. With penalty 0 the plain length is returned (what upstream compares).
inline float cost(float length, float end_distance, float weighted_turn, float penalty, bool charge_end = true)
{
    const float extra = penalty > 0.0f && charge_end ? end_distance : 0.0f;
    return length + extra + penalty * weighted_turn;
}

} // namespace route_score
