    } else if (mode == "cops") {
        static int siren = 1, max_ = 5, ignore;
        fakes[id::IS_VEHICLE_SIREN_ON] = [] { ret(siren); };
        fakes[id::IS_VEHICLE_SEAT_FREE] = [] { ret(0); };
        fakes[id::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS] = [] { ret(vec(0, 10, 0)); };
        fakes[id::GET_MAX_WANTED_LEVEL] = [] { ret(max_); };
        fakes[id::SET_MAX_WANTED_LEVEL] = [] { max_ = static_cast<int>(args[0]); };
        fakes[id::SET_POLICE_IGNORE_PLAYER] = [] { ignore = args[1] ? 1 : 0; };
        fakes[id::IS_PED_IN_VEHICLE] = [] { ret(1); };
        tap(VK_F5); Page &p = enter(enter(mainPage(), "Jobs and games"), "Be a cop");
        const auto duty = [&] { to(p, "Go on duty"); tap(VK_RETURN, 20); run(10); };
        const auto close = [] { while (menuOpen()) tap(VK_BACK); };
        const auto open = [&] { tap(VK_F5); enter(enter(mainPage(), "Jobs and games"), "Be a cop"); };
        duty(); check(inCar >= 1000 && max_ == 0 && ignore && blipsMade.size() == 1, "on duty: police car, police leave you alone");
        close(); run(40); check(shows("On duty: Rookie") && shows("Pull them over"), "a car ahead can be pulled over");
        srand(3); cash_ = 1000; tap('E'); run(150); if (lastToast.find("run") != std::string::npos) run(800);
        const int police = inCar; inCar = 0; run(5); check(shows("Write a ticket") && shows("Check them") && shows("Arrest them") && shows("Let them go"), "window choices");
        tap('R'); run(5); check(cash_ == 1200 && taken.count(101) == 0, "a ticket pays and the driver is given back");
        inCar = police; run(40); tap('E'); run(800); inCar = 0; run(5); tap('T'); run(200); run(40);
        myX = 14; myY = 20; run(5); cash_ = 1000; if (shows("Arrest them")) { tap('E'); run(60); }
        check(lastToast.find("Arrest booked") != std::string::npos ? cash_ > 1000 : lastToast.find("nothing wrong") != std::string::npos, "arrest ends with them booked");
        myX = 10; inCar = police; run(5);
        open(); to(p, "Call for backup"); tap(VK_RETURN, 20); check(entities.size() >= 4, "backup arrives: a car and two officers");
        to(p, "Go off duty"); tap(VK_RETURN); run(5); check(max_ == 5 && !ignore && blipsMade.empty() && entities.size() <= 1, "off duty puts it all back");
        inCar = 0; entities.clear();
        duty(); to(p, "Ask for a call"); tap(VK_RETURN); close(); run(5); check(shows("Take the call"), "the radio offers a job");
        tap('T'); run(5); check(blipsMade.size() == 2, "a route to the call"); myX = 100; myZ = 30;
        fakes[id::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING] = [] {}; run(5);
        missionOn = true; run(5); check(max_ == 5 && blipsMade.empty(), "a mission ends duty"); missionOn = false; entities.clear(); inCar = 0;
        fakes.erase(id::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING);
        for (int kind = 0; kind < 6; ++kind) {
            srand(kind); myX = 10; myY = 20; open(); duty(); to(p, "Ask for a call"); tap(VK_RETURN); close(); run(5); tap('T'); run(5);
            fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(myX, myY, myZ)); }; myX = myY = 0;
            for (int i = 0; i < 6; ++i) { myX = static_cast<float>(i * 80); run(30); if (entities.size() > 1) break; }
            fakes[id::GET_ENTITY_COORDS] = [] { ret(vec(10, 20, 30)); }; const int mineCar = inCar; inCar = 0; run(900);
            for (int i = 0; i < 4; ++i) { tap('E'); run(1100); }
            fakes.erase(id::GET_ENTITY_COORDS); inCar = mineCar;
            open(); to(p, "Go off duty"); tap(VK_RETURN); run(5); close();
            if (!blipsMade.empty() || entities.size() > 1 || max_ != 5) check(false, "a call cleans up");
            entities.clear(); inCar = 0;
        }
        check(true, "radio calls run and clean up");
        open(); duty(); dead = true; run(5); check(max_ == 5 && blipsMade.empty(), "dying ends duty"); dead = false; entities.clear(); inCar = 0;
        duty(); to(p, "Call for backup"); tap(VK_RETURN, 20); home(); enter(mainPage(), "Turn everything off"); run(10); check(max_ == 5 && !ignore && blipsMade.empty() && entities.size() <= 1, "Turn everything off ends duty");
