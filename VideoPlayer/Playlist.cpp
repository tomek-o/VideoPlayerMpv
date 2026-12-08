//---------------------------------------------------------------------------


#pragma hdrstop

#include "Playlist.h"
#include "logging/Log.h"
#include "common\Utilities.h"
#include <algorithm>
#include <exception>
#include <fstream>
#include <json/json.h>

#include <SysUtils.hpp>

//---------------------------------------------------------------------------

#pragma package(smart_init)

namespace
{

int getFileDetails(char* fileName, uint64_t& usize, AnsiString& timeStamp) {
	usize = 0;
	timeStamp = "";

	/* Gets the size of the file passed in fileName */
	HANDLE hFile = CreateFile(fileName, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return -1;
	}

	LARGE_INTEGER size;
	if (!GetFileSizeEx(hFile, &size)) {
		LOG("Failed to read file size for %s\n", fileName);
	} else {
		usize = size.QuadPart;
	}

	FILETIME ftCreate, ftAccess, ftWrite;
	if (!GetFileTime(hFile, &ftCreate, &ftAccess, &ftWrite))
	{
		LOG("Failed to retrieve time stamps for %s\n", fileName);
	}
	else
	{
		SYSTEMTIME st;
		FILETIME ftLocal = ftWrite;
		FileTimeToLocalFileTime( &ftWrite, &ftLocal );	// input and output must be different objects
		FileTimeToSystemTime( &ftLocal, &st );
		timeStamp.sprintf("%04d.%02d.%02d %02d:%02d:%02d",
			st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond
			);
	}

	CloseHandle(hFile);
	return 0;
}

}

Playlist::Playlist(void):
	position(-1),
	filePosition(-1),
	modified(false)
{

}

