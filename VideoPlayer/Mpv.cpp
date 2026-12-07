//---------------------------------------------------------------------------
#pragma hdrstop

/**	\note Do not use just "Mplayer" as this module name - link conflict with
	another module installed with IDE.
*/

#include "Mpv.h"
#include "logging/Log.h"
#include <mpv/client.h>
#include <SysUtils.hpp>
#include <math.h>
#include <stdio.h>

#include <Classes.hpp>
#include <Controls.hpp>
#include <ExtCtrls.hpp>

//---------------------------------------------------------------------------

#pragma package(smart_init)

MPlayer mplayer;

MPlayer::MPlayer():
	mpv(NULL),
	parent(INVALID_HANDLE_VALUE),
	timer(NULL),
	filePositionValid(false),
	filePosition(0.0),
	fileLengthValid(false),
	fileLength(0.0),
	skipOutroLength(0),
	callbackStopPlaying(NULL),
	callbackMediaInfoUpdate(NULL),
	fileStarted(false),
	useStopCallback(true),
	absoluteSeekRequested(-1),
	outroSkipRequested(false)
{
	timer = new TTimer(NULL);
	timer->Interval = 20;
	timer->OnTimer = timerTimer;
	timer->Enabled = true;
}

int MPlayer::configure(const Cfg& cfg)
{
	this->cfg = cfg;
    applyConfiguration();	
	return 0;
}

MPlayer::~MPlayer()
{
	if (timer) {
		timer->Enabled = false;
		delete timer;
		timer = NULL;
	}
	mpvDestroy();
}

void MPlayer::onStopPlayingFn(void)
{
	if (callbackStopPlaying)
		callbackStopPlaying();
}

int MPlayer::play(AnsiString filename, int softVolLevel, unsigned int skipOutroLength, AnsiString extraParams)
{
	AnsiString cmdLine;
	this->filename = filename;
	useStopCallback = true;
	this->skipOutroLength = skipOutroLength;

	if (mpv == NULL)
		mpvCreate();
	if (mpv == NULL)
		return -1;
	LOG("play %s\n", filename.c_str());

	mediaInfo.videoBitrateKnown = false;
	mediaInfo.audioBitrateKnown = false;
	filePositionValid = false;
	fileLengthValid = false;
	fileLength = 0.0;
	absoluteSeekRequested = -1;	// seek request from previous file (e.g. failed to load) must not apply to this one
	outroSkipRequested = false;
	if (this->callbackMediaInfoUpdate)
	{
    	callbackMediaInfoUpdate();
	}

	{
		int32_t flag = 0;
		mpv_set_property(mpv, "pause", MPV_FORMAT_FLAG, &flag);
	}
	{
		// use video output / OSD also for audio-only files
		int32_t flag = 1;
		mpv_set_property(mpv, "force-window", MPV_FORMAT_FLAG, &flag);
	}

	AnsiString utf8name = System::AnsiToUtf8(filename);
	const char *cmd[] = { "loadfile", utf8name.c_str(), NULL };
	int status = mpv_command(mpv, cmd);
	if (status)
		return status;
	return status;
}

int MPlayer::pause(bool state)
{
	if (mpv == NULL)
		return -1;
	int status;
	int32_t flag = state;
	LOG("pause: %d\n", flag);
	status = mpv_set_property(mpv, "pause", MPV_FORMAT_FLAG, &flag);
	if (status != 0)
	{
		LOG("pause: error: %d %s\n", status, mpv_error_string(status));
	}
	return status;
}

int MPlayer::frameStep(void)
{
	if (mpv == NULL)
		return -1;
	LOG("frame-step\n");
    const char *cmd[] = { "frame-step", NULL };
	return mpv_command(mpv, cmd);
}

int MPlayer::seekRelative(int seconds)
{
	if (mpv == NULL)
		return -1;
	LOG("seekRelative %d\n", seconds);
	AnsiString secondsStr = seconds;
	const char *cmd[] = { "seek", secondsStr.c_str(), "relative", NULL };
	return mpv_command(mpv, cmd);
}

