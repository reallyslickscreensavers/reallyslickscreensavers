# Really Slick Screensavers

It is a package of some neat screensavers that were done by **Terence M. Welsh** ([http://www.reallyslick.com](http://www.reallyslick.com)).

The original code was imported to GitHub and project files were updated to support latest Visual Studio version.

All the savers in this distribution are licensed under the [Gnu GPL, version 2](https://www.gnu.org/licenses/old-licenses/gpl-2.0.en.html). The supporting libraries ([rslibs](https://github.com/reallyslickscreensavers/rslibs)) are licensed under the [Gnu LGPL, version 2.1](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.en.html). Any copying, modifying, or redistribution must follow the terms of these licenses.

Contact information is available on the original author's website.

# Dependencies

* [OpenAL](https://www.openal.org) — optional, gives **Skyrocket** its sound. See [Sound in Skyrocket](#sound-in-skyrocket).
* [FreeGLUT](http://freeglut.sourceforge.net) — required for **ImplicitDemo**
* [Inno Setup](http://www.jrsoftware.org/isinfo.php) — required to build installer executable.

# Sound in Skyrocket

Skyrocket plays its launches and explosions through OpenAL, which is not part of Windows. Without it Skyrocket runs normally but silently, and the Sound slider in its settings is greyed out. To get sound, install a **32-bit** OpenAL — the savers are 32-bit programs, so that is the one needed even on 64-bit Windows:

* **Creative's OpenAL 1.1 installer.** Download the *OpenAL 1.1 Windows Installer* from the [OpenAL downloads page](https://www.openal.org/downloads/), unzip it and run `oalinst.exe`. It installs both the 32-bit and the 64-bit library.
* **[OpenAL Soft](https://openal-soft.org/)**, the maintained open-source implementation. Download its Windows binaries and copy `bin\Win32\soft_oal.dll`, renamed to `OpenAL32.dll`, into the folder Windows loads 32-bit system libraries from: `C:\Windows\SysWOW64` on 64-bit Windows, `C:\Windows\System32` on 32-bit Windows. Used this way it replaces any other OpenAL installed on the machine; its own `readme.txt` describes the alternatives.

Sound starts working the next time the saver runs; nothing needs reinstalling.

# Changes

* **v 0.2.x**

   Latest available sources were imported from [original svn repository](https://sourceforge.net/projects/rssavers/). Project files and folders structure were re-arranged a little. Projects and solution files were updated to latest `Visual Studio` format. Additional dependencies were added as submodules with redistributable packages.
