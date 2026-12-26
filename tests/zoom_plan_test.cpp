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
    const float base = 100.0f;

    check("still is the base", near(driving_percent(base, 0.0f, false, 0.0f, 0.0f), 100.0f));
    check("faster is further out", driving_percent(base, 30.0f, false, 0.0f, 0.0f) < 100.0f);
    check("top speed takes kSpeedShare", near(driving_percent(base, kSpeedFull, false, 0.0f, 0.0f), 60.0f));
    check("over the top speed does not go further", near(driving_percent(base, 90.0f, false, 0.0f, 0.0f), 60.0f));
    check("a gentle bend counts less than a sharp one",
          driving_percent(base, 0.0f, true, 50.0f, 0.1f) > driving_percent(base, 0.0f, true, 50.0f, 1.5f));
    check("a sharp turn right here zooms out", near(driving_percent(base, 0.0f, true, 0.0f, 1.5f), 78.0f));
    check("a turn at the edge of reach does not", near(driving_percent(base, 0.0f, true, kTurnReach, 1.5f), 100.0f));
    check("a turn nearer is further out",
          driving_percent(base, 20.0f, true, 10.0f, 1.0f) < driving_percent(base, 20.0f, true, 80.0f, 1.0f));
    check("never under 30", driving_percent(40.0f, 45.0f, true, 0.0f, 3.0f) >= 30.0f);
    check("never over 300", driving_percent(500.0f, 0.0f, false, 0.0f, 0.0f) <= 300.0f);
    check("ease moves a share", near(ease(100.0f, 60.0f, 0.5f), 80.0f));

    if (failures == 0)
        std::printf("zoom_plan: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