int MPlayer::seekAbsolute(double seconds)
{
	if (mpv == NULL)
		return -1;
	if (!fileStarted)
	{
		LOG("Delaying seekAbsolute to %.1f\n", seconds);
		absoluteSeekRequested = seconds;
		return 0;
	}
	if (fileLengthValid)
	{
		if (seconds > fileLength)
		{
			absoluteSeekRequested = -1;
			return -1;
		}
	}
	LOG("seekAbsolute to %.1f\n", seconds);
	absoluteSeekRequested = -1;
	AnsiString msg;
	msg.sprintf("%f", seconds);
	AnsiString secondsStr = seconds;
	const char *cmd[] = { "seek", msg.c_str(), "absolute", NULL };
	return mpv_command(mpv, cmd);
}

int MPlayer::setOsdLevel(int level)
{
	if (mpv == NULL)
		return -1;
	int64_t val = level;
	if (mpv_set_property(mpv, "osd-level", MPV_FORMAT_INT64, &val) < 0) {
		LOG("failed to set mpv osd level\n");
		return -2;
	}
	return 0;
}

int MPlayer::changeVolume(int delta)
{
	if (mpv == NULL)
		return -1;

	if (cfg.softVolLevel + delta < 0 || cfg.softVolLevel + delta > cfg.softVolMax)
		return 0;
	cfg.softVolLevel += delta;

	int64_t val = cfg.softVolLevel;
	if (mpv_set_property(mpv, "volume", MPV_FORMAT_INT64, &val) < 0) {
		LOG("failed to set mpv volume\n");
		return -2;
	}
	return 0;
}

int MPlayer::changeVolumeAbs(int val)
{
	// keep level also if mpv is not created yet (volume changed before first playback)
	cfg.softVolLevel = val;
	if (mpv == NULL)
		return -1;

	AnsiString msg;
	int64_t val64 = cfg.softVolLevel;
	if (mpv_set_property(mpv, "volume", MPV_FORMAT_INT64, &val64) < 0) {
		LOG("failed to set mpv volume\n");
		return -2;
	}
	return 0;
}

int MPlayer::osdShowText(AnsiString text, int duration)
{
	if (mpv == NULL)
		return -1;

	AnsiString durationStr = duration;
	const char* cmd[] = { "show-text", text.c_str(), durationStr.c_str(), "0", NULL };
	return mpv_command(mpv, cmd);
}

int MPlayer::setSubVisibility(bool state)
{
	if (mpv == NULL)
		return -1;
	int val = state ? 1 : 0;
	if (mpv_set_property(mpv, "sub-visibility", MPV_FORMAT_FLAG, &val) < 0) {
		LOG("failed to set mpv sub-visibility\n");
		return -1;
	}
	return 0;
}

int MPlayer::stop(bool useCallback)
{
	if (mpv == NULL)
		return -1;
	if (fileStarted == false)
	{
		LOG("stop: file not started\n");
		return -1;
	}
	LOG("Stopping\n");
	useStopCallback = useCallback;
	const char *cmd[] = { "stop", NULL };
	int status = mpv_command(mpv, cmd);
	int cnt = 0;
	while (fileStarted)
	{
		Application->ProcessMessages();
		Sleep(20);
		if (++cnt > 500)
		{
			LOG("Timed out stopping...\n");
			return -3;
		}
	}
	return status;
}

void __fastcall MPlayer::timerTimer(TObject *Sender)
{
    while (mpv) {
        const mpv_event *e = mpv_wait_event(mpv, 0);
        if (e->event_id == MPV_EVENT_NONE)
            break;
        onMpvEvent(*e);
    }
}

