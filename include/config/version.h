#ifndef GUARD_CONFIG_VERSION_H
#define GUARD_CONFIG_VERSION_H

// Release version, shown on the main menu as "v1.0.1 (<commit>)". The commit
// comes from the build (include/git_revision.h), so this is the only number to
// bump when a release is cut. It is not tied to dev_scripts/export_release.sh,
// which takes its version on the command line.
//
// Not named GAME_VERSION: include/constants/global.h already uses that for the
// GameVersion enum the save and link code store.
#define GAME_RELEASE_VERSION "1.0.1"

#endif // GUARD_CONFIG_VERSION_H
