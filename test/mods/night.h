    } else if (mode == "night") {
        static int hour; hour = 22;
        fakes[id::GET_CLOCK_HOURS] = [] { ret(hour); };
        fakes[id::HAS_ANIM_SET_LOADED] = [] { ret(1); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        Page &six = enter(mainPage(), "GTA 6 mode"); to(six, "GTA 6 mode"); tap(VK_RETURN); tap(VK_F5); run(5);
        const auto act = [](const char *row, int right = 0) { tap(VK_F5); into("Nightlife"); to(nightMod.page(), row); for (int i = 0; i < right; ++i) tap(VK_RIGHT); tap(VK_RETURN); while (menuOpen()) tap(VK_BACK); run(5); };
        const auto key = [](int k) { keys[k] = true; run(2); keys[k] = false; run(2); };

        myX = -1850; myY = -1231; myZ = 13; run(300);
        check(entities.size() == 14, "a party at the pier at night");
        hour = 12; run(150); check(entities.empty(), "gone by day");
        hour = 22; run(150); myX = 10; myY = 20; run(150); check(entities.empty(), "gone when far");
        act("Start a party"); run(100); check(entities.size() == 14, "own party");
        act("End the party"); check(entities.empty(), "party ends");

        const auto danceOut = [&] { for (int i = 0; i < 4000; ++i) { run(1); const char *k = shows("Press Step now") ? "E" : shows("Press Spin now") ? "R" : shows("Press Clap now") ? "T" : nullptr; if (k) key(*k); else if (!shows("Beat ")) break; } };
        cash_ = 1000; act("Dance"); check(shows("Get ready"), "dance runs");
        run(1500); check(!shows("Get ready") && ini["ModNightDance"].empty(), "idle dance ends");
        act("Dance"); danceOut(); check(std::atoi(ini["ModNightDance"].c_str()) > 3000, "combos score and are saved");
        cash_ = 1000; act("Dance battle"); check(entities.size() == 1 && shows("Rival "), "a rival dancer");
        danceOut(); check(cash_ == 1500 && entities.empty(), "battle pays");

        cash_ = 1000; act("Arm wrestling"); check(cash_ == 900 && shows("Your arm") && entities.size() == 2, "bet, rival and table");
        for (int i = 0; i < 4000 && shows("Your arm"); ++i) { bool pink = false; for (const auto &l : lastDrawn) if (l.find("Push when") != std::string::npos) pink = true; if (pink && i % 87 == 60) key('E'); else run(1); }
        check(!shows("Your arm"), "match ends");
        run(400); check(entities.empty(), "rival leaves");

        cash_ = 5000; act("VIP pass"); check(cash_ == 3000 && ini["ModNightVip"] == "1", "VIP bought");

        cash_ = 1000; myX = -1850; myY = -1231; myZ = 13; act("Night out"); run(150); check(entities.size() == 14 && blipsMade.size() == 1, "first stop");
        key('E'); danceOut(); run(5); check(lastToast.find("arm wrestling") != std::string::npos, "on to stop two");
        const float S[][3] = {{-1850, -1231, 13}, {-1201, -1570, 4.6f}, {686, 577, 130}, {-1388, -586, 30}, {-565, 276, 83}, {1986, 3053, 47}};
        const auto visit = [&](const char *prompt) { for (const auto &sp : S) { myX = sp[0]; myY = sp[1]; myZ = sp[2]; run(150); if (shows(prompt)) return true; } return false; };
        check(visit("Arm wrestle") || shows("Arm wrestle"), "second stop prompt");
        key('E'); for (int i = 0; i < 4000 && shows("Your arm"); ++i) run(1); run(400);
        check(visit("Dance battle"), "third stop");
        key('E'); danceOut(); run(5); check(cash_ > 1000 && blipsMade.empty(), "night pays");
        const int before = cash_; run(10); key('E'); run(10); check(cash_ == before - 25, "taxi offered and paid");
        key('E'); run(200); check(std::abs(myX + 814) < 1, "home"); inCar = 0; entities.clear();

        act("Ride home"); run(20); check(entities.size() == 2, "a taxi came"); act("Quit the game"); run(5); check(entities.empty(), "taxi gone"); inCar = 0;

        cash_ = 1000; act("Work the door");
        for (int i = 0; i < 5; ++i) { run(10); key(shows("Not on") || shows("barely") ? 'R' : 'E'); }
        run(10);
        fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(myX, myY, myZ)); };
        run(5); key('T'); check(cash_ == 1950 && entities.empty(), "door shift pays");

        cash_ = 1000; for (int i = 0; i < 3; ++i) act("Buy a beer");
        run(10); check(cash_ == 964, "beers paid");
        inCar = 200; run(10); check(lastToast.find("taxi") != std::string::npos, "taxi warning"); inCar = 0;
        run(3000);
        act("Party blips"); check(blipsMade.size() == 6, "six blips");
        act("Start a party"); run(100); missionOn = true; run(3); check(entities.empty() && blipsMade.empty(), "mission clears all"); missionOn = false;
        run(3); act("Dance"); dead = true; run(3); check(!posed && entities.empty() && blipsMade.empty(), "death clears all"); dead = false; run(3);
        act("Party blips"); act("Start a party"); run(100);
        home(); to(mainPage(), "Turn everything off"); tap(VK_RETURN); run(10);
        check(entities.empty() && blipsMade.empty(), "turn everything off");
