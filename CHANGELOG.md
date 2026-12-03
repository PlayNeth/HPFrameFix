# HPFrameFix changelog

HPFrameFix is an ASI plugin for **Need for Speed III: Hot Pursuit** (`nfs3.exe`):
- frame-rate unlock with interpolation;
- precise game timing;
- unlocked menus;
- faster loading;
- seamless widescreen, menus included;
- Direct3D fog;
- sound, movie and startup fixes;
- a portable install.

It works with the `nfs3.exe` whose SHA-1 is `87872783b8d09a27ae5a1b2a7de4f69b7fbb4a39`. On any other exe, the mod leaves the game alone.

---

## 0.2.1-plus

0.2.1, with the gameplay changes of 0.1.8-plus.

## 0.2.1

- **Every car and track in Single Race and Hot Pursuit** (`unlockQuickRace`). El Nino, the Mercedes, the Jaguar, the two cars won in pursuits and the Empire City track had to be won in tournaments, knockouts and pursuits before they could be picked. In Single Race and Hot Pursuit they can now be picked from the start. Tournaments, knockouts and the save are left as they are: what you've won there stays as it was, and the game's own awards still work. `unlockQuickRace=0` brings back the game's locks.

## 0.2.0-plus

0.2.0, with the gameplay changes of 0.1.8-plus.

## 0.2.0

- **Camera field of view** (`[Camera]` section). Every race camera's view can be widened or narrowed: `fovOffset` adds degrees to all of them, and the in-car, bumper, high, low, roof and helicopter cameras each have an offset of their own (`fovOffsetInCar`, `fovOffsetBumper`, `fovOffsetHigh`, `fovOffsetLow`, `fovOffsetRoof`, `fovOffsetHeli`).
  - In a race, F8 widens the view of the camera you're in, F7 narrows it and F6 resets it (`fovHotkeys`, `fovKeyUp`, `fovKeyDown`, `fovKeyReset`, `fovStep`). The result is saved to the INI.
  - The cameras the game puts on by itself, at a crash or the finish, use the offset of the camera you picked, so the picture doesn't jump.
  - The game uses every second degree, so the keys change the view two degrees at a time. The cockpit's dashboard is a flat picture and keeps its size.
- **Every car can be picked for Hot Pursuit** (`pursuitAnyCar`). The game greys out the Ferraris and the Mercedes when you pick a car for a pursuit. They can now be picked like any other car.
- **Room for cars with many polygons** (`heapMb`, `frameBufferMb`). The game keeps all its data in a heap of 16 MB and builds each frame in a buffer of under 1 MB. Cars with many polygons, or a full grid of detailed ones, ran one of the two out and the game crashed. The heap is now 64 MB and the frame buffer 8 MB, and both can be set higher.
- **The game no longer quits now and then as a race starts.** As the race begins the game checks that its clock has ticked since the loading reset it, and quits without a message if it hasn't. On a fast machine the loading's last part can take less than the two ticks that needs. The game now waits for its clock instead.
- **32-bit modes on displays with many sizes** (`wsUnlockResolutions`). The Direct3D renderer has room for 30 display modes, and filled it with whatever the display listed first, small sizes and 16-bit ones included; a display with many sizes got no 32-bit modes at the larger ones. Its list is now built from the sizes of 640x480 and up, 32-bit first. The largest sizes are kept in 16-bit too, which the menus use, and the menus fall back to a 16-bit mode of the same shape when the race's size has none.
- **Night lamps on Atlantica.** Its street lamps light the road, the pier's planks and the road past the glass buildings get the street lighting, and the glass walls give light.
- **Crash log.** If the game crashes, the log now has the first faults with the module and address each happened at, and the registers. The command line the game was started with and where its renderer setting came from are logged too.
- A fault as the game quit is fixed: the log's statistics read the sound driver's state after the game had unloaded it.

## 0.1.8-plus

0.1.8, plus the gameplay changes of 0.1.7-plus, and:

