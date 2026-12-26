// The dynamic zoom plan, checked without the game.
#include "zoom_plan.hpp"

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
    using namespace zoom_plan;
    const Plan p; // the defaults of the settings
    const float base = 100.0f;

    check("still is the base", near(driving_percent(base, 0.0f, false, 0.0f, 0.0f), 100.0f));
    check("faster is further out", driving_percent(base, 30.0f, false, 0.0f, 0.0f) < 100.0f);
    check("top speed takes speed_share", near(driving_percent(base, p.speed_full, false, 0.0f, 0.0f), 60.0f));
    check("over the top speed does not go further", near(driving_percent(base, 90.0f, false, 0.0f, 0.0f), 60.0f));
    check("a gentle bend counts less than a sharp one",
          driving_percent(base, 0.0f, true, 50.0f, 0.1f) > driving_percent(base, 0.0f, true, 50.0f, 1.5f));
    check("a sharp turn right here zooms out", near(driving_percent(base, 0.0f, true, 0.0f, 1.5f), 78.0f));
    check("a turn at the edge of reach does not", near(driving_percent(base, 0.0f, true, p.turn_reach, 1.5f), 100.0f));
    check("a turn nearer is further out",
          driving_percent(base, 20.0f, true, 10.0f, 1.0f) < driving_percent(base, 20.0f, true, 80.0f, 1.0f));
    check("never under 30", driving_percent(40.0f, 45.0f, true, 0.0f, 3.0f) >= 30.0f);
    check("never over 300", driving_percent(500.0f, 0.0f, false, 0.0f, 0.0f) <= 300.0f);
    check("ease moves a share", near(ease(100.0f, 60.0f, 0.5f), 80.0f));

    // The settings change the plan: no speed share keeps the base at speed, and a shorter reach
    // stops a far turn from counting.
    Plan flat;
    flat.speed_share = 0.0f;
    check("speed_share 0 keeps the base", near(driving_percent(base, 45.0f, false, 0.0f, 0.0f, flat), 100.0f));
    Plan short_reach;
    short_reach.turn_reach = 50.0f;
    check("turn_reach is a setting", near(driving_percent(base, 0.0f, true, 80.0f, 1.5f, short_reach), 100.0f));
    check("turn_reach default counts that turn", driving_percent(base, 0.0f, true, 80.0f, 1.5f, p) < 100.0f);

    if (failures == 0)
        std::printf("zoom_plan: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
