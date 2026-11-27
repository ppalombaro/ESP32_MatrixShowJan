# Build and Push Guide (for dummies)

How to change what's on the LED matrix, step by step, all over WiFi. No USB cable needed.

## The big picture (read this once)

The ESP32 holds **two separate things**. You update them separately:

| Thing | What it is | How big | How you push it |
|---|---|---|---|
| **Firmware** | The program (`firmware.bin`) | ~1 MB | `/update` |
| **Content image** | The scenes, animations, scrolls, countdowns (`.bin`) | max 917,504 bytes | `/update-data` |

Your **settings** (schedule, which items are enabled/disabled, brightness, random mode) live in a third place that neither push touches, so they survive.

**Why you must choose themes:** all the themes together are slightly too big to fit (918,016 bytes vs a 917,504 limit). So each image holds only a few themes at a time (a "bundle"). You swap bundles with the seasons.

Your bundles (edit them in `tools/FFAT/bundles.json`):

| Bundle name | Themes | When |
|---|---|---|
| `halloween-thanksgiving` | halloween, thanksgiving | Oct to early Nov |
| `thanksgiving-football-christmas` | thanksgiving, osu, christmas | Nov |
| `christmas-newyear` | christmas, newyear | Dec to Jan |

## Before you start (one-time facts)

- **Project folder:** `D:\patpa\VSCODE\PlatformIO\Projects\ESP32_MatrixShow`
- **ESP address:** `192.168.0.23`. If that stops working, see Troubleshooting.
- **Password:** `matrix-ota` (it comes from `OTA_PASSWORD` in `src/Config.h`, or `src/Secrets.h` if you set one there).
- **Python** (use this exact path in Git Bash):
  `~/.platformio/penv/Scripts/python.exe`
  In the instructions below, `PY` means that path. Set it once per terminal window:
  ```bash
  PY=~/.platformio/penv/Scripts/python.exe
  ```
- **PlatformIO** (only needed for firmware builds): `~/.platformio/penv/Scripts/pio.exe`
- Open **Git Bash** (or the VS Code terminal set to Git Bash), then go to the project:
  ```bash
  cd /d/patpa/VSCODE/PlatformIO/Projects/ESP32_MatrixShow
  ```
- Your PC and the ESP must be on the **same WiFi**.

---

## Recipe 1: Swap the seasonal content (the one you'll do most)

1. **Check what fits.** This prints each theme's size and each bundle's fit:
   ```bash
   $PY tools/FFAT/build_ffat.py --list
   ```
   Every bundle should say `fits`.

2. **Build and push the bundle you want** (example: Christmas + New Year):
   ```bash
   $PY tools/FFAT/build_ffat.py --bundle christmas-newyear --upload 192.168.0.23
   ```
   What you'll see: file counts and a size line like
   `[christmas-newyear] 108 files, 367,616 B of 917,504 B (40.1%)`, then
   `Uploading ... Device replied 200`.

3. **Wait about 15 seconds.** The ESP reboots by itself.

4. **Check it worked.** Open `http://192.168.0.23/status` in a browser. Open `http://192.168.0.23/` and look at the theme list: only your chosen themes should appear.

### Stage ahead (build now, push later)

Build every bundle now so they're ready:
```bash
$PY tools/FFAT/build_ffat.py --build-all
```
The images are saved in the `builds` folder (for example `builds/halloween-thanksgiving.bin`). Later, the same push command from step 2 reuses the saved image automatically, as long as you haven't changed anything in `data_in` since.

The ESP holds **one image at a time**. "Staging" just means the files are ready on your PC.

### Pick your own themes instead of a bundle

```bash
$PY tools/FFAT/build_ffat.py --themes halloween,osu --upload 192.168.0.23
```
Theme names: `christmas`, `halloween`, `newyear`, `osu`, `thanksgiving`.

### Not sure what will fit? Use MatrixStudio

1. Open `tools/MatrixStudio.html` in a browser.
2. Load the `data_in` folder using its folder picker.
3. In the **Flash-budget check** box, tick themes or choose a bundle.
4. The bar and the size line show if it fits, and the exact command to run is printed under it.

---

## Recipe 2: Push new firmware (after changing code in `src/`)

1. **Build** (takes about 6 minutes the first time):
   ```bash
   ~/.platformio/penv/Scripts/pio.exe run -e esp32dev
   ```
   Wait for `[SUCCESS]`. The file is `.pio/build/esp32dev/firmware.bin`.

2. **Push it:**
   ```bash
   curl -F "pw=matrix-ota" -F "update=@.pio/build/esp32dev/firmware.bin" http://192.168.0.23/update
   ```
   - The `pw=` part **must come first**, before the file. Don't swap them.
   - The file field is named `update`. Don't rename it.

