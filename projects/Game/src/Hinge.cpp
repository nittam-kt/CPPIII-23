#include "Hinge.h"

#include <UniDx/Time.h>

using namespace UniDx;


void Hinge::Update()
{
    if (isStretching)
    {
        t -= Time::deltaTime;
        if (t <= 0)
        {
            t = 0;
            isStretching = false;
        }
    }
    else
    {
        t += Time::deltaTime;
        if (t >= 1)
        {
            t = 1;
            isStretching = true;
        }
    }
    transform->localRotation = Quaternion::Euler(0.0f, 0.0f, 90.0f * t);
}
