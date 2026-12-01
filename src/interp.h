#pragma once

// v25: сглаживание сетевых позиций «рендер в прошлом».
// Идея из BigCheese Net/Interpolator.cs (реализация своя): держим буфер снэпов и
// сэмплируем позу на момент (now - delayMs), блендя между двумя РЕАЛЬНЫМИ
// снэпами вокруг этого момента. Тогда новый снэп не даёт рывка: он просто
// сдвигает окно блендинга. Экстраполяция — только если момент новее всех
// снэпов, и не дольше maxExtrapolateMs (чтобы при обрыве объект не «уехал»).
//
// Модуль чистый (без нативов и без I/O) — проверяется юнит-тестом.

#include <cmath>
#include <cstddef>

namespace interp {

// Один сетевой снэп позиции.
struct Sample {
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
    float heading = 0.f;
    unsigned long long recvMs = 0; // локальное время приёма (GetTickCount64)
};

// Кратчайший поворот heading (градусы [0..360)) к b на долю t.
inline float LerpAngle(float a, float b, float t)
{
    float d = std::fmod(b - a + 540.f, 360.f) - 180.f;
    float r = a + d * t;
    return std::fmod(r + 360.f, 360.f);
}

// Поза на момент timeMs при известных снэпах a (раньше) и b (позже).
// curMs — время последнего (самого свежего) снэпа; velX/velY — сглаженная
// скорость для экстраполяции. Возвращает false, если данных нет вовсе.
//
// Правила:
//   timeMs <= a.recvMs        → a (мы «в прошлом» дальше буфера)
//   a.recvMs < timeMs < b.recv → блендинг (рендер в прошлом, основной путь)
//   timeMs >= b.recvMs (и b — самый свежий) → b + vel * min(Δ, maxExtrap)
inline bool BlendPose(const Sample& a, const Sample& b, float timeMs,
                      float maxExtrapolateMs, float velX, float velY,
                      float& outX, float& outY, float& outZ, float& outH)
{
    if (timeMs <= static_cast<float>(a.recvMs))
    {
        outX = a.x; outY = a.y; outZ = a.z; outH = a.heading;
        return true;
    }
    const float span = static_cast<float>(b.recvMs) - static_cast<float>(a.recvMs);
    if (span > 0.5f && timeMs < static_cast<float>(b.recvMs))
    {
        float t = (timeMs - static_cast<float>(a.recvMs)) / span;
        if (t < 0.f) t = 0.f;
        if (t > 1.f) t = 1.f;
        outX = a.x + (b.x - a.x) * t;
        outY = a.y + (b.y - a.y) * t;
        outZ = a.z + (b.z - a.z) * t;
        outH = LerpAngle(a.heading, b.heading, t);
        return true;
    }
    // Новее последнего снэпа: экстраполяция по скорости, ограниченная по времени.
    float over = timeMs - static_cast<float>(b.recvMs);
    if (over < 0.f) over = 0.f;
    if (over > maxExtrapolateMs) over = maxExtrapolateMs;
    const float sec = over / 1000.f;
    outX = b.x + velX * sec;
    outY = b.y + velY * sec;
    outZ = b.z;
    outH = b.heading;
    return true;
}

// Сколько миллисекунд «в прошлом» рисовать. 0 — без задержки.
// Клампим в разумных пределах: слишком большая задержка = ощутимый лаг.
inline unsigned int ClampDelayMs(int delayMs)
{
    if (delayMs < 0) return 0;
    if (delayMs > 300) return 300;
    return static_cast<unsigned int>(delayMs);
}

} // namespace interp
