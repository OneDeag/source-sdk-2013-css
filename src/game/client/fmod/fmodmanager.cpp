#include "cbase.h"
#include "fmodmanager.h"
#include "fmod_filesystem.h"
#include "c_baseplayer.h"

#include <fmod_errors.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// This is the global volume ConVar, this is a bit of a hack so we don't have to use ConVarRef
ConVar volume( "volume", "1.0", FCVAR_ARCHIVE );

// This is the global music volume ConVar, this is a bit of a hack so we don't have to use ConVarRef
ConVar snd_musicvolume( "snd_musicvolume", "1.0", FCVAR_ARCHIVE );

CFMODManager::CFMODManager() : CAutoGameSystemPerFrame( "fmod_manager" )
{
	m_pSystem = nullptr;

	for ( unsigned int i = 0; i < NUM_CHANNELGROUPS; i++ )
		m_pChannelGroups[i] = nullptr;

	m_pMasterChannelGroup = nullptr;
}

bool CFMODManager::Init()
{
	// FMOD is optional, if anything fails here only ambient_fmod sounds are lost
	if ( CommandLine()->FindParm( "-nofmod" ) )
	{
		Msg( "[FMOD] Disabled by -nofmod.\n" );
		return true;
	}

#ifdef _WIN32
	// fmod.dll is delay loaded, so it has to be loaded from the mod's bin folder before the first FMOD call.
	// Linux links libfmod.so.14 directly and finds it next to client.so (see client_cstrike.vpc).
	char szFMODPath[2048];
	V_snprintf( szFMODPath, sizeof( szFMODPath ), "%s\\bin\\x64\\fmod.dll", engine->GetGameDirectory() );
	V_FixSlashes( szFMODPath );

	if ( !Sys_LoadModule( szFMODPath ) )
	{
		Warning( "[FMOD] Unable to load %s, ambient_fmod sounds are disabled.\n", szFMODPath );
		return true;
	}
#endif

	if ( !InitSystem() )
	{
		Warning( "[FMOD] Initialization failed, ambient_fmod sounds are disabled.\n" );
		ReleaseSystem();
	}

	return true;
}

bool CFMODManager::InitSystem()
{
	// Create the FMOD system
	if ( CheckError( FMOD::System_Create( &m_pSystem ) ) != FMOD_OK )
	{
		m_pSystem = nullptr;
		return false;
	}

	// Initialize the FMOD system
	if ( CheckError( m_pSystem->init( 32, FMOD_INIT_NORMAL, nullptr ) ) != FMOD_OK )
		return false;

	// Connect FMOD to Source's filesystem for better support, including using VPKs
	if ( CheckError( m_pSystem->setFileSystem(
		USER_FMOD_FILE_OPEN_CALLBACK,
		USER_FMOD_FILE_CLOSE_CALLBACK,
		USER_FMOD_FILE_READ_CALLBACK,
		USER_FMOD_FILE_SEEK_CALLBACK,
		nullptr,
		nullptr,
		-1 ) ) != FMOD_OK )
		return false;

	// Store a pointer of FMOD's master channel group to add ours to
	if ( CheckError( m_pSystem->getMasterChannelGroup( &m_pMasterChannelGroup ) ) != FMOD_OK )
		return false;

	for ( unsigned int i = 0; i < NUM_CHANNELGROUPS; i++ )
	{
		// Create our channel groups
		if ( CheckError( m_pSystem->createChannelGroup( g_pChannelGroupNames[i], &m_pChannelGroups[i] ) ) != FMOD_OK )
			return false;

		// Add our channel groups to the master channel group
		if ( CheckError( m_pMasterChannelGroup->addGroup( m_pChannelGroups[i] ) ) != FMOD_OK )
			return false;

		// Mute them until we're ready to use them
		m_pChannelGroups[i]->setMute( true );
	}

	// 52.4590163 units roughly translates to one meter in Source.
	if ( CheckError( m_pSystem->set3DSettings( 1.0f, 52.4590163f, 1.0f ) ) != FMOD_OK )
		return false;

	// Print on the console
	ConColorMsg( Color( 0, 100, 0, 255 ), "[FMOD] Init FMOD Sound system.\n" );

	// Everything worked, yay! :D
	return true;
}

