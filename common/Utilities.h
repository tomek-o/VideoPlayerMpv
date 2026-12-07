//---------------------------------------------------------------------------

#ifndef UtilitiesH
#define UtilitiesH
//---------------------------------------------------------------------------

#include <System.hpp>
#include <string>

/** Get version (windows/resource based) of specified file
*/
AnsiString GetFileVer(AnsiString FileName);

void GetFileVer(AnsiString FileName, unsigned int &FileVersionMS, unsigned int &FileVersionLS);

int GetFileWriteTime(AnsiString name, FILETIME *ftWrite);

char* urlencode(char* buf, size_t blen, const char* s);

/** Replace fileName with content. Writes a temporary file first and then moves it over the
	target, so a failed or interrupted write leaves the previous file intact.
	@return false if any step failed
*/
bool WriteFileAtomic(AnsiString fileName, const std::string &content);


#endif
