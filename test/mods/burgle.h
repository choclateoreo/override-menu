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
        const auto enterHouse = [] { tap('R'); run(3); };
        cash_ = 1000; row("Find me a house"); check(!blipsMade.empty(), "a route to a house");
        walk(); check(shows("Get in at the pink spot"), "three spots watched");
        tap('E'); run(5); check(!posed, "the lock dial is open"); tap('G'); run(3);
        enterHouse(); check(posed, "kicked the door in");
        for (int i = 0; i < 5; ++i) { tap('E'); run(240); }
        check(shows("Study, the safe"), "searched up to the safe");
        tap('G'); run(5); check(!posed, "out again, view back to normal");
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
        row("Find me a house"); walk(); myX = bx + 200; run(5); check(blipsMade.empty() && entities.empty(), "walking away ends it");
        row("Find me a house"); walk(); enterHouse(); tap('E'); run(240); tap('G'); run(3);
        inCar = 555; run(5); myX = bx; myY = by; run(5); const int before = cash_; tap('R'); run(5);
        check(cash_ == before && !ini["ModBurgleStash"].empty() && blipsMade.empty() && entities.empty(), "left for a better buyer");
        stars = 0; run(12000); check(blipsMade.size() == 2, "the buyer is ready"); tap('E'); run(5);
        check(cash_ > before && ini["ModBurgleStash"] == "0" && blipsMade.empty(), "the buyer pays once");
        inCar = 0; cash_ = 10000; menuShow(p); run(2); Page &shop = enter(p, "Burglar tools"); to(shop, "Big bag"); tap(VK_RETURN); tap(VK_F5);
        check(cash_ == 6000 && ini["ModBurgleTools"] == "8", "a tool is bought once");
        stars = 0; row("Find me a house"); walk(); enterHouse(); run(5600); check(!posed, "the owner comes home"); row("Quit the burglary"); check(entities.empty(), "and it's cleared");
