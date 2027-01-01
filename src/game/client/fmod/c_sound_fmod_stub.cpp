//========= FMOD is not wired up for this platform yet ========================//
//
// The server still creates ambient_fmod entities here, so the client needs a
// matching networked class or it cannot join. This one takes the data and plays
// nothing. Keep the table below in step with DT_AmbientFMOD in
// server/fmod/sound_fmod.cpp.
//
//=============================================================================//
#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_AmbientFMOD : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_AmbientFMOD, C_BaseEntity );
	DECLARE_CLIENTCLASS();

private:
	float m_flMaxDistance;
	float m_flVolume;
	float m_flPitch;
	float m_flMusicSpeed;
	bool m_bGlobal;
	bool m_bActive;
	bool m_bLooping;
	bool m_bMusic;
	char m_iszSound[1024];
	CHandle< C_BaseEntity > m_hSoundSource;
};

IMPLEMENT_CLIENTCLASS_DT( C_AmbientFMOD, DT_AmbientFMOD, CAmbientFMOD )
	RecvPropFloat( RECVINFO( m_flMaxDistance ) ),
	RecvPropFloat( RECVINFO( m_flVolume ) ),
	RecvPropFloat( RECVINFO( m_flPitch ) ),
	RecvPropFloat( RECVINFO( m_flMusicSpeed ) ),
	RecvPropBool( RECVINFO( m_bGlobal ) ),
	RecvPropBool( RECVINFO( m_bActive ) ),
	RecvPropBool( RECVINFO( m_bLooping ) ),
	RecvPropBool( RECVINFO( m_bMusic ) ),
	RecvPropString( RECVINFO( m_iszSound ) ),
	RecvPropEHandle( RECVINFO( m_hSoundSource ) ),
END_RECV_TABLE()