void MPlayer::onMpvEvent(const mpv_event &e)
{
	if (e.event_id != MPV_EVENT_LOG_MESSAGE && e.event_id != MPV_EVENT_PROPERTY_CHANGE)
	{
		LOG("Event: id = %d (%s)\n", static_cast<int>(e.event_id), mpv_event_name(e.event_id));
	}
	switch (e.event_id)
	{
	case MPV_EVENT_LOG_MESSAGE: {
		const mpv_event_log_message *msg = (const mpv_event_log_message *)e.data;
		LOG("%s", msg->text);
		break;
	}
	case MPV_EVENT_PROPERTY_CHANGE: {
		const mpv_event_property *prop = (mpv_event_property *)e.data;
		if (strcmp(prop->name, "time-pos") &&
			strcmp(prop->name, "video-bitrate") &&
			strcmp(prop->name, "audio-bitrate") &&
			strcmp(prop->name, "volume")
			) {
			LOG("Event: id = %d (%s: %s)\n", static_cast<int>(e.event_id), mpv_event_name(e.event_id), prop->name);
		}
        if (strcmp(prop->name, "media-title") == 0) {
            char *data = NULL;
			if (mpv_get_property(mpv, prop->name, MPV_FORMAT_OSD_STRING, &data) < 0) {
				//SetTitle("mpv");
			} else {
			#if 0
				wxString title = wxString::FromUTF8(data);
				if (!title.IsEmpty())
					title += " - ";
				title += "mpv";
				SetTitle(title);
			#endif
				mpv_free(data);
            }
		} else if (strcmp(prop->name, "video-bitrate") == 0) {
			double data = 0;
			if (mpv_get_property(mpv, prop->name, MPV_FORMAT_DOUBLE, &data) == 0) {
				if (mediaInfo.videoBitrateKnown == false) {
					mediaInfo.videoBitrateKnown = true;
				}
				//LOG("Video: %d bps", static_cast<int>(data));
				mediaInfo.videoBitrate = static_cast<int>(data);
				if (this->callbackMediaInfoUpdate)
				{
					callbackMediaInfoUpdate();
				}
			}
		} else if (strcmp(prop->name, "audio-bitrate") == 0) {
			double data = 0;
			if (mpv_get_property(mpv, prop->name, MPV_FORMAT_DOUBLE, &data) == 0) {
				if (mediaInfo.audioBitrateKnown == false) {
					mediaInfo.audioBitrateKnown = true;
				}
				//LOG("Audio: %d bps", static_cast<int>(data));
				mediaInfo.audioBitrate = static_cast<int>(data);
				if (this->callbackMediaInfoUpdate)
				{
					callbackMediaInfoUpdate();
				}
			}
		} else if (strcmp(prop->name, "duration") == 0) {
			double data = 0;
			if (mpv_get_property(mpv, prop->name, MPV_FORMAT_DOUBLE, &data) == 0) {
				if (data > 0.0001) {
					fileLength = data;
					fileLengthValid = true;
					if (this->callbackMediaInfoUpdate)
					{
						callbackMediaInfoUpdate();
					}
				} else {
					fileLengthValid = false;
				}
			}
		} else if (strcmp(prop->name, "time-pos") == 0) {
			double data = 0;
			if (mpv_get_property(mpv, prop->name, MPV_FORMAT_DOUBLE, &data) == 0) {
				filePosition = data;
				filePositionValid = true;
				if (skipOutroLength > 0 && fileLengthValid && !outroSkipRequested) {
					if (filePosition + skipOutroLength >= fileLength) {
                        LOG("Skipping outro\n");
						// non-blocking: blocking stop() would process events recursively from inside event handler;
						// END_FILE with outroSkipRequested set starts next file
						outroSkipRequested = true;
						const char *cmd[] = { "stop", NULL };
						mpv_command(mpv, cmd);
					}
				}
			}
		} else if (strcmp(prop->name, "volume") == 0) {
			double data = 0;
			if (mpv_get_property(mpv, prop->name, MPV_FORMAT_DOUBLE, &data) == 0) {
				LOG("volume = %d\n", static_cast<int>(data));
			}
		} else if (strcmp(prop->name, "pause") == 0) {
			bool state = (bool)*(unsigned*)prop->data;
			LOG("pause state changed to %s\n", state?"true":"false");
		}
        break;
	}
	case MPV_EVENT_START_FILE:
		break;
	case MPV_EVENT_FILE_LOADED:
		fileStarted = true;
		if (absoluteSeekRequested > 0) {
			seekAbsolute(absoluteSeekRequested);
		}
		break;
	case MPV_EVENT_END_FILE: {
		fileStarted = false;
		// go to next file only if file ended by itself (or outro was skipped), not if it was stopped
		// or replaced by another file (e.g. quick Next/Prev while previous file was still loading)
		bool naturalEnd = outroSkipRequested;
		const mpv_event_end_file *ef = static_cast<const mpv_event_end_file*>(e.data);
		if (ef && (ef->reason == MPV_END_FILE_REASON_EOF || ef->reason == MPV_END_FILE_REASON_ERROR))
			naturalEnd = true;
		outroSkipRequested = false;
		if (callbackStopPlaying && useStopCallback && naturalEnd)
			callbackStopPlaying();
		break;
	}
    case MPV_EVENT_SHUTDOWN:
        mpvDestroy();
        break;
    default:
        break;
	}
}