- **Tracks at 0.85 of their size** (`trackScale`). The default is now 0.85, between the game's size and High Stakes' 0.7692. At High Stakes' size the narrowest roads, on Rocky Pass and Summit, only just fit three cars side by side; at 0.85 there's room between them. An existing `HPFrameFix.ini` keeps the value it has: change its `trackScale` line to get the new size.
- **A size per track.** A line such as `trackScaleHometown=0.7` gives one track a size of its own, used instead of `trackScale`. The names: `Hometown`, `RedrockRidge`, `Atlantica`, `RockyPass`, `CountryWoods`, `LostCanyons`, `Aquatica`, `Summit`, `EmpireCity`.
- **The other racers and the police keep their pace on the smaller tracks.** Each track tells them how fast to take every stretch of road, and those speeds were made for the track at its full size, so on a smaller one they braked too little for the corners. The speeds now shrink with the track, by the square root of its size, which keeps the cornering forces what they were.
- **Lit nights follow the track's size:** the lamps' reach shrinks with the track.

## 0.1.8

- **Lit nights** (`nightLamps`, `nightLampReach`, `nightScenery`; `[Graphics]` section). At night the game darkens each track to a few percent of its daytime colours, and its lamps are only drawn as glows that light nothing, so night races were pitch black outside the headlights. Light is now added to the track as it loads:
  - every steady lamp the track has lights the road and what's around it, in its glow's colour;
  - on the game's own tracks, the buildings' windows, lit signs, tunnel lights, lamp posts and the power poles' lamps give light too;
  - Atlantica and Aquatica, with few lamps of their own, get street lighting over the road and a lit city's glow;
  - moving things with lights of their own are lit: Atlantica's boat, Aquatica's ships, Country Woods' doughnut, Summit's cable cars.

  The light is worked out once, as the track loads, so it costs nothing while racing, and the headlights work as before. `nightLamps=0` brings back the game's night; `nightScenery=0` leaves only the lamps.
- **Atlantica's and Aquatica's techno music no longer stuck** (`fixMusicMaps`). The middle part of that song is only two bars, and the song's map pointed them back at each other, so at middle intensity the same two bars played over and over. After them the music now goes on to the next part, as the other tracks' songs do.

## 0.1.7-plus

0.1.7, plus the gameplay changes of 0.1.6-plus, and:

- **Tracks at High Stakes' size** (`trackScale`, `[Gameplay]` section). High Stakes brought this game's tracks over shrunk to exactly 0.7692 of their size. The same is now done as each track loads: the road and its walls, the scenery, its objects and their animations, lights, and the trackside cameras all shrink, while the cars keep their size, so the same speed covers more of the track. `1` is the game's size. The game's files on disk aren't changed, and a track whose files aren't laid out as expected is left at its own size.
- **The roof camera** follows the car loosely and widens its view with speed too, like the low camera (`lowCamLoose`, `lowCamSpeedFov`); the descriptions now say so.

## 0.1.7

- **Intro movie no longer garbled with the menus at the chosen resolution** (`wsMenus`). The movie player reads the screen's layout once, when a movie starts. The intro starts while the screen is still at the game's 640x480, just before the menus switch to their own resolution, so every frame was then written with the old layout and the intro came out as smeared bands. The player now draws into a 640x480 picture of its own, which is then scaled to the menu area (or, with `wsMovies=0`, copied to the top left corner).

## 0.1.6-plus

The first build of the plus branch: 0.1.6, plus gameplay changes.

- **No speed lost over jumps** (`airDrag`, `[Gameplay]` section). While a car is in the air the game slows it down with a drag of its own, so every jump cost a lot of speed. With `airDrag=0`, the default, every car (yours, the other racers, the police) keeps its speed through the air. `1` is the game's drag; values in between keep part of it.
- **Speed effects** (`[Speed effects]` section). Both follow the speed of the car the camera follows, starting at `speedBlurFrom` and `cameraShakeFrom` (both 90 km/h), and reaching full strength at `speedEffectsFull` (320 km/h).
  - **Speed blur** (`speedBlur`, Direct3D renderer): the 3D picture is blurred outwards towards the screen's edges, while the middle stays sharp. The HUD and the rear-view mirror are drawn after it and stay sharp; in the cockpit view the dashboard is blurred along with the road. Off in split screen.
  - **Camera shake** (`cameraShake`, every renderer): the 3D view shakes by a few pixels. It stands still while the game is paused.
