// funkflitzer-launcher.exe: the launcher of anvil ("Big Box", docs/launcher-ui.md there) with the controls of
// funkflitzer_launcher.h. Play writes what was changed to funkflitzer.ini beside the program and starts
// funkflitzer.exe -menu from there. Switches for runs without a mouse: -game <folder>, -ini <file>, -set <id>=<value>,
// -save, -play, -tab <page or number>, -shot <png>, -quit [seconds], -background, -size WxH, -scale N.
#ifdef _WIN32
#include <windows.h>

#include <cstdlib>
#endif
#include <string>

#include "funkflitzer_launcher.h"
#include "re/launcher/system.h"
#include "re/log.h"

namespace {

int launcher_main(int argc, char** argv) {
    std::string log;
    if (re::launcher::to_ansi(re::launcher::executable_dir(), &log))
        re::log_open(re::launcher::join_path(log, "funkflitzer-launcher.log"));
    funk::launcher::Box view(funk::launcher::theme());
    funk::launcher::Launcher launcher(funk::launcher::info(), view);
    return re::launcher::ui::run(launcher, view, argc, argv);
}

}  // namespace

#ifdef _WIN32
// A window program: no console opens beside the launcher.
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return launcher_main(__argc, __argv);
}
#else
int main(int argc, char** argv) {
    return launcher_main(argc, argv);
}
#endif
