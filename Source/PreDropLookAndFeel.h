#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Zanders/ZandersLookAndFeel.h"

/**
    PreDrop draws with the shared Zanders rack look as it is: its keys,
    knobs (the Amount knob is the dial, see Zanders::LookAndFeel::setDial),
    faders, menus and text fields all come from Zanders::LookAndFeel. These
    names say which job each instance does.
*/
using PreDropLookAndFeel   = Zanders::LookAndFeel;   // keys, the Amount dial, faders
using DepthKnobLookAndFeel = Zanders::LookAndFeel;   // the small knobs
