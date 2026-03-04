#include "OptionsFile.h"
#include <stdio.h>
#include <string.h>
#include <sstream>

#include "Minecraft.h"

OptionsFile::OptionsFile(Minecraft *minecraft)
:	minecraft(minecraft)
{
}

std::string OptionsFile::getSettingsPath() {
	return (minecraft != NULL ? minecraft->externalStoragePath : "./") + "options.txt";
}

void OptionsFile::save(const StringVector& settings) {
	FILE* pFile = fopen(getSettingsPath().c_str(), "w");
	if(pFile != NULL) {
		for(StringVector::const_iterator it = settings.begin(); it != settings.end(); ++it) {
			fprintf(pFile, "%s\n", it->c_str());
		}
		fclose(pFile);
	}
}

StringVector OptionsFile::getOptionStrings() {
	StringVector returnVector;
	FILE *stream = fopen(getSettingsPath().c_str(), "r");
	char line[128];
	if (stream != NULL) {
		while (fgets(line, 0x80, stream) != NULL) {
			size_t sVar1 = strlen(line);
			if (2 < sVar1) {
				std::stringstream string_stream(line);
				while (true) {
					std::string data;
					std::getline(string_stream, data, ':');
					int iVar2 = data.find_last_not_of(" \n\r\t");
					data.erase(iVar2 + 1);
					if (data.length() == 0) {
						break;
					}
					returnVector.push_back(data);
				}
			}
		}
		fclose(stream);
	}
	return returnVector;
}