int Playlist::loadFromFile(AnsiString fileName)
{
	Json::Value root;   // will contains the root value after parsing.
	Json::Reader reader;

    LOG("Loading %s...\n", fileName.c_str());

	try
	{
		std::ifstream ifs(fileName.c_str());
		std::string strConfig((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
		ifs.close();
		bool parsingSuccessful = reader.parse( strConfig, root );
		if ( !parsingSuccessful )
		{
			return 2;
		}
	}
	catch(...)
	{
		return 1;
	}

	const Json::Value& jPlaylist = root["playlist"];

	const Json::Value& jEntries = jPlaylist["entries"];
	entries.clear();
	if (jEntries.type() == Json::arrayValue)
	{
		LOG("    %u entries\n", jEntries.size());
		for (unsigned int i=0; i<jEntries.size(); i++)
		{
			const Json::Value& jv = jEntries[i];
			PlaylistEntry entry;
			try
			{
				entry.fromJson(jv);
			}
			catch (const std::exception &e)
			{
				LOG("Skipping invalid playlist entry %u: %s\n", i, e.what());
				continue;
			}
			if (entry.isValid())
			{
				entries.push_back(entry);
			}
		}
	}

	jPlaylist.getAString("filterText", filterText);

	filter(filterText);

	try
	{
		jPlaylist.getIntInRange("position", position, -1, 1000000000);
	}
	catch (const std::exception &e)
	{
		// jsoncpp helpers still throw on values of wrong type (e.g. string instead of number)
		LOG("Invalid playlist position: %s\n", e.what());
		position = -1;
	}
	if (position < 0 || position >= static_cast<int>(filteredEntries.size()))
	{
		position = -1;
		if (!filteredEntries.empty())
			position = 0;
	}
	else
	{
		try
		{
			jPlaylist.getDouble("filePosition", filePosition);
			if (filePosition >= 0)
			{
				// file name stored explicitly - not affected by filter/sorting/path conversion;
				// position is index in filtered list (older playlists)
				fileWithPosition = filteredEntries[position].entry.fileName;
				jPlaylist.getAString("fileWithPosition", fileWithPosition);
				LOG("    last file id = %d, last position: %f s\n", position, filePosition);
			}
		}
		catch (const std::exception &e)
		{
			LOG("Invalid playlist file position: %s\n", e.what());
			filePosition = -1;
			fileWithPosition = "";
		}
	}

	return 0;
}

int Playlist::saveToFile(AnsiString fileName)
{
	if (!modified)
	{
		return 0;
	}
	LOG("Saving %s (modified)\n", fileName.c_str());	

	Json::Value root;
	Json::StyledWriter writer("\t");

	Json::Value &jPlaylist = root["playlist"];

	Json::Value &jEntries = jPlaylist["entries"];
	jEntries.resize(0);
	for (unsigned int i=0; i<entries.size(); i++)
	{
		Json::Value &jEntry = jEntries.append(Json::Value(Json::objectValue));
		const PlaylistEntry &entry = entries[i];
		entry.toJson(jEntry);
	}

	jPlaylist["position"] = position;
	jPlaylist["filePosition"] = filePosition;
	jPlaylist["fileWithPosition"] = fileWithPosition;
	jPlaylist["filterText"] = filterText;

	std::string outputConfig = writer.write( root );

	if (!WriteFileAtomic(fileName, outputConfig))
	{
		LOG("Failed to save %s\n", fileName.c_str());
		return 1;	// keep modified flag, so the next save attempt retries
	}

	modified = false;
	return 0;
}

void Playlist::setPosition(int position) {
	if (this->position != position)
	{
		this->position = position;
		modified = true;
	}
}

double Playlist::getFilePos(AnsiString file) const {
	if (file == fileWithPosition)
	{
		return filePosition;
	}
	else
	{
    	return 0.0;
	}
}

void Playlist::setFilePos(unsigned int id, double position)
{
	fileWithPosition = entries[id].fileName;
	filePosition = position;
	if (position > entries[id].playbackProgress)
	{
		entries[id].playbackProgress = position;
		filter(filterText);
	}
	modified = true;
}

void Playlist::setFileSoftVol(unsigned int id, unsigned int filteredId, int val)
{
	entries[id].softVolLevel = val;
	if (filteredId < filteredEntries.size())
		filteredEntries[filteredId].entry.softVolLevel = val;
	modified = true;
}

void Playlist::add(const std::vector<AnsiString>& fileNames)
{
#if 0
	std::vector<PlaylistEntry>::const_iterator iter;
	// skipping duplicates
	for (iter = entries.begin(); iter != entries.end(); ++iter)
	{
		const PlaylistEntry& entry = *iter;
		if (entry.fileName == fileName)
		{
			return;
		}
	}
#endif
	for (unsigned int i=0; i<fileNames.size(); i++)
	{
		PlaylistEntry newEntry;
		const AnsiString& fileName = fileNames[i];
		newEntry.fileName = fileName;
		getFileDetails(getFullPath(fileName).c_str(), newEntry.size, newEntry.timeStamp);

		entries.push_back(newEntry);
	}
	filter(filterText);
	modified = true;
}

int Playlist::fileReplaced(const AnsiString &oldFullPath, const AnsiString &newFullPath)
{
	int count = 0;
	AnsiString newExt = ExtractFileExt(newFullPath);
	for (unsigned int i=0; i<entries.size(); i++)
	{
		PlaylistEntry& entry = entries[i];
		if (entry.fileName == "")
			continue;
		// toAbsolute() instead of getFullPath(): the old file no longer exists, so getFullPath() would not resolve relative path
		if (!SameFileName(toAbsolute(entry.fileName), oldFullPath) &&
			!SameFileName(getFullPath(entry.fileName), oldFullPath))
			continue;
		AnsiString oldName = entry.fileName;
		if (!SameText(ExtractFileExt(oldName), newExt))
		{
			entry.fileName = ChangeFileExt(oldName, newExt);
		}
		if (fileWithPosition == oldName)
		{
			fileWithPosition = entry.fileName;
		}
		getFileDetails(getFullPath(entry.fileName).c_str(), entry.size, entry.timeStamp);
		entry.length = -1.0;
		entry.bitrateVideoMin = entry.bitrateVideoMax = PlaylistEntry::BITRATE_DEFAULT;
		entry.bitrateAudioMin = entry.bitrateAudioMax = PlaylistEntry::BITRATE_DEFAULT;
		count++;
	}
	if (count)
	{
		filter(filterText);
		modified = true;
	}
	return count;
}

void Playlist::addEntries(const std::vector<PlaylistEntry>& newEntries)
{
	entries.insert(entries.end(), newEntries.begin(), newEntries.end());
	filter(filterText);
	modified = true;
}

void Playlist::addUrl(AnsiString url, AnsiString name)
{
	PlaylistEntry newEntry;
	newEntry.url = url;
	newEntry.name = name;
	entries.push_back(newEntry);
	filter(filterText);
	modified = true;
}

void Playlist::updateUrl(unsigned int id, AnsiString url, AnsiString name)
{
	PlaylistEntry& entry = entries[id];
	entry.url = url;
	entry.name = name;
	filter(filterText);
	modified = true;
}

void Playlist::remove(const std::set<unsigned int>& ids)
{
	std::vector<PlaylistEntry> newEntries;

	for (unsigned int i=0; i<entries.size(); i++)
	{
		if (ids.find(i) == ids.end())
		{
			newEntries.push_back(entries[i]);
		}
	}

	entries = newEntries;
	filter(filterText);
	modified = true;
}

void Playlist::removeWithFiles(const std::set<unsigned int>& ids)
{
	std::vector<PlaylistEntry> newEntries;

	for (unsigned int i=0; i<entries.size(); i++)
	{
		PlaylistEntry& entry = entries[i];
		if (ids.find(i) == ids.end())
		{
			newEntries.push_back(entry);
		}
		else
		{
			if (entry.fileName == "")
			{
				// URL entry - no file to delete, just remove from the list
				LOG("Removed URL entry %s\n", entry.url.c_str());
			}
			else if (DeleteFile(getFileOpPath(entry.fileName)) == false)
			{
				LOG("Failed to delete %s\n", entry.fileName.c_str());
				newEntries.push_back(entry);
			}
			else
			{
            	LOG("Deleted %s\n", entry.fileName.c_str());
			}
		}
	}

	entries = newEntries;
	filter(filterText);
	modified = true;
}

void Playlist::removeDuplicates(void)
{
	std::set<AnsiString> filenames;
	std::vector<PlaylistEntry> newEntries;
	for (unsigned int i=0; i<entries.size(); i++)
	{
		const PlaylistEntry& entry = entries[i];
		AnsiString key = duplicateKey(entry);
		if (filenames.find(key) == filenames.end())
		{
			filenames.insert(key);
			newEntries.push_back(entry);
		}
	}
	entries = newEntries;
	filter(filterText);
	modified = true;
}

void Playlist::removeMissingFiles(void)
{
	std::vector<PlaylistEntry> newEntries;
	for (unsigned int i=0; i<entries.size(); i++)
	{
		const PlaylistEntry& entry = entries[i];
		if (entry.fileName == "" || FileExists(getFullPath(entry.fileName)))
		{
			newEntries.push_back(entry);
		}
	}
	entries = newEntries;
	filter(filterText);
	modified = true;
}

bool Playlist::isAbsolutePath(const AnsiString &path)
{
	if (path.Length() >= 2 && path[2] == ':')	// drive letter
		return true;
	if (path.Length() >= 1 && (path[1] == '\\' || path[1] == '/'))	// UNC or root of current drive
		return true;
	if (path.Pos("://") > 0)	// URL
		return true;
	return false;
}

AnsiString Playlist::toAbsolute(const AnsiString &path) const
{
	if (path == "" || baseDir == "" || isAbsolutePath(path))
		return path;
	return ExpandFileName(IncludeTrailingPathDelimiter(baseDir) + path);
}

AnsiString Playlist::duplicateKey(const PlaylistEntry &entry) const
{
	if (entry.fileName == "")
		return "URL:" + entry.url;
	return "FILE:" + UpperCase(ExpandFileName(getFullPath(entry.fileName)));
}

AnsiString Playlist::getFileOpPath(const AnsiString &path) const
{
	AnsiString full = getFullPath(path);
	if (!isAbsolutePath(full))
		full = toAbsolute(full);
	return full;
}

AnsiString Playlist::getFullPath(const AnsiString &path) const
{
	AnsiString full = toAbsolute(path);
	if (full != path && (FileExists(full) || DirectoryExists(full)))
		return full;
	return path;
}

int Playlist::makePathsRelative(const std::set<unsigned int>& ids)
{
	if (baseDir == "")
		return 0;
	int count = 0;
	for (std::set<unsigned int>::const_iterator iter = ids.begin(); iter != ids.end(); ++iter)
	{
		PlaylistEntry &entry = entries[*iter];
		if (entry.fileName == "" || !isAbsolutePath(entry.fileName))
			continue;
		// file on other drive stays absolute
		AnsiString rel = ExtractRelativePath(IncludeTrailingPathDelimiter(baseDir), entry.fileName);
		if (rel != entry.fileName && !isAbsolutePath(rel))
		{
			if (fileWithPosition == entry.fileName)
				fileWithPosition = rel;
			entry.fileName = rel;
			count++;
		}
	}
	if (count)
	{
		filter(filterText);
		modified = true;
	}
	return count;
}

int Playlist::makePathsAbsolute(const std::set<unsigned int>& ids)
{
	int count = 0;
	for (std::set<unsigned int>::const_iterator iter = ids.begin(); iter != ids.end(); ++iter)
	{
		PlaylistEntry &entry = entries[*iter];
		AnsiString abs = toAbsolute(entry.fileName);
		if (abs != entry.fileName)
		{
			if (fileWithPosition == entry.fileName)
				fileWithPosition = abs;
			entry.fileName = abs;
			count++;
		}
	}
	if (count)
	{
		filter(filterText);
		modified = true;
	}
	return count;
}

int Playlist::rename(unsigned int id, AnsiString newFileName)
{
	PlaylistEntry& entry = entries[id];
	if (RenameFile(getFileOpPath(entry.fileName), toAbsolute(newFileName)) == false)
	{
		return -1;
	}
	if (fileWithPosition == entry.fileName)
		fileWithPosition = newFileName;
	entry.fileName = newFileName;
	filter(filterText);
	modified = true;
	return 0;
}

int Playlist::setMplayerExtraParams(unsigned int id, AnsiString params)
{
	PlaylistEntry& entry = entries[id];
	entry.mplayerExtraParams = params;
	filter(filterText);
	modified = true;
	return 0;
}

int Playlist::findByName(AnsiString fileName)
{
	for (unsigned int i=0; i<entries.size(); i++)
	{
		// entry might be stored as relative path
		if (entries[i].fileName == fileName || getFullPath(entries[i].fileName) == fileName)
			return i;
	}
	return -1;
}

void Playlist::filter(AnsiString text)
{
	if (filterText != text)
	{
		modified = true;
	}
	filteredEntries.clear();
	filterText = text;
	std::vector<PlaylistEntry>::const_iterator iter;
	bool empty = (text == "");
	AnsiString needle = UpperCase(filterText);
	for (unsigned int i=0; i<entries.size(); i++)
	{
		const PlaylistEntry& entry = entries[i];
		if (empty
			|| UpperCase(ExtractFileName(entry.fileName)).Pos(needle) > 0
			|| UpperCase(ExtractFileName(entry.url)).Pos(needle) > 0
			|| UpperCase(ExtractFileName(entry.name)).Pos(needle) > 0
			)
		{
			FilteredPlaylistEntry fpe;
			fpe.entry = entry;
			fpe.id = i;
			filteredEntries.push_back(fpe);
		}
	}
}

namespace
{

bool compareFileNameAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return UpperCase(e1.fileName).AnsiCompare(UpperCase(e2.fileName)) > 0;
}

bool compareFileNameDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return UpperCase(e1.fileName).AnsiCompare(UpperCase(e2.fileName)) < 0;
}

bool compareSizeAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.size > e2.size;
}

