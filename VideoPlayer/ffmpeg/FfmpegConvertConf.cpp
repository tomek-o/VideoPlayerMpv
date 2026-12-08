//---------------------------------------------------------------------------

#pragma hdrstop

#include "FfmpegConvertConf.h"
#include <json/json.h>

//---------------------------------------------------------------------------

#pragma package(smart_init)
//---------------------------------------------------------------------------

void FfmpegConvertConf::fromJson(const Json::Value &ffcJson)
{
	ffcJson.getAString("ffmpegPath", ffmpegPath);
	ffcJson.getIntInRange("videoCodec", videoCodec, VIDEO_CODEC_X265, VIDEO_CODEC_COPY);
	ffcJson.getIntInRange("videoCrf", videoCrf, CRF_MIN, CRF_MAX);
	ffcJson.getIntInRange("videoPreset", videoPreset, VIDEO_PRESET_MIN, VIDEO_PRESET_MAX);
	ffcJson.getIntInRange("videoScale", videoScale, 0, 2160);
	ffcJson.getIntInRange("audioCodec", audioCodec, AUDIO_CODEC_COPY, AUDIO_CODEC_MP3);
	ffcJson.getIntInRange("audioBitrate", audioBitrate, AUDIO_BITRATE_MIN, AUDIO_BITRATE_MAX);
	ffcJson.getAString("extraParams", extraParams);
	ffcJson.getBool("replaceOriginal", replaceOriginal);
}
//---------------------------------------------------------------------------

void FfmpegConvertConf::toJson(Json::Value &ffcJson) const
{
	ffcJson["ffmpegPath"] = ffmpegPath;
	ffcJson["videoCodec"] = videoCodec;
	ffcJson["videoCrf"] = videoCrf;
	ffcJson["videoPreset"] = videoPreset;
	ffcJson["videoScale"] = videoScale;
	ffcJson["audioCodec"] = audioCodec;
	ffcJson["audioBitrate"] = audioBitrate;
	ffcJson["extraParams"] = extraParams;
	ffcJson["replaceOriginal"] = replaceOriginal;
}
//---------------------------------------------------------------------------
