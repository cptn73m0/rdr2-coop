// v25: юнит-тест «рендера в прошлом» (src/interp.h).
// Проверяем ровно те свойства, из-за которых трясло объекты:
//   1) сэмпл в прошлом даёт позицию МЕЖДУ двумя реальными снэпами (блендинг);
//   2) время раньше буфера → самый старый снэп (без прыжков вперёд);
//   3) время новее всех снэпов → экстраполяция по скорости, ограниченная
//      maxExtrapolateMs (объект не уезжает при обрыве связи);
//   4) heading интерполируется по КОРОТКОЙ дуге (350° → 10° идёт через 0);
//   5) задержка клампится в 0..300 мс.

#include "interp.h"

#include <cstdio>

namespace {

int g_failures = 0;

void Check(bool ok, const char* what)
{
    if (ok)
    {
        std::printf("[ok] %s\n", what);
        return;
    }
    ++g_failures;
    std::printf("[FAIL] %s\n", what);
}

bool Near(float a, float b, float eps = 0.01f)
{
    return std::fabs(a - b) <= eps;
}

interp::Sample Make(float x, float heading, unsigned long long ms)
{
    interp::Sample s;
    s.x = x;
    s.y = 0.f;
    s.z = 1.f;
    s.heading = heading;
    s.recvMs = ms;
    return s;
}

} // namespace

int main()
{
    // 1) блендинг между снэпами: a@1000ms x=0, b@1100ms x=10, время 1050 → x=5
    {
        const interp::Sample a = Make(0.f, 0.f, 1000);
        const interp::Sample b = Make(10.f, 0.f, 1100);
        float x, y, z, h;
        const bool ok = interp::BlendPose(a, b, 1050.f, 250.f, 100.f, 0.f, x, y, z, h);
        Check(ok && Near(x, 5.f), "blend halfway between two samples");
        Check(Near(z, 1.f) && Near(h, 0.f), "blend keeps z/heading");
    }

    // 2) время раньше буфера → старый снэп как есть
    {
        const interp::Sample a = Make(3.f, 45.f, 2000);
        const interp::Sample b = Make(9.f, 90.f, 2100);
        float x, y, z, h;
        interp::BlendPose(a, b, 1900.f, 250.f, 5.f, 5.f, x, y, z, h);
        Check(Near(x, 3.f) && Near(h, 45.f), "time before buffer clamps to older sample");
    }

    // 3) новее последнего: экстраполяция ограничена maxExtrapolateMs
    {
        const interp::Sample a = Make(0.f, 0.f, 3000);
        const interp::Sample b = Make(1.f, 0.f, 3100);
        float x, y, z, h;
        // скорость 10 м/с, прошло 1000 мс, кап 250 мс → +2.5 м
        interp::BlendPose(a, b, 4100.f, 250.f, 10.f, 0.f, x, y, z, h);
        Check(Near(x, 1.f + 2.5f), "extrapolation capped by maxExtrapolateMs");
        // без задержки времени (ровно b) → ровно b
        interp::BlendPose(a, b, 3100.f, 250.f, 10.f, 0.f, x, y, z, h);
        Check(Near(x, 1.f), "extrapolation at newest sample is exact");
    }

    // 4) heading по короткой дуге: 350° → 10°, половина = 0° (или 360°)
    {
        const interp::Sample a = Make(0.f, 350.f, 100);
        const interp::Sample b = Make(0.f, 10.f, 200);
        float x, y, z, h;
        interp::BlendPose(a, b, 150.f, 250.f, 0.f, 0.f, x, y, z, h);
        const bool aroundZero = Near(h, 0.f, 0.5f) || Near(h, 360.f, 0.5f);
        Check(aroundZero, "heading blends across 0 degrees (short arc)");
        // и напрямую: 10 → 350 половина = 0
        Check(Near(interp::LerpAngle(10.f, 350.f, 0.5f), 0.f, 0.5f) ||
                  Near(interp::LerpAngle(10.f, 350.f, 0.5f), 360.f, 0.5f),
              "LerpAngle wraps the short way");
    }

    // 5) кламп задержки
    {
        Check(interp::ClampDelayMs(-5) == 0u, "negative delay clamps to 0");
        Check(interp::ClampDelayMs(70) == 70u, "normal delay passes through");
        Check(interp::ClampDelayMs(10000) == 300u, "huge delay clamps to 300 ms");
    }

    if (g_failures == 0)
    {
        std::printf("\ninterp_test: PASS\n");
        return 0;
    }
    std::printf("\ninterp_test: FAIL (%d)\n", g_failures);
    return 1;
}
