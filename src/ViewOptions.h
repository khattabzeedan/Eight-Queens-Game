// =====================================================================
//  File   : ViewOptions.h
//  Owner  : Shared (both members)
//  Purpose: On/off switches of the visual layers (toggled by buttons/keys).
// =====================================================================
#pragma once

struct ViewOptions {
    bool heatmap  = true;    // h-value of every successor on its square
    bool attacks  = true;    // red lines between attacking queens
    bool shadows  = true;    // planar projected shadows
    bool chart    = true;    // h over the steps (bottom of the window)
    bool labels   = true;    // column / row numbers on the frame
};

extern ViewOptions gView;    // defined in main.cpp