bool compareSizeDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.size < e2.size;
}

bool compareTimeStampAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return UpperCase(e1.timeStamp).AnsiCompare(UpperCase(e2.timeStamp)) > 0;
}

bool compareTimeStampDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return UpperCase(e1.timeStamp).AnsiCompare(UpperCase(e2.timeStamp)) < 0;
}

bool compareMarkAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.mark > e2.mark;
}

bool compareMarkDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.mark < e2.mark;
}

bool compareLengthAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.length > e2.length;
}

bool compareLengthDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.length < e2.length;
}

bool compareBitrateVideoAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.bitrateVideoMax > e2.bitrateVideoMax;
}

bool compareBitrateVideoDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.bitrateVideoMax < e2.bitrateVideoMax;
}

bool compareBitrateAudioAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.bitrateAudioMax > e2.bitrateAudioMax;
}

bool compareBitrateAudioDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	return e1.bitrateAudioMax < e2.bitrateAudioMax;
}

bool comparePlaybackProgressAsc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	double p1;
	double p2;
	if (e1.length > 0) {
		p1 = 100.0 * e1.playbackProgress / e1.length;
	} else {
		p1 = -1;
	}
	if (e2.length > 0) {
		p2 = 100.0 * e2.playbackProgress / e2.length;
	} else {
		p2 = -1;
	}
	return static_cast<int>(p1 + 0.5) > static_cast<int>(p2 + 0.5);
}