int MPlayer::mpvCreate(void)
{
	mpvDestroy();
	
	mpv = mpv_create();
	if (!mpv) {
		LOG("failed to create mpv instance\n");
		return -1;
	}

	mpv_request_log_messages(mpv, "info");	

	int64_t wid = reinterpret_cast<int64_t>(parent);
	if (mpv_set_property(mpv, "wid", MPV_FORMAT_INT64, &wid) < 0) {
		LOG("failed to set mpv wid\n");
		mpvDestroy();
		return -2;
	}

	if (mpv_initialize(mpv) < 0) {
		LOG("failed to initialize mpv\n");
		mpvDestroy();
		return -3;
	}

	{
		int64_t val = 1;
		if (mpv_set_property(mpv, "osd-level", MPV_FORMAT_INT64, &val) < 0) {
			LOG("failed to set mpv osd level\n");
			return -2;
		}
	}

	{
		int val = 1;
		if (mpv_set_property(mpv, "osd-bar", MPV_FORMAT_FLAG, &val) < 0) {
			LOG("failed to set mpv osd-bar\n");
		} else {
        	LOG("mpv osd-bar enabled\n");
		}
	}
#if 0
	{
        // subtitle track id
		int val = 1;
		if (mpv_set_property(mpv, "sid", MPV_FORMAT_INT64, &val) < 0) {
			LOG("failed to set mpv sid\n");
		} else {
			LOG("mpv sid set\n");
		}
	}
#endif

	mpv_observe_property(mpv, 0, "media-title", MPV_FORMAT_NONE);
	mpv_observe_property(mpv, 0, "video-bitrate", MPV_FORMAT_DOUBLE);
	mpv_observe_property(mpv, 0, "audio-bitrate", MPV_FORMAT_DOUBLE);
	mpv_observe_property(mpv, 0, "duration", MPV_FORMAT_DOUBLE);
	mpv_observe_property(mpv, 0, "time-pos", MPV_FORMAT_DOUBLE);
	//mpv_observe_property(mpv, 0, "volume", MPV_FORMAT_DOUBLE);
    mpv_observe_property(mpv, 0, "pause", MPV_FORMAT_FLAG);	

    applyConfiguration();

	return 0;
}

void MPlayer::mpvDestroy(void)
{
	if (mpv) {
		mpv_terminate_destroy(mpv);
		mpv = NULL;
	}
}

void MPlayer::applyConfiguration(void)
{
	if (mpv == NULL)
		return;

	{
		int64_t val = cfg.softVolMax;
		if (mpv_set_property(mpv, "volume-max", MPV_FORMAT_INT64, &val) < 0) {
			LOG("failed to set mpv volume-max\n");
		} else {
			LOG("mpv volume-max set to %d\n", cfg.softVolMax);
		}
	}

	changeVolumeAbs(cfg.softVolLevel);

	{
		AnsiString color;
		color.sprintf("#%02X%02X%02X", cfg.backgroundColor & 0xFF, (cfg.backgroundColor >> 8) & 0xFF, (cfg.backgroundColor >> 16) & 0xFF);
		// "background-color" since mpv 0.38, "background" in older versions
		if (setProperty("background-color", color) != 0)
		{
			setProperty("background", color);
		}
	}


}

AnsiString MPlayer::getApiVersion(void)
{
	unsigned long v = mpv_client_api_version();
	unsigned int major = v >> 16;
	unsigned int minor = v & 0xFFFF;
    AnsiString str;
	str.sprintf("%u.%u", major, minor);
	return str;
}

int MPlayer::setProperty(AnsiString name, AnsiString value)
{
	if (mpv == NULL)
		return -1;
	const char* val = value.c_str();
	if (mpv_set_property(mpv, name.c_str(), MPV_FORMAT_STRING, &val) < 0) {
		LOG("failed to set mpv %s to %s\n", name.c_str(), val);
		return -1;
	} else {
		LOG("mpv property %s set to %s\n", name.c_str(), val);
		return 0;
	}
}
