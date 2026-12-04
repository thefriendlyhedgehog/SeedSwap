// SPDX-License-Identifier: GPL-2.0-only
// SeedSwap for kaiHEN: turns your own game dumps into games that kaiHEN's
// LayeredFS runs in place of a host game (Seedsow Lullaby or another installed
// game), one save per game.
//
// Saves are only ever written for the play user; the users in users.h are
// refused in users.c and again in the platform layer.
#include "compat_game.h"
#include "gfx.h"
#include "model.h"
#include "platform.h"
#include "ui.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (!plat_init()) return 1;
    ss_paths_init();
    app_log("SeedSwap %s started", SEEDSWAP_VERSION);
    app_log("files in SD:%s, config.ini and log.txt in SD:%s", SS_ROOT, SS_CONFIG);
    lib_log_error_reports();   // why a game closed since the last start
    // Nintendo's patcher: copied from the system once, so the patch features work without a PC
    char err[200];
    compat_ensure_patcher(true, err, sizeof(err));
    // A HOME forwarder starts this NRO with --launch=<title id>: run that game in its host and ask
    // the system to start the host, instead of showing the library.
    char launch_id[24] = "";
    for (int i = 1; i < argc; i++)
        if (!strncmp(argv[i], "--launch=", 9) && argv[i][9]) snprintf(launch_id, sizeof(launch_id), "%s", argv[i] + 9);
    // hbmenu can't pass arguments: a HOME forwarder's NRO can be tried from there with a one-shot
    // SD:/switch/seedswap/launch.ini holding "game=<title id>". It is deleted once read.
    if (!launch_id[0]) lib_launch_pending(launch_id, sizeof(launch_id));
    if (launch_id[0]) {
        int rc = lib_launch(launch_id, err, sizeof(err));
        if (rc) app_log("ERROR launch: %s", err);
        else app_log("launch: the system was asked for the host");
        plat_exit();
        return rc;
    }
    ui_init();
    while (plat_loop()) {
        if (!ui_input(plat_buttons_down())) break;
        Canvas *c = plat_frame_begin();
        gfx_begin(c);
        ui_draw();
        plat_frame_end();
    }
    ui_exit();
    app_log("SeedSwap closed");
    plat_exit();
    return 0;
}