bool comparePlaybackProgressDesc(const PlaylistEntry& e1, const PlaylistEntry& e2)
{
	double p1;
	double p2;
	if (e1.length > 0) {
		p1 = 100.0 * e1.playbackProgress / e1.length;
	} else {
		p1 = -1;
	}
	if (e2.length > 0) {
		p2 = 100.0 * e2.playbackProgress / e2.length;
	} else {
		p2 = -1;
	}
	return static_cast<int>(p1 + 0.5) < static_cast<int>(p2 + 0.5);
}

}

int Playlist::sort(enum SortType type, bool ascending)
{
#pragma warn -8091	// incorrectly issued by BDS2006

	switch(type)
	{
	case SortRandom:
		std::random_shuffle(entries.begin(), entries.end());
		break;
	case SortByFileName:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), compareFileNameAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), compareFileNameDesc);
		break;
	case SortBySize:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), compareSizeAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), compareSizeDesc);
		break;
	case SortByTimeStamp:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), compareTimeStampAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), compareTimeStampDesc);
		break;
	case SortByMark:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), compareMarkAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), compareMarkDesc);
		break;
	case SortByLength:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), compareLengthAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), compareLengthDesc);
		break;
	case SortByBitrateVideo:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), compareBitrateVideoAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), compareBitrateVideoDesc);
		break;
	case SortByBitrateAudio:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), compareBitrateAudioAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), compareBitrateAudioDesc);
		break;
	case SortByPlaybackProgress:
		if (ascending)
			std::stable_sort(entries.begin(), entries.end(), comparePlaybackProgressAsc);
		else
			std::stable_sort(entries.begin(), entries.end(), comparePlaybackProgressDesc);
		break;
	default:
		return -1;
	}
	filter(filterText);
	modified = true;
	return 0;
}

