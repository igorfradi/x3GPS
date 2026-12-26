// The fewer_curves scoring, checked without the game.
#include "route_score.hpp"

#include <cmath>
#include <cstdio>

namespace {

int failures = 0;

void check(const char* name, bool ok)
{
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", name);
    }
}

bool near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) <= eps; }

} // namespace

int main()
{
    using namespace route_score;
    const float pi = 3.14159265f;
    const Weights w; // the defaults of the settings

    check("no turn, no weight", near(turn_weight(0.0f), 0.0f));
    check("gentle bend is its radians", near(turn_weight(0.3f), 0.3f));
    check("sign does not matter", near(turn_weight(-0.3f), 0.3f));
    check("at the sharp edge no extra yet", near(turn_weight(w.sharp_from), w.sharp_from));
    check("right angle costs more than its radians", near(turn_weight(pi / 2), pi / 2 + w.sharp_extra * (pi / 2 - w.sharp_from)));
    check("about-turn adds the penalty", near(turn_weight(pi), pi + w.sharp_extra * (pi - w.sharp_from) + w.uturn_extra));
    check("two 45-degree bends cost less than one 90-degree",
          turn_weight(pi / 4) * 2.0f < turn_weight(pi / 2));
    check("an about-turn costs more than two right angles", turn_weight(pi) > turn_weight(pi / 2) * 2.0f);

    // The settings change the weights: a gentler sharp_from makes a 40-degree bend count extra,
    // and no extra at all leaves the plain radians.
    Weights early;
    early.sharp_from = 0.5f;
    check("sharp_from is a setting", turn_weight(0.6f, early) > turn_weight(0.6f, w));
    Weights plain;
    plain.sharp_extra = 0.0f;
    plain.uturn_extra = 0.0f;
    check("no extras leaves the radians", near(turn_weight(pi, plain), pi));

    check("penalty 0 leaves the length alone", near(cost(500.0f, 12.0f, 4.0f, 0.0f), 500.0f));
    check("end distance is charged when fewer_curves is on", near(cost(500.0f, 12.0f, 0.0f, 40.0f), 512.0f));
    check("end distance is not charged when the setting is off", near(cost(500.0f, 12.0f, 0.0f, 40.0f, false), 500.0f));
    check("turn penalty is metres per weighted radian", near(cost(500.0f, 10.0f, 2.0f, 40.0f), 590.0f));

    if (failures == 0)
        std::printf("route_score: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
