#pragma once

#include <UniDx.h>

class Hinge : public UniDx::Behaviour
{
public:
    virtual void Update() override;

private:
    float t = 0;
    bool isStretching = false;
};