void Playlist::markSet(unsigned int id)
{
	PlaylistEntry& entry = entries[id];
	entry.mark = true;
	filter(filterText);
	modified = true;
}

void Playlist::markClear(unsigned int id)
{
	PlaylistEntry& entry = entries[id];
	entry.mark = false;
	filter(filterText);	
	modified = true;
}

void Playlist::markDuplicatesBySize(void)
{
	// ignore duplicated list entries first
	std::set<AnsiString> filenames;
	std::vector<FilteredPlaylistEntry> nondupEntries;
	for (unsigned int i=0; i<entries.size(); i++)
	{
		const PlaylistEntry& entry = entries[i];
		// URL entries and files without known size (missing/not checked) cannot be compared by size
		if (entry.fileName == "" || entry.size == 0)
			continue;
		AnsiString key = duplicateKey(entry);
		if (filenames.find(key) == filenames.end())
		{
			filenames.insert(key);
			FilteredPlaylistEntry fe;
			fe.id = i;
			fe.entry = entry;
			nondupEntries.push_back(fe);
		}
	}

	std::map<uint64_t, unsigned int> sizes;
	for (unsigned int i=0; i<nondupEntries.size(); i++)
	{
		FilteredPlaylistEntry& fe = nondupEntries[i];
		std::map<uint64_t, unsigned int>::iterator iter = sizes.find(fe.entry.size);
		if (iter != sizes.end())
		{
			entries[fe.id].mark = true;
			PlaylistEntry& prevEntry = entries[iter->second];
			prevEntry.mark = true;
			modified = true;
		}
		else
		{
			sizes[fe.entry.size] = fe.id;
		}
	}
	if (modified)
	{
		filter(filterText);
	}
}

