#pragma once
// The functions a track script can call by number (src/sim/scriptfunctions.cpp).

namespace funk::sim {

class ScriptVm;

struct ScriptFunctions {
    // 0x0040c070 GetScriptFunction and the call: an index outside the table or without a function does nothing
    static int call(ScriptVm& vm, int index, int count, const int* values);
};

}  // namespace funk::sim
