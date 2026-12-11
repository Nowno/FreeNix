<p align="center">
  <img src="Assets/FreeNix.svg" alt="FreeNix logo" width="192"><br>
  <img src="Assets/FreeNixTitle.svg" alt="FreeNix" width="180">
</p>

<p align="center">
  Bypass VoIP restrictions without a proxy.
</p>

<p align="center">
  <a href="https://github.com/Nowno/FreeNix/releases"><img src="https://img.shields.io/github/downloads/Nowno/FreeNix/total?style=flat-square&color=F44336&logo=github&label=Downloads" alt="Downloads"></a>
  <img src="https://img.shields.io/badge/Platform-Windows-0078D4?style=flat-square" alt="Windows">
</p>

---

FreeNix enables unrestricted VoIP communication for Discord Phoenix, without requiring a proxy.

Similar to [DRover](https://github.com/hdrover/discord-drover), but exclusively implements Direct mode and supports Discord Phoenix.
Bypass VOIP restrictions without a proxy for Discord Phoenix (Discord's new rust client).
Similar to  [DRover](https://github.com/hdrover/discord-drover) except it only does Direct mode (and works on Discord Phoenix). 

Discord now only looks for its system DLLs in the system folder so we can't just swap a dll (i.e. formerly versions.dll) to load our code. By recycling some code I had (hence the overengineering) I made this work quickly in two parts:
1. "FreeNix.Agent" That runs all the time watching for Discord starts to inject our DLL
2. "FreeNix.Hook" That gets injected and hooks a winsock function. 

Agent takes **~1.5MB of memory** and **0% CPU** so having it run all the time should not be a problem for anyone. Because the way we monitor discord starts requires admin privileges (ETW instead of polling processes modules), I've also attached a .bat that installs the program as a task on startup to avoid needing to deal with a UAC dialogue every start up.

Instructions:
1. Build from source or [Download](https://github.com/Nowno/FreeNix/releases/tag/Release) 
2. Put `FreeNix.Agent.exe`, `FreeNix.Hook.dll`, and `install-autostart.bat` in the same directory (one that'll remain i.e. Documents/FreeNix)
3. Run `FreeNix.Agent.exe`
4. Restart Discord.
5. Run `install-autostart.bat` if you want to have it start automatically on startup.

Credits:

[DRover](https://github.com/hdrover/discord-drover) - Originally found the method; Used his tool for two years and saved money thanks to it, big thanks and much respect to him.

[MinHook](https://github.com/tsudakageyu/minhook) 