void Playlist::setLength(unsigned int id, double length)
{
	PlaylistEntry& entry = entries[id];
	if (entry.length != length)
	{
		entry.length = length;
		filter(filterText);
		modified = true;
	}
}

void Playlist::setBitrateVideo(unsigned int id, int val)
{
	PlaylistEntry& entry = entries[id];
	bool updated = false;
	if (entry.bitrateVideoMin == PlaylistEntry::BITRATE_DEFAULT ||
		entry.bitrateVideoMin > val)
	{
		entry.bitrateVideoMin = val;
		updated = true;
	}
	if (entry.bitrateVideoMax == PlaylistEntry::BITRATE_DEFAULT ||
		entry.bitrateVideoMax < val)
	{
		entry.bitrateVideoMax = val;
		updated = true;
	}
	if (updated)
	{
		filter(filterText);
		modified = true;
	}
}

void Playlist::setBitrateAudio(unsigned int id, int val)
{
	PlaylistEntry& entry = entries[id];
	bool updated = false;
	if (entry.bitrateAudioMin == PlaylistEntry::BITRATE_DEFAULT ||
		entry.bitrateAudioMin > val)
	{
		entry.bitrateAudioMin = val;
		updated = true;
	}
	if (entry.bitrateAudioMax == PlaylistEntry::BITRATE_DEFAULT ||
		entry.bitrateAudioMax < val)
	{
		entry.bitrateAudioMax = val;
		updated = true;
	}
	if (updated)
	{
		filter(filterText);
		modified = true;
	}
}

int Playlist::resetBitrateInfo(unsigned int id)
{
	PlaylistEntry& entry = entries[id];
	entry.bitrateVideoMin = PlaylistEntry::BITRATE_DEFAULT;
	entry.bitrateVideoMax = PlaylistEntry::BITRATE_DEFAULT;
	entry.bitrateAudioMin = PlaylistEntry::BITRATE_DEFAULT;
	entry.bitrateAudioMax = PlaylistEntry::BITRATE_DEFAULT;
	filter(filterText);
	modified = true;
	return 0;
}

void Playlist::setSkipIntroOutro(const std::set<unsigned int>& ids, unsigned int intro, unsigned int outro)
{
	for (unsigned int i=0; i<entries.size(); i++)
	{
		if (ids.find(i) != ids.end())
		{
			entries[i].skipIntroLength = intro;
			entries[i].skipOutroLength = outro;
		}
	}
	filter(filterText);
	modified = true;
}