void CFMODManager::Shutdown()
{
	// Print on the console
	if ( m_pSystem )
		ConColorMsg( Color( 100, 87, 0, 255 ), "[FMOD] Shutting down FMOD sound system.\n" );

	ReleaseSystem();
}

void CFMODManager::ReleaseSystem()
{
	for ( unsigned int i = 0; i < NUM_CHANNELGROUPS; i++ )
	{
		if ( m_pChannelGroups[i] != nullptr )
		{
			m_pChannelGroups[i]->release();
			m_pChannelGroups[i] = nullptr;
		}
	}

	m_pMasterChannelGroup = nullptr;

	// Due to the way DLLs work, do NOT release the system in the destructor
	if ( m_pSystem )
	{
		m_pSystem->release();
		m_pSystem = nullptr;
	}
}

void CFMODManager::LevelInitPreEntity()
{
	if ( !m_pSystem )
		return;

	for ( unsigned int i = 0; i < NUM_CHANNELGROUPS; i++ )
		m_pChannelGroups[i]->setMute( false );
}

void CFMODManager::LevelShutdownPreEntity()
{
	if ( !m_pSystem )
		return;

	for ( unsigned int i = 0; i < NUM_CHANNELGROUPS; i++ )
		m_pChannelGroups[i]->setMute( true );
}

void CFMODManager::Update( float frametime )
{
	if ( !m_pSystem )
		return;

	// Update the FMOD system
	m_pSystem->update();

	// Mute or Unmute everything depending on if we're the active app
	m_pMasterChannelGroup->setMute( !engine->IsActiveApp() );

	// Link the volume of our channel groups to the appropriate volume ConVar
	m_pChannelGroups[CHANNELGROUP_STANDARD]->setVolume( volume.GetFloat() );
	m_pChannelGroups[CHANNELGROUP_MUSIC]->setVolume( snd_musicvolume.GetFloat() );

	// Get the local player for updating the 3D listener
	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();

	// Update the 3D listener if the local player is valid
	if ( pLocalPlayer != nullptr )
	{
		Vector playerPosition = pLocalPlayer->EyePosition();
		Vector forward, up;
		
		AngleVectors( pLocalPlayer->EyeAngles(), &forward, nullptr, &up );

		VectorNormalize( forward );
		VectorNormalize( up );

		// Source's Vector to FMOD_VECTOR is just x, z, y
		FMOD_VECTOR listenerPosition = { playerPosition.x, playerPosition.z, playerPosition.y };
		FMOD_VECTOR listenerForward = { forward.x, forward.z, forward.y };
		FMOD_VECTOR listenerUp = { up.x, up.z, up.y };

		// Set our 3D listener attributes
		m_pSystem->set3DListenerAttributes( 0, &listenerPosition, nullptr, &listenerForward, &listenerUp );
	}
	else
	{
		// Reset the 3D listener if the local player is invalid
		// This really doesn't need to be done every frame though
		static const FMOD_VECTOR zero = { 0.0f, 0.0f, 0.0f };
		static const FMOD_VECTOR defaultForward = { 0.0f, 0.0f, 1.0f };
		static const FMOD_VECTOR defaultUp = { 0.0f, 1.0f, 0.0f };
		m_pSystem->set3DListenerAttributes( 0, &zero, &zero, &defaultForward, &defaultUp );
	}
}

const char *CFMODManager::GetFullPathToSound( const char *pszSoundPath )
{
	// Note: This probably only works because VarArgs() uses a static char array
	char *pszResultPath = VarArgs( "sound/%s", pszSoundPath );
	V_FixSlashes( pszResultPath );

	return pszResultPath;
}

FMOD_RESULT CFMODManager::CheckError( FMOD_RESULT result )
{
	if ( result != FMOD_OK )
		ConColorMsg( Color( 100, 0, 0, 255 ), "[FMOD]: %s\n", FMOD_ErrorString( result ) );

	return result;
}

static CFMODManager s_FMODManager;
CFMODManager *GetFMODManager() { return &s_FMODManager; }