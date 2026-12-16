# Maestro
Small boat security and navigation system

## Installation 
1) Install v4l2 loopback adapter and ffmpeg for camera simulation
2) sudo pip3 install conan
   3) Build requirements:
   
   sudo CONAN_HOME=<your users connan home> conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install
   
   RPI:
   sudo CONAN_HOME=/home/pi/.conan2 conan install conanfile.py -pr:b=debug -pr:h=debug --build=missing -of=build -c tools.system.package_manager:mode=install

## Enabling camera in WSL2
1) Install camera support in WSL2 (recompile kernel):
   
    https://github.com/PINTO0309/wsl2_linux_kernel_usbcam_enable_conf
   
2) bind and attach camera using PowerShell (as admin)
   
    usbipd bind --busid 2-6<br/>
    usbipd attach --wsl --busid 2-6

## RPI4 configuration
1) add to /boot/firmware/config.txt

    *start_x=1*<br/>
    *dtoverlay=vc4-kms-v3d*<br/>
    *max_framebuffers=2*

2) after reboot try:

    *vcgencmd get_camera*

    it was to return:

    *supported=1 detected=1, libcamera interfaces=0*
   
3) you can use following camera debugging:

    *v4l2-ctl -d /dev/video0 --set-ctrl vertical_flip=1 --set-ctrl horizontal_flip=1*

    *dmesg*
    *sudo modprobe bcm2835-v4l2*
    *lsmod*
    
    *rpicam--hello*
    *rpicam-vid*
    
    *libcamera-hello*
    *libcamera-vid*
    
    *v4l2-ctl --device /dev/video0 --list-formats-ext*
    *v4l2-ctl --list-devices*

    *media-ctl -p*

##Startup:
DISPLAY=:0 ./Maestro
DISPLAY=:1 ./Maestro
SDL_VIDEODRIVER=wayland DISPLAY=:0 ./Maestro
LIBGL_ALWAYS_SOFTWARE=1 DISPLAY=:0./Maestro
MESA_GL_VERSION_OVERRIDE=4.5 DISPLAY=:0 ./Maestro

## Game sessions and XML progress

Integer NetLink options whose names start with `#` define task counts. For example,
`#M0102=3` generates three `M0102` tasks; `level` selects their difficulty.

XML controls support a named progress item:

```xml
<progress name="game" maxcount="10" pos="1" message="1/10"
          width="70sc" height="4sc" font="comicbd.ttf" textcolor="black"/>
```

Update it with `RLXMLControl::set_progress(name, value, message)`. Increasing values
unfold tick segments from the left and decreasing values unfold empty segments from
the right. Game score per correct task is `round(1000 / (1 + seconds))`; incorrect
answers score zero.

## Multiplayer sessions

The application uses `GameNetLink::instance()` through `netlink`. The reusable
NetLink transport has no singleton or game commands. GameNetLink runs from the
renderer update loop; gameplay sends and receives messages without blocking UI.

The host freezes the roster and generates one complete task sequence for every
participant. Each submitted answer sends its task index, correctness and solving
duration. The host computes the same score as solo play and deduplicates retries
by session, participant and task index. Application acknowledgments confirm
receipt. Snapshots are broadcast every three seconds, with immediate initial
and final results.

Rankings use descending score, then ascending accumulated solving time, then a
stable identity. Teams sum their members' results and durations. Variant averages
are weighted by submitted answers, including incorrect answers; unanswered tasks
and waiting time are excluded. Every original participant remains in the report,
including those who leave or disconnect without submitting an answer.

The results screen offers **Restart game** in solo play and for the multiplayer
host. It immediately starts a new round with fresh random operands and the same
task variants, counts, difficulty and score configuration. Multiplayer keeps the
existing connections and team assignments and includes the remaining connected
participants. Each round has a new session ID and retains the previous TOP20 results.

Finished players wait on a roster grouped by team. Only the host can use Finish
game; clients can Leave game and return to the menu. A forced finish collects
already submitted answers before finalizing, with a three-second response limit.
Normal completion finalizes automatically after every participant finishes or
leaves. The final report contains all standings, team variant statistics and
each member's variant statistics.

Orderly host shutdown sends final results and waits a bounded time for delivery
acknowledgments. If the host is lost, clients show the last received snapshot with
a connection-loss notice. Host migration is not provided. All participants must
use the updated game application protocol (version 1) over NetLink protocol 2.

Nicknames are saved for solo, host and client play. Each saved game configuration
has two persistent high scores tables: solo and individual multiplayer share one,
and team play uses the other. Multiplayer tables belong to the host; clients view
the host's tables without importing them into their own configurations. Tables
are stored with the existing local options in `<executable>.netlink.json`.

Unselected or modified configurations use `_default_`. Returning every parameter
to its selected configuration's saved value restores that configuration's name.
Changing parameters or selecting, adding, saving or deleting a configuration
immediately clears both `_default_` tables, including changes later cancelled.
Saving changes to or deleting a named configuration clears both of its tables.
Opening a dialog or changing a nickname does not clear scores.

Each table retains the twenty highest scores, ordered by descending score,
ascending solving time and stable result identity. Repeated appearances by the
same player or team are separate results. Team entries include all frozen roster
members and sum their statistics. A finished game's screen merges the previous
top twenty with every new result before trimming the persistent table. Current
results have background `#EFFFEF`; the local player or team's result also has a
`#DFDFDF` border. Existing per-variant details follow the table. Incomplete solo
games and unconfirmed snapshots after host loss do not enter high scores.

Use **HighScores** in solo/host setup or the connected lobby (after choosing a
team when required) to view either table for the active configuration.

Build with `cmake --build build/build --config Debug`, then run
`ctest --test-dir build/build -C Debug --output-on-failure`.

## Live notation on Windows

The audio playground links to the Verovio 6.4.1 DLL. CMake fetches the source
and copies the DLL, `verovio-data/` and `verovio-licenses/` beside the executable.
Keep those files together when distributing the application. The matching
Verovio source is available from the
[6.4.1 release](https://github.com/rism-digital/verovio/releases/tag/version-6.4.1).

LunaSVG requires a C++17 Conan package. If the Windows host profile still
defaults to C++14, apply the setting to LunaSVG while installing dependencies.

```powershell
conan install . -pr:b=debug -pr:h=debug -s:h 'lunasvg/*:compiler.cppstd=17' --build=missing -of=build
cmake --preset conan-default
cmake --build --preset conan-debug
ctest --preset conan-debug --output-on-failure
```