- **Projected headlights** (section `[Graphics]`, with the game's projected headlight option at night). The game's beam was a narrow, bright spot that faded out within 40 m. It now reaches 1.5 times as far (`projLightReach`), is 1.3 times as wide (`projLightWidth`), and is a quarter less bright (`projLightBrightness`). Other cars' headlights change the same way.
- **A looser low camera** (`[Cameras]` section). The game places the low chase camera against the car with exactly the car's rotation, so every bump and twitch goes straight into the picture.
  - **`lowCamLoose`:** the camera now follows the car's turns, pitch and roll with a lag, held within a few degrees: it swings round the car in turns and rides out bumps, and its height trails the car's a little. `2` is looser still, `0` is the game's rigid camera.
  - **`lowCamSpeedFov`:** the low camera's view widens with speed, by up to 8 degrees at `speedEffectsFull`. It needs `wsFixFOV`.

## 0.1.6

- **Arrow keys in the in-race menus.** With `wsPauseMenu=1` on a wide screen, moving along the bottom row with the arrow keys left the pointer between the middle button and the side ones, over nothing. It now lands on the button the game moved to.
- **Menu text fades keep their speed** (`menuAnimations`). The text fading in and out in the menus took one step per frame, so above 64 fps it ran too fast. It now takes the same time at any frame rate.
- **No dark rectangle at the right of the sky on a wide screen.** The game draws the horizon as a strip in front of the camera that slides along as the camera turns, and on a wider screen its right end sometimes stopped short of the screen's edge. At night and on snow tracks, where the horizon glows over the scenery, a dark rectangle showed there. With the Hor+ view (`wsFixFOV`) the strip now continues past both edges.
- **No stretched picture at the start and finish of a race.** The cameras that show the car before the start and after the finish set their own zoom, and on a wide screen their picture came out stretched sideways. With `wsFixFOV` they now keep the right proportions.

## 0.1.5

- **HD cars with the software renderer.** `maxTextureSize` was meant to stay within what the renderer can draw, but that check never worked, so 512 textures were loaded with every renderer and the software renderer drew HD cars as stripes. Textures above 256 are now loaded with the Direct3D renderer only; the others keep the game's 256.
- **Pointer with `wsPauseMenu=2`.** The pointer in the in-race menus was held inside the 4:3 middle block. It now reaches the whole screen, as with `wsPauseMenu=1`.

## 0.1.4

- **HUD no longer squeezed by the custom-position screen.** With `wsHud` on a wide screen, the game's "Heads Up Display" screen took the narrowed boxes back into the HUD layout, where they were narrowed again on every visit, and the layout was saved: gauges in boxes too narrow, dials stretched tall, on 4:3 screens as well. The positions are now taken back through the same rule first, so a box ends up exactly where it was dragged. A layout that was already damaged has to be reset once: open that screen, press **Reset**, then **Done**.
- **The custom-position screen covers the whole screen.** The HUD pieces to drag are shown where they really are, not inside the 4:3 middle block, and the pointer lines up with them.
- **In-race menu text at its 4:3 width.** With `wsPauseMenu` and `wsHud` on, the pause menu's letters were narrowed twice on a wide screen (to 0.75 of their width at 16:9). Text and buttons now come out as on a 4:3 screen.

## 0.1.3

- **Sharp dashboard with `alternatePixelCenter`.** In the cockpit view the dashboard picture (pieces, needles, wheel) is no longer moved by the half pixel. The game already gives its pieces texture coordinates moved by half a texel, so the extra move blurred it. This also works with `widescreen=0` and `d3dFog=0`.

## 0.1.2

- **Menu animations keep their speed** at any frame rate (`menuAnimations`, on by default). The logos drifting behind the menus, the cross-fade of the menu frame's background, and the spark running along the arc to the ball at the top left took one step per frame, so above 64 fps they ran too fast. They now take 64 steps a second, as under the game's own cap.
- **A process pinned to one core after the mod has loaded** (a wrapper's or launcher's single-core option) gets every core back, with the game's threads kept on that one core (`widenAffinity`). Before, `widenAffinity` only acted when the mod loaded.

## 0.1.1

- **No `HPFrameFix_registry.ini` any more.** The game's registry values are answered without a file of their own, as HSFrameFix does: the renderer from `renderer=`, the display adapter from the new `d3dDevice=` (`-1` = not set here), and any other value from the Windows registry if it's there. A file left by 0.1.0 is still read, ahead of the Windows registry, and can be deleted.
- With `renderer=` empty, a renderer set in the Windows registry is passed to the game as it is.

## 0.1.0: first release

### Frame rate and timing

- **Interpolation:** frames at the display's refresh rate, with cars and cameras blended between the game's 64 steps a second. Camera switches and looking back are drawn as clean cuts. The cockpit camera's head movement no longer shakes.
- **Precise timing:** the game's 128 Hz timer runs from a precise clock.
- **Frame limiter:** `targetFPS` (default: v-sync, else the refresh rate).
- **Menus:** no 64 fps cap (`unlockMenus`, `menuTargetFPS`, `menuMaxFPS`).
- **Faster loading:** `speedUpLoading`, `loadScreenRenderMs`.

### Widescreen

- **Hor+ 3D view** (`wsFixFOV`). Rain and snow keep the game's own width of view (`wsWeather`).
- **Every resolution listed**, 32-bit included (`wsUnlockResolutions`, `ws32bit`). The full race resolution is remembered in the INI (`wsRaceWidth`, `wsRaceHeight`), since the game saves only the width.
- **HUD** in 4:3 proportions at the screen's edges, with the rear-view mirror fitting its frame (`wsHud`).
- **Cockpit view:** the dashboard picture keeps its shape, needles included (`wsCockpit`).
- **Loading screen** in 4:3 in the middle (`wsLoading`).
- **Menus at the chosen resolution** (`wsMenus`, `wsMenuResolution`), with the intro and demo movies scaled with them (`wsMovies`).
- **In-race menus:** the frame over the whole screen, with text and buttons in 4:3 proportions and the pointer across the whole screen (`wsPauseMenu`).
- **Direct3D:**
  - every vertex half a pixel up and left, so 2D lands exactly on the pixels (`alternatePixelCenter`);
  - enlarged menus filtered (`wsMenuFilter`);
  - no edge lines beside pictures (`menuTexelInset`).

### Graphics

- **Renderer choice** in the INI (`renderer`), and a folder for the renderer DLLs (`driversFolder`).
- **Direct3D fog**, with Glide's fog curve (`d3dFog`).
- **Textures up to 512×512** (`maxTextureSize`).
- **Car detail:** `carLodScale`, `carDrawDistance`, `fullDetailCars`.

### Sound

- **Crackling and popping fixed** (`fixSound`, `soundLatencyMs`): the sound driver no longer wears its lead down until it runs dry.
- **Threads:**
  - the game's threads share one core (`gameThreadsOneCore`), while the system's sound threads keep the others;
  - a process started on one core gets all of them back (`widenAffinity`).

### Fixes

- **Movie freeze** on multi-core CPUs fixed (`fixMovieFreeze`).
- **Closing the window** ends the game (`closeExits`).
- **No false "less than 1MB free" error** on big disks (`noDiskSpaceCheck`).
- **Software renderer:**
  - the standings list keeps its frame (`softStandingsBox`);
  - only modes it can draw are listed;
  - experimental menus at the chosen resolution (`wsMenusSoft`, off by default).

### Portable

- **Registry settings** in `HPFrameFix_registry.ini` (`portableRegistry`).
- **Install paths:** drive-letter install paths read from the game's folder (`portableInstallPaths`).
- **No `install.win` needed:** a built-in full install is used when it's missing (`installWinFallback`, `language`).
- **No CD check** (`noCDCheck`).
