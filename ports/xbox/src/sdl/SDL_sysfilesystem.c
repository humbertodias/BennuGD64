/*
 * SDL3 Windows filesystem base paths replaced for nxdk.
 */
#include "SDL_internal.h"

#if defined(SDL_FILESYSTEM_WINDOWS)

#include "../SDL_sysfilesystem.h"
/* Built with SDL: bgd_platform.h may not be on its path. */
#ifndef BGD_PACKAGE_DIR
#define BGD_PACKAGE_DIR "bennugd64"
#endif

char *SDL_SYS_GetBasePath(void)
{
    return SDL_strdup("D:\\");
}

char *SDL_SYS_GetExeName(void)
{
    return SDL_strdup("default.xbe");
}

char *SDL_SYS_GetPrefPath(const char *org, const char *app)
{
    (void)org;
    (void)app;
    return SDL_strdup("D:\\" BGD_PACKAGE_DIR "\\");
}

char *SDL_SYS_GetUserFolder(SDL_Folder folder)
{
    (void)folder;
    return SDL_strdup("D:\\");
}

char *SDL_SYS_GetCurrentDirectory(void)
{
    return SDL_strdup("D:\\");
}

#endif /* SDL_FILESYSTEM_WINDOWS */
