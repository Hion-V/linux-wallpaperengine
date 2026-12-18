#include "CVideo.h"

#include "WallpaperEngine/Data/Model/Project.h"
#include "WallpaperEngine/Data/Model/Wallpaper.h"
#include "WallpaperEngine/VideoPlayback/MPV/GLPlayer.h"

using namespace WallpaperEngine;
using namespace WallpaperEngine::Render;
using namespace WallpaperEngine::Render::Wallpapers;
using namespace WallpaperEngine::VideoPlayback::MPV;

CVideo::CVideo (
    const Wallpaper& wallpaper, RenderContext& context, AudioContext& audioContext,
    const WallpaperState::TextureUVsScaling& scalingMode, const uint32_t& clampMode, const CVideo* mirror
) : CWallpaper (wallpaper, context, audioContext, scalingMode, clampMode) {
    if (mirror) {
	this->m_sceneFBO = mirror->m_sceneFBO;
	this->m_playback = mirror->m_playback;
	return;
    }

    this->setupFramebuffers ();
    this->m_playback = std::make_shared<Playback> ();

    const std::filesystem::path videopath
	= this->getVideo ().project.assetLocator->physicalPath (this->getVideo ().filename);

    // create a player with a small framebuffer
    // this will be changed after mpv starts playback and sees the video resolution
    this->m_playback->player = std::make_unique<GLPlayer> (
	this->getContext (), this->CWallpaper::getWallpaperTexture (), videopath, 64, 64,
	this->CWallpaper::getWallpaperFramebuffer ()
    );
    // --silent disables audio (audio.enabled = false) and must mute video wallpapers too;
    // a volume of 0 mutes the mpv backend (matching what --volume 0 already does).
    const auto& audioSettings = this->getContext ().getApp ().getContext ().settings.audio;
    this->m_playback->player->setVolume (audioSettings.enabled ? audioSettings.volume * 100.0 / 128.0 : 0.0);
    // make sure the video has at least one usage marked, this ensures the video plays
    this->m_playback->player->incrementUsageCount ();
}

void CVideo::renderFrame (const glm::ivec4& viewport) {
    auto& playback = *this->m_playback;
    const auto frame = this->getContext ().getDriver ().getFrameCounter ();
    if (playback.lastRenderedFrame == frame) {
	return;
    }
    playback.lastRenderedFrame = frame;

    // ensure the video's audio follows audio detection rules
    if (this->getContext ().getApp ().getContext ().settings.audio.enabled) {
	const bool muted = this->getAudioContext ().getDriver ().getAudioDetector ().anythingPlaying ();
	if (muted != playback.muted) {
	    playback.muted = muted;
	    if (muted) {
		playback.player->setMuted ();
	    } else {
		playback.player->clearMuted ();
	    }
	}
    }

    playback.player->render ();
}

const Data::Model::Video& CVideo::getVideo () const { return *this->getWallpaperData ().as<Data::Model::Video> (); }

void CVideo::setPause (bool newState) {
    if (newState) {
	this->m_playback->player->setPaused ();
    } else {
	this->m_playback->player->clearPaused ();
    }
}

int CVideo::getWidth () const { return this->m_playback ? this->m_playback->player->getWidth () : 16; }

int CVideo::getHeight () const { return this->m_playback ? this->m_playback->player->getHeight () : 16; }
