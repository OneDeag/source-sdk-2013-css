FMOD Engine (Core API) 2.03.16, x64

inc/                                         api/core/inc (C++ headers only, same on both platforms)
lib/x64/fmod_vc.lib                          Windows api/core/lib/x64 import library
lib/linux64/libfmod.so                       Linux api/core/lib/x86_64, link time
game/mod_cstrike/bin/x64/fmod.dll            Windows runtime
game/mod_cstrike/bin/linux64/libfmod.so.14   Linux runtime (same file as libfmod.so)

The headers and both platforms' libraries must all come from the same FMOD release,
otherwise FMOD::System_Create fails with FMOD_ERR_HEADER_MISMATCH.

FMOD is proprietary. Using it is subject to the FMOD EULA and attribution rules:
https://www.fmod.com/licensing
https://www.fmod.com/attribution
