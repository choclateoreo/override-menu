    } else if (mode == "night") {
        static int hour; hour = 22;
        fakes[id::GET_CLOCK_HOURS] = [] { ret(hour); };
        fakes[id::HAS_ANIM_SET_LOADED] = [] { ret(1); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); tap(VK_RETURN); tap(VK_F5); run(5);
        const auto act = [](const char *row, int right = 0) { tap(VK_F5); menuShow(nightMod.page()); run(2); to(nightMod.page(), row); for (int i = 0; i < right; ++i) tap(VK_RIGHT); tap(VK_RETURN); while (menuOpen()) tap(VK_BACK); run(5); };
        const auto key = [](int k) { keys[k] = true; run(2); keys[k] = false; run(2); };

        myX = -1850; myY = -1231; myZ = 13; run(300);
        check(entities.size() == 8, "a party at the pier at night");
        hour = 12; run(150); check(entities.empty(), "gone by day");
        hour = 22; run(150); myX = 10; myY = 20; run(150); check(entities.empty(), "gone when far");
        act("Start a party"); run(100); check(entities.size() == 8, "own party");
        act("End the party"); check(entities.empty(), "party ends");

        cash_ = 1000; act("Dance"); check(shows("Now "), "dance runs");
        run(1500); check(!shows("Now ") && ini["ModNightDance"].empty(), "dance ends");
        act("Dance");
        for (int n = 0; n < 12; ++n) key(shows("Now Step") ? 'E' : shows("Now Spin") ? 'R' : 'T');
        check(std::atoi(ini["ModNightDance"].c_str()) > 1500, "best dance saved");

        cash_ = 1000; act("Arm wrestling"); check(cash_ == 900 && shows("Your arm"), "bet taken");
        for (int i = 0; i < 4000 && shows("Your arm"); ++i) { bool pink = false; for (const auto &l : lastDrawn) if (l.find("Push when") != std::string::npos) pink = true; if (pink && i % 87 == 60) key('E'); else run(1); }
        check(!shows("Your arm"), "match ends");

        act("Take a dare"); check(entities.size() == 1, "a stranger");
        run(1500); check(entities.empty(), "dare ends");

        cash_ = 1000; act("Work the door");
        for (int i = 0; i < 5; ++i) { run(10); key(shows("Not on") || shows("barely") ? 'R' : 'E'); }
        run(10);
        fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(myX, myY, myZ)); };
        run(5); key('T'); check(cash_ == 1950 && entities.empty(), "door shift pays");

        cash_ = 1000; for (int i = 0; i < 3; ++i) act("Buy a beer");
        run(10); check(cash_ == 964, "beers paid");
        inCar = 200; run(10); check(lastToast.find("taxi") != std::string::npos, "taxi warning"); inCar = 0;
        act("Sober up");
        act("Party blips"); check(blipsMade.size() == 6, "six blips");
        act("Start a party"); run(100); missionOn = true; run(3); check(entities.empty() && blipsMade.empty(), "mission clears all"); missionOn = false;
        run(3); act("Dance"); dead = true; run(3); check(!posed && entities.empty() && blipsMade.empty(), "death clears all"); dead = false; run(3);
        act("Party blips"); act("Start a party"); run(100);
        home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(10);
        check(entities.empty() && blipsMade.empty(), "turn everything off");
