// pc_desktop_entry OUTDIR EXEC: writes the launcher's desktop entry and icons (pc_desktop_write) into OUTDIR, for the
// program EXEC (absolute). The build runs it into build/pc/desktop/; `make install-desktop`
// (tools/pc/install_desktop.py) copies the result into the user's own data directory. It installs nothing itself.
#include "desktop_install.h"

#include <cstdio>

int main(int argc, char **argv)
{
    if (argc != 3 || argv[2][0] != '/') {
        std::fprintf(stderr, "usage: pc_desktop_entry OUTDIR /absolute/path/to/pc_game\n");
        return 2;
    }
    char err[512];
    if (pc_desktop_write(argv[1], argv[2], err, sizeof(err)) != 0) {
        std::fprintf(stderr, "pc_desktop_entry: %s\n", err);
        return 1;
    }
    return 0;
}
