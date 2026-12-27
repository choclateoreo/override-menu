    } else if (mode == "police") {
        static int carsMade;
        fakes[id::SET_PLAYER_WANTED_LEVEL] = [] { stars = static_cast<int>(args[1]); };
        fakes[id::ADD_BLIP_FOR_RADIUS] = [] { blipsMade.insert(++nextEntity); ret(nextEntity); };
        fakes[id::GET_ENTITY_FORWARD_VECTOR] = [] { ret(vec(0, 1, 0)); };
        fakes[id::CREATE_VEHICLE] = [] { entities.insert(++nextEntity); ++carsMade; ret(nextEntity); };
        fakes[id::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING] = [] { *reinterpret_cast<Vec3 *>(args[3]) = vec(f(0), f(1), 30); *reinterpret_cast<float *>(args[4]) = 0; ret(1); };
        fakes[id::GET_TIME_SINCE_PLAYER_DROVE_AGAINST_TRAFFIC] = [] { ret(-1); };
        const auto key = [](int k) { keys[k] = true; run(3); keys[k] = false; run(3); };
        tap(VK_F5); check(menuOpen(), "menu opens");
        enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); tap(VK_F5); run(100);
        const auto flip = [](const char *row) { menuShow(policeMod.page()); run(2); to(policeMod.page(), row); tap(VK_RETURN); tap(VK_F5); run(5); };
        for (const Item &i : into("Police tactics").items) if (i.hint.size() >= 60) check(false, i.hint.c_str());
        while (menuOpen()) tap(VK_BACK);

        static bool gunOut; static int hourNow; gunOut = false; hourNow = 12;
        fakes[id::GET_CLOCK_HOURS] = [] { ret(hourNow); };
        fakes[id::IS_PED_ARMED] = [] { ret(gunOut ? 1 : 0); };
        cop = 100; cash_ = 5000; inCar = 0; mySpeed = 0; myX = 10; myY = 20; myZ = 30;
        crime(2, true); run(60); check(lastToast.find("Hands where") != std::string::npos || shows("Hands up or run"), "an officer shouts first");
        key('E'); run(330); check(stars == 0 && shows("On the way to"), "arrested and driven to the station");
        check(entities.size() == 2, "one police car and driver"); run(900);
        check(cash_ == 4000, "giving up costs a fine");
        check(entities.empty() && blipsMade.empty() && !posed, "nothing left after the ride");
        stars = 0; myX = 10; myY = 20; myZ = 30; inCar = 0; run(30); crime(1, true); run(200); check(shows("Give up"), "a warning first"); run(500); check(cash_ == 4000 && !posed, "waiting doesn't arrest you"); tap('E'); run(900); check(cash_ == 3500 || shows("On the way"), "giving up does"); run(900);
        stars = 0; myX = 10; myY = 20; myZ = 30; run(30); crime(2, true); run(500); key('E'); run(30); home(); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); run(10);
        check(entities.empty() && !posed, "off during the ride leaves nothing");
        home(); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK); stars = 0; run(30);

        const auto spotted = [] { const bool could = canSee; const float at_ = myX; myX = 10; cop = 104; canSee = true; run(40); check(!policeSearching(), "a cop sees you"); cop = 0; canSee = could; myX = at_; };
        cop = 0; myX = 10; myY = 20; myZ = 30; inCar = 0; hourNow = 23; crime(3, true); run(100); check(entities.empty(), "no helicopter while they don't know where you are"); spotted(); run(100); check(entities.size() == 2, "a helicopter at night");
        canSee = false; stars = 0; for (int i = 0; i < 60 && entities.size() != 3; ++i) run(1); check(entities.size() == 3, "heli gone, searchers out with torches"); canSee = true; run(6000); hourNow = 12;
        fakes[id::GET_IS_VEHICLE_ENGINE_RUNNING] = [] { ret(0); }; inCar = 200; carSpeed = 0; crime(2, true); run(30); check(shows("Hidden"), "hiding in a parked car"); run(1100); check(stars == 2, "two stars take longer"); run(1000);
        check(stars == 0 && entities.empty(), "stay hidden and they give up"); inCar = 0; carSpeed = 10; stars = 0; run(30);

        cop = 0; myX = 500; stars = 0; run(30); crime(2, true); run(60); stars = 0; run(60);
        check(entities.size() == 3 && !blipsMade.empty(), "a search party and a last seen area");
        run(6000); check(entities.empty() && blipsMade.empty(), "the search party gives up");

        flip("Roadblocks"); flip("Spike strips"); inCar = 200; myX = 10; carsMade = 0; crime(4, true); spotted(); run(400);
        check(carsMade == 2 && entities.size() == 6, "a roadblock with spikes, one at a time");
        stars = 0; inCar = 0; run(60); check(entities.size() <= 3, "block removed with the stars");

        myX = 10; myY = 20; myZ = 30; flip("Police dogs"); crime(3, true); spotted(); run(100); check(!entities.empty(), "dogs at 3 stars");
        missionOn = true; run(5); check(entities.empty() && blipsMade.empty(), "a mission clears it"); missionOn = false;
        run(100); dead = true; run(5); check(entities.empty() && blipsMade.empty(), "death clears it"); dead = false; stars = 0; run(100);

        cop = 100; myX = 10; myY = 20; myZ = 30; inCar = 200; carSpeed = 40; run(100);
        check(lastToast.find("Pull over") != std::string::npos, "pulled over for speeding");
        check(entities.size() == 2, "a police car with lights behind you");
        carSpeed = 0; cash_ = 1000; run(600); check(shows("Traffic ticket"), "the officer walks up"); key('E'); check(cash_ == 800, "ticket paid"); run(700); check(entities.empty(), "the officer drives off");
        run(8000); myX = 10; myY = 20; myZ = 30; carSpeed = 40; run(100); carSpeed = 0; run(600); gunOut = true; run(5); check(stars == 2, "a gun at the window goes wrong"); gunOut = false; stars = 0; run(100);
        run(20); home(); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); run(50);
        check(entities.empty() && blipsMade.empty(), "off leaves nothing");
        home(); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK); inCar = 0; mySpeed = 0; cop = 100; myX = 10; myY = 20; myZ = 30; run(100);
        flip("Search parties");                   // in the pretend game they'd find you at once and make it two stars
        cash_ = 50000; myX = 10; myY = 20; myZ = 30; stars = 0; run(30); crime(1, true); run(60);
        for (int i = 0; i < 40 && cash_ == 50000; ++i) { key('R'); key('R'); stars = 0; run(30); crime(1, true); run(30); }
        check(cash_ == 49000, "a bribe costs its price");
        for (int i = 0; i < 40 && stars; ++i) { stars = 0; run(30); crime(1, true); run(30); key('R'); }
        check(stars == 0, "talking can work");
        stars = 0; run(30);
