    } else if (mode == "hud") {
        static int hp = 200;
        fakes[id::GET_ENTITY_HEALTH] = [] { ret(hp); };
        fakes[id::GET_PED_ARMOUR] = [] { ret(0); };
        fakes[id::GET_NAME_OF_ZONE] = [] { static const char *z = "DOWNT"; ret(z); };
        fakes[id::GET_FILENAME_FOR_AUDIO_CONVERSATION] = [] { ret("Downtown"); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        const auto rects = [] { return std::count_if(lastDrawn.begin(), lastDrawn.end(), [](const std::string &l) { return l[0] == 'R'; }); };
        menuShow(sixPage()); run(2); to(sixPage(), "GTA 6 mode"); tap(VK_RETURN); tap(VK_F5); run(10);
        check(sixIsOn(), "GTA 6 mode on");
        check(shows("Downtown"), "area name on entering");
        run(600); check(rects() == 0 && !shows("Downtown") && !shows("$"), "quiet at full health draws nothing");
        hp = 140; run(30); check(rects() >= 2, "bars when hurt");
        hp = 200; run(600); check(rects() == 0, "bars fade away");
        cash_ += 250; run(40); check(shows("+$250"), "money slides in");
        run(400); check(!shows("+$250"), "and leaves");
        inCar = 200; carSpeed = 20; run(10); check(shows("mph") && shows("44"), "speed while driving"); inCar = 0; run(5);
        menuShow(hudMod.page()); run(2); to(hudMod.page(), "Check the time"); tap(VK_RETURN); tap(VK_F5); run(20);
        check(shows("14:00"), "time card");
        run(600); menuShow(hudMod.page()); run(2); to(hudMod.page(), "Compass"); tap(VK_RETURN); tap(VK_F5); run(5);
        check(shows("N") && rects() == 2, "compass when asked");
        missionOn = true; run(5); check(rects() == 0, "nothing in a mission"); missionOn = false;
        run(5); for (Item &i : worldPage().items) if (i.label == "Hide the HUD") { *i.on = true; run(5); check(rects() == 0, "Hide the HUD hides it"); *i.on = false; run(5); check(rects() == 2, "and it comes back"); }
        home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); tap(VK_F5); run(10); check(rects() == 0, "off with GTA 6 mode");
