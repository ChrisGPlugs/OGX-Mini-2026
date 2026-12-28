#pragma once
namespace hybrid_installer {
    // Called only in the DynaMight board's startup path.
    bool select(bool modesel_pressed);
    bool active();
    [[noreturn]] void run();
}
