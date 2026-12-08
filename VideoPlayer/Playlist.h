//---------------------------------------------------------------------------

#ifndef PlaylistH
#define PlaylistH
//---------------------------------------------------------------------------

#include "PlaylistEntry.h"
#include <System.hpp>
#include <vector>
#include <set>

struct FilteredPlaylistEntry
{
	unsigned int id;
	PlaylistEntry entry;
	FilteredPlaylistEntry(void):
		id(0xFFFFFFFF)
	{}
};

class Playlist
{
private:
	int position;
	AnsiString fileWithPosition;
	double filePosition;	// position inside file in seconds
	bool modified;
	std::vector<PlaylistEntry> entries;
	std::vector<FilteredPlaylistEntry> filteredEntries;
	AnsiString filterText;
	AnsiString baseDir;	///< directory of playlist file, base for relative paths
	AnsiString toAbsolute(const AnsiString &path) const;
	/// key for duplicate detection: normalized full path (case-insensitive) or URL
	AnsiString duplicateKey(const PlaylistEntry &entry) const;
	/// path for file operations (delete, rename) - never relative to process working directory when playlist directory is known
	AnsiString getFileOpPath(const AnsiString &path) const;
public:
	Playlist(void);
	int loadFromFile(AnsiString fileName);
	int saveToFile(AnsiString fileName);
	const std::vector<PlaylistEntry>& getEntries(void) const {
    	return entries;
	}
	const std::vector<FilteredPlaylistEntry>& getFilteredEntries(void) const {
    	return filteredEntries;
	}
	int getPosition(void) const {
		return position;
	}
	void setPosition(int position);
	double getFilePos(AnsiString file) const;
	void setFilePos(unsigned int id, double position);
	void setFileSoftVol(unsigned int id, unsigned int filteredId, int val);
	AnsiString getFilterText(void) const {
		return filterText;
	}
	const PlaylistEntry& getEntry(unsigned int id) {
    	return entries[id];
	}
	void add(const std::vector<AnsiString>& fileNames);
	void addEntries(const std::vector<PlaylistEntry>& newEntries);
	void remove(const std::set<unsigned int>& ids);
	int rename(unsigned int id, AnsiString newFileName);
	int setMplayerExtraParams(unsigned int id, AnsiString params);
	int findByName(AnsiString fileName);
	void removeWithFiles(const std::set<unsigned int>& ids);
	void filter(AnsiString text);
	void removeDuplicates(void);
	void removeMissingFiles(void);
	void setBaseDir(AnsiString dir) {
		baseDir = dir;
	}
	/** \brief Check if path is absolute (drive letter, UNC/root path or URL)
	*/
	static bool isAbsolutePath(const AnsiString &path);
	/** \brief Get path that can be used to access file
		Relative path is resolved against playlist directory if such file exists,
		otherwise path is returned unchanged.
	*/
	AnsiString getFullPath(const AnsiString &path) const;
	int makePathsRelative(const std::set<unsigned int>& ids);
	int makePathsAbsolute(const std::set<unsigned int>& ids);
	void markSet(unsigned int id);
	void markClear(unsigned int id);
	void markDuplicatesBySize(void);
	void setLength(unsigned int id, double length);
	void setBitrateVideo(unsigned int id, int val);
	void setBitrateAudio(unsigned int id, int val);
	int resetBitrateInfo(unsigned int id);
	/** \brief Invalidate cached data (size, time stamp, bitrates, length) of entries
		pointing to a file that was replaced on disk; entry file name gets new extension if needed.
		\return number of entries updated
	*/
	int fileReplaced(const AnsiString &oldFullPath, const AnsiString &newFullPath);
	void setSkipIntroOutro(const std::set<unsigned int>& ids, unsigned int intro, unsigned int outro);

	void addUrl(AnsiString url, AnsiString name);
	void updateUrl(unsigned int id, AnsiString url, AnsiString name);

	enum SortType {
		SortRandom = 0,
		SortByFileName,
		SortBySize,
		SortByTimeStamp,
		SortByMark,
		SortByLength,
		SortByBitrateVideo,
		SortByBitrateAudio,
		SortByPlaybackProgress,

		SortTypeLimiter
	};
	int sort(enum SortType type, bool ascending);
};

#endif
