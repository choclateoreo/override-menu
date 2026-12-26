    } else if (mode == "games") {
        tap(VK_F5); check(menuOpen(), "menu opens");
        static float engine, body; static bool touching, damaged; engine = body = 1000; touching = damaged = false;
        fakes[id::GET_VEHICLE_ENGINE_HEALTH] = [] { ret(static_cast<int>(args[0]) == inCar ? 1000.0f : engine); };
        fakes[id::GET_VEHICLE_BODY_HEALTH] = [] { ret(body); };
        fakes[id::IS_ENTITY_TOUCHING_ENTITY] = [] { ret(touching ? 1 : 0); };
        fakes[id::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY] = [] { ret(damaged ? 1 : 0); };
        fakes[id::SET_PED_INTO_VEHICLE] = [] { if (static_cast<int>(args[0]) == 1) inCar = static_cast<int>(args[1]); };   // a rival driver sitting down doesn't move you
        Page &fun = enter(mainPage(), "Jobs and games");
        Page &p = enter(fun, "Minigames");
        const auto start = [&](const char *row) { while (menuOpen()) tap(VK_BACK); tap(VK_F5); enter(enter(mainPage(), "Jobs and games"), "Minigames"); enter(p, row); while (menuOpen()) tap(VK_BACK); };
        const auto clean = [] { return entities.empty() && blipsMade.empty(); };
        const auto quit = [&] { tap('G'); run(5); };
        cash_ = 1000;
        start("Zombie waves"); check(activityOn(), "zombie waves start"); run(700);
        check(!entities.empty() && entities.size() <= 16, "zombies show up, never too many");
        fakes[id::IS_PED_DEAD_OR_DYING] = [] { ret(static_cast<int>(args[0]) > 1000 ? 1 : 0); }; run(900);
        fakes.erase(id::IS_PED_DEAD_OR_DYING); quit();
        check(!activityOn() && clean(), "quitting cleans up");
        check(std::atoi(ini["ModGamesZombieBest"].c_str()) > 0 && cash_ > 1000, "kills are saved and waves pay");

        inCar = 0; start("Demolition derby"); run(100); check(activityOn() && inCar, "derby gives you a car");
        check(entities.size() == 11, "five rivals"); engine = 0; const int before = cash_; run(300); engine = 1000;
        check(!activityOn() && blipsMade.empty() && cash_ > before && ini["ModGamesDerbyBest"] == "1500", "derby is won, paid and scored");
        run(5); inCar = 0; entities.clear();

        start("Hide from hunters"); run(200); check(activityOn() && entities.empty(), "head start has no hunters");
        run(4200); check(entities.size() == 6, "then six hunters"); run(12000); check(!activityOn() && clean() && ini["ModGamesHideBest"] == "180", "surviving wins");

        start("Target practice"); run(5); damaged = true; run(2000); damaged = false;
        check(!activityOn() && clean() && std::atoi(ini["ModGamesTargetBest"].c_str()) > 200, "targets score and end");

        inCar = 0; carSpeed = 40; start("Keep your speed"); run(1200); check(activityOn(), "fast enough keeps going"); carSpeed = 0; run(400);
        check(!activityOn() && std::atoi(ini["ModGamesSpeedBest"].c_str()) > 10, "too slow ends it"); inCar = 0; entities.clear(); carSpeed = 10;

        start("Hot bomb"); run(100); check(activityOn() && entities.size() == 9, "four rivals for the bomb"); touching = true; run(5); touching = false;
        run(2000); quit(); check(std::atoi(ini["ModGamesBombBest"].c_str()) >= 1, "the bomb passes"); check(!activityOn() && blipsMade.empty(), "bomb game stops"); inCar = 0; entities.clear();

        start("King of the hill"); run(1500); check(activityOn() && !entities.empty() && entities.size() <= 16, "gang attacks the hill");
        run(7000); check(!activityOn() && clean() && ini["ModGamesKingBest"] == "120", "holding the hill wins");

        start("Zombie waves"); run(400); missionOn = true; run(3); check(!activityOn() && clean(), "a mission ends it");
        start("Zombie waves"); check(!activityOn(), "nothing starts during a mission"); missionOn = false;
        start("King of the hill"); run(400); dead = true; run(3); check(!activityOn() && clean(), "dying ends it"); dead = false;
        start("King of the hill"); run(400); tap(VK_F5); enter(mainPage(), "Turn everything off"); run(5); check(!activityOn() && clean(), "turn everything off ends it");
        while (menuOpen()) tap(VK_BACK); const auto idle = cost(300); check(idle.first < 40, "cheap when idle");
