// =============================================================================
// SonPlace.cpp
// =============================================================================
#include "SonPlace.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

namespace fournil {

	using namespace nkentseu::audio;

	namespace {

		VoiceParams VoixPlacee(const NkVec3f &p, float32 volume) {
			VoiceParams v;
			v.volume = volume;
			v.looping = true;
			v.fadeInTime = 0.5f;
			v.source3d.positional = true;
			v.source3d.position[0] = p.x;
			v.source3d.position[1] = p.y;
			v.source3d.position[2] = p.z;
			v.source3d.minDistance = 0.8f;  // plein volume tout près du four
			v.source3d.maxDistance = 12.f;  // au-delà de la pièce, silence
			v.source3d.rolloffFactor = 1.f;
			v.source3d.attenuationModel = AttenuationModel::INVERSE;
			v.source3d.useDoppler = false;
			return v;
		}

	} // namespace

	bool SonPlace::Demarrer(const NkVec3f &position) {
		mPosition = position;
		AudioEngine &moteur = AudioEngine::Instance();
		if (!moteur.IsInitialized()) {
			AudioEngineConfig config;
			config.enableDoppler = false;
			if (!moteur.Initialize(config)) {
				logger.Warn("[son] moteur audio indisponible : la piece reste muette");
				return false;
			}
		}

		const char *kFichier = "data/sons/four.wav";
		if (nkentseu::NkFile::Exists(kFichier)) {
			mSouffle = AudioLoader::Load(kFichier);
			mDepuisFichier = mSouffle.IsValid();
		}
		if (!mDepuisFichier) {
			mSouffle = AudioGenerator::GenerateNoise(4.f, WaveformType::NOISE_PINK, AUDIO_DEFAULT_SAMPLE_RATE, 0.35f);
			mBourdon = AudioGenerator::GenerateTone(100.f, 4.f, WaveformType::SINE, AUDIO_DEFAULT_SAMPLE_RATE, 0.25f);
		}
		if (!mSouffle.IsValid()) {
			logger.Warn("[son] le son du four n'a pas pu etre prepare");
			return false;
		}

		mVoixSouffle = moteur.Play(mSouffle, VoixPlacee(position, 1.f));
		if (mBourdon.IsValid()) {
			mVoixBourdon = moteur.Play(mBourdon, VoixPlacee(position, 0.8f));
		}
		mActif = true;
		logger.Infof("[son] four place en (%.0f cm, %.0f cm, %.0f cm), %s", position.x * 100.f, position.y * 100.f,
					 position.z * 100.f, mDepuisFichier ? "lu dans data/sons/four.wav" : "synthetise");
		return true;
	}

	void SonPlace::Ecouter(const NkVec3f &tete, const NkVec3f &regard, const NkVec3f &haut) {
		if (!mActif) return;
		AudioEngine &moteur = AudioEngine::Instance();
		moteur.SetListenerPosition(tete.x, tete.y, tete.z);
		moteur.SetListenerOrientation(regard.x, regard.y, regard.z, haut.x, haut.y, haut.z);
	}

	void SonPlace::Arreter() {
		if (!mActif) return;
		AudioEngine::Instance().Shutdown();
		AudioLoader::Free(mSouffle);
		if (mBourdon.IsValid()) AudioLoader::Free(mBourdon);
		mActif = false;
	}

} // namespace fournil
