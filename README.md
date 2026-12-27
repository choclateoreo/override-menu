# OVERRIDE

A story mode menu for **GTA V Enhanced 1.0.1158.16** on PC. Clean list, keyboard or controller, and a big red CHAOS button.

**Story mode only. Using it in GTA Online will get you banned.**

## Get it
1. Download **[OVERRIDE-DOUBLE-CLICK-ME.exe](https://github.com/choclateoreo/override-menu/releases/latest/download/OVERRIDE-DOUBLE-CLICK-ME.exe)**.
2. Close GTA and double-click the file. It finds the game, backs up your saves to Documents, and adds the menu. If it can't find GTA, it shows you what to click.
3. In the Rockstar launcher, Settings > General: turn BattlEye **off**.
4. Start GTA, pick **STORY**, then press **F5** (controller: hold RB for one second, or RB + D-pad right).

Windows may say "Windows protected your PC", because the file isn't signed. Click **More info**, then **Run anyway**.

**Updates:** automatic. The menu looks for a new version when you start story mode and when you open it. It tells you when there is one, and puts it in after you close GTA. Opening **GTA Menu On-Off** on your desktop checks too.

**Before GTA Online:** open **GTA Menu On-Off**, switch to ONLINE, then turn BattlEye back **on**.

## What's in it
- **GTA 6 mode:** one switch for a weapon and item wheel, two pistols on you, one long gun on your back and the rest in your trunk, walking up to people to talk, robbing, grabbing and tying people up, witnesses who need 20 seconds to report you, police who search where it happened, six stars, police who remember your face, clothes, car and gun, picking locks and hot-wiring, store robberies with a panic button and a safe, crouching, and fuel. A fan-made imitation, not the real thing
- **More in GTA 6 mode:** a partner who rides, fights and robs with you, people who film you and make you go viral, street scenes that pop up around you, wildlife with hunting and an animal photo list, daily life with food, sleep and a gym, a phone with apps, a new on-screen look, flipping people off and yelling from your car, surrendering and bribing the police, busy beaches, heavier cars, nightlife, and services you can call
- **New in 2.2:** an original crime story in 8 missions, a bag for things you find and sell at pawn shops, clothes that get dirty and outfits you can save, and a city with rush hours, planes, boats and news. "How much happens" sets how often things start by themselves
- **Jobs and games:** taxi, pizza, paramedic and courier jobs, street races with bets, bank and truck heists, police work, businesses that earn money, zombie waves, demolition derby and more minigames
- **Superpowers:** laser eyes, telekinesis, freeze time, mind control, and more
- **Stunts and drifting:** drift and stunt scores, nitro, driving on walls, neon
- **Gadgets:** airstrikes, turrets, sticky charges, a guard drone, supply drops
- **Storms:** hurricanes, tornadoes, sandstorms, heat waves
- **Camera:** bodycam, movie camera, drone, photo mode, news helicopter, top down
- **Player:** god mode, fly through everything, turn into animals and aliens, invisible, never wanted, super jump, moves, walks, money
- **Realistic crashes:** deep dents where you hit, parts that rip off, and engines that die
- **Realistic people:** everyone has a personality. They chat, film trouble, help the hurt, get out and argue after a crash, and mind being stared at
- **Cars:** 900+ cars with the online ones, saved cars, paint, rainbow, plates, boost, flying car, car jump, rockets, autopilot
- **Weapons:** all of them, gravity gun, and bullets that teleport, delete, launch, or turn into cars and cows
- **People:** street fights, zombies, gang wars, bodyguards, pets, and making everyone do push-ups
- **World:** weather, time, meteors, black hole, earthquake, traffic, slow motion, screen filters, and fires you can see from far away
- **Your own keys:** highlight any row, press F6, then the key you want. F7 can be god mode, or a car
- **Teleport**, your own saved spots, **Build** with ramps and loops, and **Search everything**
- **CHAOS:** 45 seconds to 5 minutes of nonsense, then everything goes back to normal

## If something breaks
- Nothing happens on F5: look at `ScriptHookV-CE.log` in the game folder. After a GTA update the menu stops loading until it's updated too.
- **Switching characters:** close the menu, then hold Alt, or D-pad down on a controller. On a keyboard, Alt closes the menu for you. The game itself won't let you switch on a mission or with wanted stars. F5 alone opens the menu instead of switching to Michael.
- Holding RB does nothing in a car: stop first. RB is the handbrake while you drive.
- An online car vanishes: `OnlineCarSwitch=-1` in `Override.ini` (game folder) means the menu couldn't find the game's switch for them.
- A save is broken: copy your files from `Documents\OVERRIDE save backups` to `Documents\Rockstar Games\GTAV Enhanced\Profiles`.

## Building it
Needs the Visual Studio 2026 C++ Build Tools and Python. Unzip the [ScriptHookV-CE 0.2.0](https://github.com/L3Hong/ScriptHookV-CE/releases/tag/v0.2.0) source into `vendor\shv-ce\source` and the Enhanced zip into `vendor\shv-ce\enhanced`, then run `tools\build-hook.bat`, `build.bat` and `package.bat`.

- `python tools/natives.py` must pass after adding any `g::` call. It checks each one against the hook's table.
- `sh test/all.sh` runs the menu inside a pretend GTA and presses every button. Each `src/mod_<name>.cpp` has its own test in `test/mods`.
- `test/switch.py` and `test/update.py` test setup and updates on a copy of the game.

## Credits
Not made by or connected to Rockstar Games. Mod loader: ScriptHookV-CE 0.2.0 by L3Hong (MIT), with one change in `loader/DInput8Proxy.cpp` that avoids a crash with the Epic overlay. Full notices: `switch/licenses.txt`. Game data: alloc8or/gta5-nativedb-data and DurtyFree/gta-v-data-dumps.
