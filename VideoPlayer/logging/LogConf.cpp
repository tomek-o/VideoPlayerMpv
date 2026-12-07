#pragma hdrstop

#include "LogConf.h"
#include <json/json.h>

#pragma package(smart_init)

namespace {

const char *const levelNames[LogConf::LEVEL_COUNT] = {"error", "warning", "info", "debug"};

void colorsFromJson(const Json::Value &jv, const char *key, unsigned int *colors)
{
	const Json::Value &jc = jv[key];
	for (int i=0; i<LogConf::LEVEL_COUNT; i++)
		jc.getUInt(levelNames[i], colors[i]);
}

void colorsToJson(Json::Value &jv, const char *key, const unsigned int *colors)
{
	Json::Value &jc = jv[key];
	for (int i=0; i<LogConf::LEVEL_COUNT; i++)
		jc[levelNames[i]] = colors[i];
}

bool sameColors(const unsigned int *a, const unsigned int *b)
{
	for (int i=0; i<LogConf::LEVEL_COUNT; i++)
		if (a[i] != b[i])
			return false;
	return true;
}

}

LogConf::LogConf(void):
	logToFile(false),
	flush(false),
	maxFileSize(DEF_MAX_FILE_SIZE),
	logRotate(DEF_LOGROTATE),
	maxUiLogLines(5000),
	windowWidth(630), windowHeight(400),
	showWindowAtStartup(false),
	viewMode(LOG_VIEW_TEXT),
	richBackground(0xFFFFFF),
	levelFilter((1u << LEVEL_COUNT) - 1),
	moreShown(false)
{
	consoleFont.name = "Courier New";
	// TColor values (BGR): error red, warning dark yellow, info black, debug gray
	const unsigned int defaultText[LEVEL_COUNT] = {0x0000C8, 0x0078A0, 0x000000, 0x808080};
	for (int i=0; i<LEVEL_COUNT; i++)
	{
		richColors[i] = defaultText[i];
		listTextColors[i] = defaultText[i];
		listBackgrounds[i] = 0xFFFFFF;
	}
}

void LogConf::fromJson(const Json::Value &jv)
{
	if (jv.type() != Json::objectValue)
		return;
	jv.getBool("logToFile", logToFile);
	jv.getBool("flush", flush);
	jv.getIntInRange("maxFileSize", maxFileSize, MIN_MAX_FILE_SIZE, MAX_MAX_FILE_SIZE);
	jv.getUIntInRange("maxUiLogLines", maxUiLogLines, MIN_MAX_UI_LOG_LINES, MAX_MAX_UI_LOG_LINES);
	jv.getUIntInRange("logRotate", logRotate, 0, MAX_LOGROTATE);
	jv.getUInt("windowWidth", windowWidth);
	jv.getUInt("windowHeight", windowHeight);
	jv.getBool("showWindowAtStartup", showWindowAtStartup);
	const Json::Value &jm = jv["viewMode"];
	if (jm.type() == Json::stringValue)
		viewMode = (jm.asString() == "List") ? LOG_VIEW_LIST : LOG_VIEW_TEXT;
	jv.getUInt("levelFilter", levelFilter);
	jv.getUInt("richBackground", richBackground);
	jv.getBool("moreShown", moreShown);
	colorsFromJson(jv, "richColors", richColors);
	colorsFromJson(jv, "listTextColors", listTextColors);
	colorsFromJson(jv, "listBackgrounds", listBackgrounds);
	consoleFont.fromJson(jv["consoleFont"]);
}

void LogConf::toJson(Json::Value &jv) const
{
	jv = Json::Value(Json::objectValue);
	jv["logToFile"] = logToFile;
	jv["flush"] = flush;
	jv["maxFileSize"] = maxFileSize;
	jv["maxUiLogLines"] = maxUiLogLines;
	jv["logRotate"] = logRotate;
	jv["windowWidth"] = windowWidth;
	jv["windowHeight"] = windowHeight;
	jv["showWindowAtStartup"] = showWindowAtStartup;
	jv["viewMode"] = (viewMode == LOG_VIEW_LIST) ? "List" : "Text";
	jv["levelFilter"] = levelFilter;
	jv["richBackground"] = richBackground;
	jv["moreShown"] = moreShown;
	colorsToJson(jv, "richColors", richColors);
	colorsToJson(jv, "listTextColors", listTextColors);
	colorsToJson(jv, "listBackgrounds", listBackgrounds);
	consoleFont.toJson(jv["consoleFont"]);
}

bool LogConf::operator==(const LogConf &right) const
{
	return (
		sameColors(richColors, right.richColors) &&
		sameColors(listTextColors, right.listTextColors) &&
		sameColors(listBackgrounds, right.listBackgrounds) &&
		logToFile == right.logToFile &&
		flush == right.flush &&
		maxFileSize == right.maxFileSize &&
		maxUiLogLines == right.maxUiLogLines &&
		logRotate == right.logRotate &&
		windowWidth == right.windowWidth &&
		windowHeight == right.windowHeight &&
		showWindowAtStartup == right.showWindowAtStartup &&
		viewMode == right.viewMode &&
		levelFilter == right.levelFilter &&
		richBackground == right.richBackground &&
		moreShown == right.moreShown &&
		consoleFont == right.consoleFont
	);
}
