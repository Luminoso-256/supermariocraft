#ifndef NET_MINECRAFT_CLIENT__OptionsFile_H__
#define NET_MINECRAFT_CLIENT__OptionsFile_H__

class Minecraft;

//package net.minecraft.client;
#include <string>
#include <vector>
typedef std::vector<std::string> StringVector;
class OptionsFile
{
public:
	OptionsFile(Minecraft *minecraft);
    void save(const StringVector& settings);
	StringVector getOptionStrings();

private:
	Minecraft *minecraft;
	std::string getSettingsPath();
};

#endif /* NET_MINECRAFT_CLIENT__OptionsFile_H__ */
