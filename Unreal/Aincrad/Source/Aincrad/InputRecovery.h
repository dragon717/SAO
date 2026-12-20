#pragma once

// Eat the release frame as well: a same-frame tap must not fire on resume.
struct FInputRecovery
{
    bool Suspended = false;
    bool AwaitNeutral = false;

    void Suspend() { Suspended = AwaitNeutral = true; }
    void Resume() { Suspended = false; AwaitNeutral = true; }
    bool Accept(bool Tracked, bool Held)
    {
        if (Suspended || !Tracked)
        {
            AwaitNeutral = true;
            return false;
        }
        if (!AwaitNeutral) return true;
        AwaitNeutral = Held;
        return false;
    }
};

// Distances are in centimetres. Require an open hand before every new pinch.
struct FTrackedPinch
{
    bool Armed = false;
    bool Held = false;

    bool Update(bool Tracked, double Gap)
    {
        if (!Tracked || !(Gap >= 0 && Gap <= 30))
        {
            Armed = Held = false;
            return false;
        }
        if (Gap >= 4.0)
        {
            Armed = true;
            Held = false;
        }
        if (!Armed || Gap > 2.0) return false;
        Armed = false;
        Held = true;
        return true;
    }
};

// Probe every 12 cm at most, including the endpoint, even after a tracking jump.
template<class FProbe>
bool ClearHeadPath(double Meters, FProbe Probe)
{
    if (!(Meters >= 0 && Meters <= 20)) return false;
    if (Meters < 1e-6) return true;
    const int Steps = static_cast<int>(Meters / 0.12) + 1;
    for (int Step = 1; Step <= Steps; ++Step)
        if (!Probe(static_cast<double>(Step) / Steps)) return false;
    return true;
}