3. **Wait about 15 seconds**, then open `http://192.168.0.23/status` to confirm it's back.

**Do NOT use** `pio run -t upload` or ArduinoOTA. They never worked on this setup. Only the web routes do.

**Order matters when firmware and content both change:** push the firmware first, then the content image.

---

## Recipe 3: Add or change scenes and animations

1. Edit or add JSON files under `data_in/` in the right folder. The theme is the **folder name right after** `scenes/`, `animations/`, `scroll/`, or `countdown/`:
   ```
   data_in/scenes/christmas/my_new_scene.json      theme = christmas
   data_in/animations/newyear/fireworks/...         theme = newyear
   ```
2. Check that your bundle still fits:
   ```bash
   $PY tools/FFAT/build_ffat.py --list
   ```
3. Build and push as in Recipe 1.

**Rules that save you grief:**
- Don't put files directly in `data_in/scenes/` with no theme folder. They won't be grouped properly.
- Every file must be valid JSON. If one isn't, the build stops and names the file.
- An animation is a folder with an `animation_timeline.json` plus its frame files. For a two-panel animation, the frames list uses `matrix1Scene` (LEFT panel) and `matrix0Scene` (RIGHT panel). Look at `data_in/animations/christmas/gb_man_run/` for a working example.
- Identical frames can be reused. Point several timeline entries at the same scene file instead of making copies. This saves a lot of space.
- Each file costs its size **rounded up to the next 512 bytes**, plus a small header. Lots of tiny files waste space.

---

## Recipe 4: What happens to your settings?

| Setting | Survives a content push? | Survives a firmware push? |
|---|---|---|
| Schedule | Yes | Yes |
| Enable/disable checkboxes | Yes (see below) | Yes |
| Random mode, interval, theme filter | Yes (see below) | Yes |
| Brightness | Yes | Yes |
| WiFi | Yes | Yes |

Details:
- Enable/disable choices for a theme that isn't loaded are **remembered**. When you load Halloween again next year, your old toggles come back. This needs the newer firmware, so push firmware first (Recipe 2).
- If your theme filter is set to a theme that isn't in the current image, random mode just plays everything that is loaded. Your filter choice is kept and applies again when that theme returns.

---

## Troubleshooting

**"over budget by ... B"**
The selection doesn't fit. The message lists the largest files. Remove a theme, delete or shrink big files, or pick a smaller bundle.

**`403` or "wrong password?"**
The password is wrong. Try `--pw yourpassword` on the command, or check `OTA_PASSWORD` in `src/Config.h` and `src/Secrets.h`.

**"upload failed" / timeout / can't connect**
- Make sure your PC is on the same WiFi.
- Make sure the ESP is powered, and try `http://192.168.0.23/` in a browser.
- The ESP's IP may have changed. Look at your router's connected-device list for the ESP, then use that address in place of `192.168.0.23`. You can also run any of the commands with `--upload NEW.IP.ADDRESS.HERE`.
- `palombaro-matrix.local` does not work from this PC. Use the number address.

**Nothing plays after pushing content**
- Look at `http://192.168.0.23/logs`. It lists what the ESP found at boot.
- Check that the image has at least one scene. An empty image fails.

**Browser alternative to the command line**
Open `http://192.168.0.23/update` (firmware) or `http://192.168.0.23/update-data` (content image) in a browser. Both pages have an upload form. For content, choose a file from the `builds` folder.

**Windows says `python` isn't found**
Always use the `PY` path from the top of this guide. Plain `python` isn't set up on this PC.

**Last resort: USB**
Plug in the ESP and run `json_datain_2_FFAT.bat --bundle christmas-newyear` (or `--themes a,b`) from the project folder. It builds the themed image and flashes it over COM3. Without arguments it tries to pack **all** themes, which no longer fit.

---

## Cheat sheet

```bash
cd /d/patpa/VSCODE/PlatformIO/Projects/ESP32_MatrixShow
PY=~/.platformio/penv/Scripts/python.exe

# What fits?
$PY tools/FFAT/build_ffat.py --list

# Swap seasonal content over WiFi
$PY tools/FFAT/build_ffat.py --bundle halloween-thanksgiving --upload 192.168.0.23
$PY tools/FFAT/build_ffat.py --bundle thanksgiving-football-christmas --upload 192.168.0.23
$PY tools/FFAT/build_ffat.py --bundle christmas-newyear --upload 192.168.0.23

# Prebuild everything now
$PY tools/FFAT/build_ffat.py --build-all

# New firmware
~/.platformio/penv/Scripts/pio.exe run -e esp32dev
curl -F "pw=matrix-ota" -F "update=@.pio/build/esp32dev/firmware.bin" http://192.168.0.23/update

# Is it alive?
# http://192.168.0.23/status    http://192.168.0.23/logs
```
