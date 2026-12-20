#include "InputRecovery.h"
#include "Spatial/Space.h"
#include <cassert>

int main()
{
    static_assert(ain::eyeHeight == 1.65);
    FInputRecovery Gate;
    assert(Gate.Accept(true, true));
    assert(!Gate.Accept(false, true));
    assert(!Gate.Accept(true, true));
    assert(!Gate.Accept(true, false));
    assert(Gate.Accept(true, true));
    Gate.Suspend();
    assert(!Gate.Accept(true, false));
    Gate.Resume();
    assert(!Gate.Accept(true, true));
    assert(!Gate.Accept(true, false));
    assert(Gate.Accept(true, true));

    FTrackedPinch Hand;
    assert(!Hand.Update(true, 1) && !Hand.Held);
    assert(!Hand.Update(true, 5));
    assert(Hand.Update(true, 1.8) && Hand.Held);
    assert(!Hand.Update(true, 2.4) && Hand.Held);
    assert(!Hand.Update(true, 1.6) && Hand.Held);
    assert(!Hand.Update(false, 0) && !Hand.Held);
    assert(!Hand.Update(true, 1.7) && !Hand.Held);
    assert(!Hand.Update(true, 4));
    assert(Hand.Update(true, 2) && Hand.Held);
    assert(!Hand.Update(true, 4) && !Hand.Held);

    double Previous = 0;
    assert(ClearHeadPath(2.7, [&](double T) {
        assert((T - Previous) * 2.7 <= .12);
        Previous = T;
        return true;
    }));
    assert(Previous == 1);
    assert(!ClearHeadPath(1, [](double T) { return T < .44 || T > .56; }));
    assert(!ClearHeadPath(.01, [](double) { return false; }));
    assert(ClearHeadPath(0, [](double) { return false; }));

    // A paper-thin wall with walkable support on both sides. Endpoint alone passes.
    ain::World Room;
    Room.parts.push_back({"FloorAndWall", 1, {
        {{-3,-3,0}, {3,-3,0}, {3,3,0}, .5},
        {{-3,-3,0}, {3,3,0}, {-3,3,0}, .5},
        {{1,-2,0}, {1,2,0}, {1,2,2}, .5},
        {{1,-2,0}, {1,2,2}, {1,-2,2}, .5}
    }});
    ain::indexSpace(Room);
    ain::Player Body;
    assert(ain::canStand(Room, Body, {2,0,0}));
    auto Path = [&](double X) {
        return ClearHeadPath(X, [&](double T) {
            return ain::canStand(Room, Body, {X * T,0,0});
        });
    };
    assert(!Path(2));
    assert(Path(.5));
}
