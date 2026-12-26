    } else if (mode == "beach") {
        static int hour; hour = 14;
        fakes[id::GET_CLOCK_HOURS] = [] { ret(hour); };
        fakes[id::SET_PED_INTO_VEHICLE] = [] { if (args[0] == 1) inCar = static_cast<int>(args[1]); };
        fakes[id::GET_ENTITY_HEALTH] = [] { ret(150); };
        fakes[id::GET_ENTITY_MAX_HEALTH] = [] { ret(200); };
        static int healed; fakes[id::SET_ENTITY_HEALTH] = [] { ++healed; };
        tap(VK_F5); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK);
        Page &p = beachMod.page();
        const auto start = [&p](const char *row) { menuShow(p); run(2); to(p, row); tap(VK_RETURN); while (menuOpen()) tap(VK_BACK); run(10); };
        const auto beach = [] { inCar = 0; myX = -1201; myY = -1570; myZ = 4.6f; };
        for (const Item &i : p.items) if (i.hint.size() >= 60) check(false, "hint too long");

        cash_ = 1000; myX = 10; myY = 20; start("Rent a jet ski"); check(cash_ == 1000 && entities.empty(), "nothing far from a beach");
        beach(); run(600); check(entities.size() >= 10 && entities.size() <= 16, "the beach fills up");
        hour = 2; run(200); check(entities.empty(), "quiet at night"); hour = 14;
        myX = 10; run(100); check(entities.empty(), "let go when far");

        beach(); cash_ = 1000; start("Rent a jet ski"); check(cash_ == 800 && !blipsMade.empty(), "rented with a blip");
        start("Buoy race"); check(shows("Buoy 1 of 6"), "race starts");
        for (const auto &b : {vec(-40, -30, 0), vec(-110, -60, 0), vec(-160, 10, 0), vec(-120, 90, 0), vec(-50, 80, 0), vec(0, 0, 0)}) { myX = -1400 + b.x; myY = -1680 + b.y; run(5); }
        check(cash_ > 800 && !ini["ModBeachRaceBest"].empty(), "race pays and saves a best");

        beach(); cash_ = 1000; start("Swim challenge"); myX = -1400; myY = -1680; run(5); beach(); run(5);
        check(cash_ > 1000 && !ini["ModBeachSwimBest"].empty(), "swim pays");

        beach(); start("Sunbathe"); healed = 0; run(200); check(posed && healed > 0, "sunbathing heals");
        tap('G'); run(5); check(!posed, "G gets you up");

        beach(); cash_ = 1000; start("Help the lifeguard");
        for (int x = -1425; x <= -1375 && !shows("Bring them"); x += 3) for (int y = -1705; y <= -1655 && !shows("Bring them"); y += 3) { myX = static_cast<float>(x); myY = static_cast<float>(y); run(2); }
        beach(); run(5); check(cash_ > 1000, "rescue pays");

        beach(); cash_ = 1000; start("Treasure hunt"); check(shows("Metal detector") && shows("Find 1 of 3"), "detector bar");
        for (int n = 0; n < 3; ++n) for (int x = -1235; x <= -1165 && !shows("Right here"); x += 3) for (int y = -1615; y <= -1530; y += 3) { myX = static_cast<float>(x); myY = static_cast<float>(y); run(2); if (shows("Right here")) { tap('E'); run(3); x = -1238; break; } }
        run(3); check(cash_ > 1500 && !shows("Metal detector"), "three finds pay, the last one big");

        static int rain; rain = 0; fakes[id::GET_RAIN_LEVEL] = [] { ret(static_cast<float>(rain)); };
        fakes[id::IS_ENTITY_IN_AIR] = [] { ret(rain == -1 ? 1 : 0); };
        beach(); start("Quit the activity"); run(600); rain = 1; run(100); check(lastToast.find("Rain") != std::string::npos, "rain empties the beach"); run(300); rain = 0;
        beach(); myX = 10; run(100); beach(); myX = -1081; cash_ = 1000; start("Rent a jet ski"); inCar = 0; for (const int e : entities) inCar = std::max(inCar, e);
        rain = -1; run(90); rain = 0; run(3); check(cash_ > 800 && !ini["ModBeachTrickBest"].empty(), "a jump scores and pays"); inCar = 0;
        beach(); start("Sunbathe"); missionOn = true; run(5); check(!posed && entities.empty() && blipsMade.empty(), "a mission clears it all"); missionOn = false;
        beach(); start("Buoy race"); dead = true; run(5); check(blipsMade.empty(), "dying stops it"); dead = false;
        beach(); run(300); home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); inCar = 0; run(30); check(entities.empty() && blipsMade.empty(), "turn everything off");
