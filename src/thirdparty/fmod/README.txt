FMOD Engine (Core API) 2.03.16, Windows x64

inc/                                    api/core/inc (C++ headers only)
lib/x64/fmod_vc.lib                     api/core/lib/x64 import library
game/mod_cstrike/bin/x64/fmod.dll       api/core/lib/x64 runtime

The headers, import library and DLL must all come from the same FMOD release,
otherwise FMOD::System_Create fails with FMOD_ERR_HEADER_MISMATCH.

FMOD is proprietary. Using it is subject to the FMOD EULA and attribution rules:
https://www.fmod.com/licensing
https://www.fmod.com/attribution
