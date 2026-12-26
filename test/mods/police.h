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
        for (const Item &i : policeMod.page().items) if (i.hint.size() >= 60) check(false, i.hint.c_str());

        cop = 100; cash_ = 5000; inCar = 0; mySpeed = 0;
        crime(2, true); run(60); key('E'); run(600);
        check(stars == 0 && cash_ == 4000, "giving up costs a fine and clears the stars");
        check(entities.empty() && blipsMade.empty() && !posed, "nothing left after the arrest");

        cop = 0; myX = 500; crime(2, true); run(60); stars = 0; run(60);
        check(entities.size() == 3 && !blipsMade.empty(), "a search party and a last seen area");
        run(6000); check(entities.empty() && blipsMade.empty(), "the search party gives up");

        flip("Roadblocks"); flip("Spike strips"); inCar = 200; carsMade = 0; crime(4, true); run(400);
        check(carsMade == 2 && entities.size() == 6, "a roadblock with spikes, one at a time");
        stars = 0; inCar = 0; run(60); check(entities.size() <= 3, "block removed with the stars");

        myX = 10; flip("Police dogs"); crime(3, true); run(100); check(!entities.empty(), "dogs at 3 stars");
        missionOn = true; run(5); check(entities.empty() && blipsMade.empty(), "a mission clears it"); missionOn = false;
        run(100); dead = true; run(5); check(entities.empty() && blipsMade.empty(), "death clears it"); dead = false; stars = 0; run(100);

        flip("Traffic stops"); cop = 100; myX = 10; inCar = 200; carSpeed = 40; run(100);
        check(lastToast.find("Pull over") != std::string::npos, "pulled over for speeding");
        carSpeed = 0; cash_ = 1000; run(30); key('E'); check(cash_ == 750, "ticket paid");
        run(20); home(); enter(mainPage(), "Turn everything off"); while (menuOpen()) tap(VK_BACK); run(50);
        check(entities.empty() && blipsMade.empty(), "off leaves nothing");
        home(); enter(enter(mainPage(), "GTA 6 mode"), "GTA 6 mode"); while (menuOpen()) tap(VK_BACK); inCar = 0; mySpeed = 0; cop = 100; myX = 10; run(100);
        cash_ = 50000; stars = 0; run(30); crime(1, true); run(60);
        for (int i = 0; i < 40 && cash_ == 50000; ++i) { key('T'); stars = 0; run(30); crime(1, true); run(30); }
        check(cash_ == 49000, "a bribe costs its price");
        for (int i = 0; i < 40 && stars; ++i) { stars = 0; run(30); crime(1, true); run(30); key('R'); }
        check(stars == 0, "talking can work");
        stars = 0; run(30);
