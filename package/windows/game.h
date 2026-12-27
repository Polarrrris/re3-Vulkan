// What is special about this game in play.exe: pc/play.cpp of https://github.com/Polarrrris/PortMaster-Ports
static const wchar_t TITLE[] = L"GTA III", DISC[] = L"GTA III, American version (SLUS-20062)";
static const char DISC_ID[] = "SLUS_200.62";
static const uint64_t FILES_MB = 900;
static const wchar_t *const NEEDS[] = { L"data/gta3.dat", L"models/gta3.img" };
static const std::vector<std::wstring> IMPORT = { L"gamefiles" };
static bool prepare() { return (fromDisc() || addFiles()) && addSettings(gFolder / L"game/re3.ini", L"re3.ini.default", "\nFrameLimiter="); }
static HANDLE
play()
{
	SetEnvironmentVariableW(L"RW_VK_CACHE_DIR", (gFolder / L"cache").c_str());
	return start(L"re3.exe", {}, L"log.txt", gFolder / L"game");
}
