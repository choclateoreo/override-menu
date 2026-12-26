    } else if (mode == "burgle") {
        static float bx, by, mx, my;
        fakes[id::ADD_BLIP_FOR_COORD] = [] { bx = f(0); by = f(1); blipsMade.insert(++nextEntity); ret(nextEntity); };
        fakes[id::DRAW_MARKER] = [] { mx = f(1); my = f(2); };
        fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(myX, myY, 30)); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        home(); Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); tap(VK_RETURN); home(); tap(VK_F5);
        Page &p = burgleMod.page();
        const auto row = [&p](const char *name) { menuShow(p); run(2); to(p, name); tap(VK_RETURN); tap(VK_F5); run(5); };
        const auto walk = [] {
            myX = bx; myY = by; mySpeed = carSpeed = 0; run(10);
            for (int i = 0; i < 3; ++i) { myX = mx; myY = my; run(5); }
        };
        const auto enterHouse = [] { for (int i = 0; i < 40 && !posed; ++i) tap('R'); };
        cash_ = 1000; row("Find me a house"); check(!blipsMade.empty(), "a route to a house");
        walk(); check(shows("Get in at the pink spot"), "three spots scouted");
        tap('E'); run(5); check(!posed, "the lock dial is open"); tap('G'); run(3);
        enterHouse(); check(posed, "in through the window");
        for (int i = 0; i < 5; ++i) { tap('E'); run(340); }
        check(shows("Study, the safe"), "searched up to the safe");
        tap('T'); run(5); check(!posed, "out again, view back to normal");
        inCar = 555; run(5); check(!blipsMade.empty(), "fence blip in the car");
        myX = bx; myY = by; run(5); tap('E'); run(5);
        check(cash_ > 1000 && !ini["ModBurgleBest"].empty(), "the fence pays and it's saved");
        check(blipsMade.empty() && entities.empty(), "sale cleans up");
        inCar = 0; row("Find me a house"); walk(); enterHouse(); tap('E'); run(340);
        missionOn = true; run(3); check(!posed && blipsMade.empty() && entities.empty(), "a mission stops it"); missionOn = false; run(3);
        row("Find me a house"); walk(); enterHouse(); dead = true; run(3); check(!posed && entities.empty(), "dying stops it"); dead = false; run(3);
        row("Find me a house"); walk(); enterHouse(); tap('G'); run(3); check(!posed && blipsMade.empty(), "G leaves with nothing");
        row("Show houses"); check(blipsMade.size() >= 9, "houses on the map");
        row("Show houses"); check(blipsMade.empty(), "and off again");
