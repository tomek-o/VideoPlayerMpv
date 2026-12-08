//---------------------------------------------------------------------------

#ifndef FfmpegConvertConfH
#define FfmpegConvertConfH
//---------------------------------------------------------------------------

#include <System.hpp>

namespace Json
{
	class Value;
}

struct FfmpegConvertConf
{
	enum VideoCodec
	{
		VIDEO_CODEC_X265 = 0,
		VIDEO_CODEC_X264,
		VIDEO_CODEC_COPY
	};

	enum AudioCodec
	{
		AUDIO_CODEC_COPY = 0,
		AUDIO_CODEC_AAC,
		AUDIO_CODEC_MP3
	};

	enum
	{
		VIDEO_PRESET_MIN = 0,
		VIDEO_PRESET_MAX = 8,		///< ultrafast ... veryslow
		VIDEO_PRESET_DEFAULT = 5	///< medium
	};

	enum
	{
		CRF_MIN = 0,
		CRF_MAX = 51,
		CRF_DEFAULT_X265 = 28,
		CRF_DEFAULT_X264 = 23
	};

	enum
	{
		AUDIO_BITRATE_MIN = 32,
		AUDIO_BITRATE_MAX = 512,
		AUDIO_BITRATE_DEFAULT = 128
	};

	AnsiString ffmpegPath;
	int videoCodec;			///< VideoCodec
	int videoCrf;
	int videoPreset;		///< index on preset list
	int videoScale;			///< target height in pixels, 0 = original
	int audioCodec;			///< AudioCodec
	int audioBitrate;		///< kbps
	AnsiString extraParams;		///< appended to ffmpeg command line, before output file
	bool replaceOriginal;		///< after successful conversion replace source file with the output

	bool operator==(const FfmpegConvertConf& right) const {
		if (ffmpegPath != right.ffmpegPath ||
			videoCodec != right.videoCodec ||
			videoCrf != right.videoCrf ||
			videoPreset != right.videoPreset ||
			videoScale != right.videoScale ||
			audioCodec != right.audioCodec ||
			audioBitrate != right.audioBitrate ||
			extraParams != right.extraParams ||
			replaceOriginal != right.replaceOriginal)
		{
			return false;
		}
		return true;
	}

	FfmpegConvertConf(void):
		ffmpegPath("ffmpeg.exe"),
		videoCodec(VIDEO_CODEC_X265),
		videoCrf(CRF_DEFAULT_X265),
		videoPreset(VIDEO_PRESET_DEFAULT),
		videoScale(0),
		audioCodec(AUDIO_CODEC_COPY),
		audioBitrate(AUDIO_BITRATE_DEFAULT),
		extraParams(""),
		replaceOriginal(false)
	{
	}

	void fromJson(const Json::Value &ffcJson);
	void toJson(Json::Value &ffcJson) const;
};


#endif
